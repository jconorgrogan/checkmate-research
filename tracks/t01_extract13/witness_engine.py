"""General verified witness synthesis engine for 30-piece (and 29/28-piece continuation) positions.
Supports ALL 112 pre-removal prefixes from Checkmate-32-Proof/remove (pawns, knights, bishops, rooks),
double-push splits, slider-move splits, odd-length slider/rook/king parity cycles, reverse captures,
and Bf1xBc8 / alternate-sacrifice 29-piece routes.

Every single candidate move sequence is zero-trust replayed from chess.Board() with full FIDE checks
(legal moves, halfmove_clock < 150, max_rep < 5, no premature game over, exact FEN/turn/ep/rights).
"""
from collections import Counter, deque
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

REMOVE_FILE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/remove")


def full_state(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)


def mirror_uci(u):
    s1 = c.parse_square(u[:2]) ^ 56
    s2 = c.parse_square(u[2:4]) ^ 56
    return c.square_name(s1) + c.square_name(s2) + u[4:]


def verify_white_first_game(moves_uci):
    b = c.Board()
    seen = Counter([full_state(b)])
    for idx, u in enumerate(moves_uci):
        assert not b.is_insufficient_material()
        assert b.halfmove_clock < 150
        assert not b.is_game_over(claim_draw=False)
        m = c.Move.from_uci(u)
        assert b.is_legal(m)
        b.push(m)
        st = full_state(b)
        seen[st] += 1
        assert seen[st] < 5
    assert not b.is_game_over(claim_draw=False)
    return b, max(seen.values())


def load_full_remove_table():
    """Load all 112 verified removals from Checkmate-32-Proof/remove:
    keys = (removed_sq, first_starter_bool, end_turn_bool) -> (moves_uci_norm, preserved_cr_mask).
    """
    tbl = {}
    for line in REMOVE_FILE.read_text().splitlines():
        h_name, s_str, t_str, *moves = line.split()
        h = c.parse_square(h_name)
        first_starter = not int(s_str)
        end_turn = not int(t_str)
        b = c.Board()
        b.turn = first_starter
        for u in moves:
            b.push_uci(u)
        ref = c.Board()
        ref.remove_piece_at(h)
        ref.turn = end_turn
        assert b.board_fen() == ref.board_fen() and b.turn == ref.turn and not b.has_legal_en_passant()
        tbl[(h, first_starter, end_turn)] = (moves, b.castling_rights)

        # Mirror for Black piece on h ^ 56!
        hm = h ^ 56
        m_moves = [mirror_uci(u) for u in moves]
        bm = b.mirror()
        tbl[(hm, not first_starter, not end_turn)] = (m_moves, bm.castling_rights)
    assert len(tbl) == 112
    return tbl


def knight_path(start_sq, end_sq, occupied_mask, enemy_king_sq, forbidden_mask=0, allow_end_check=False):
    if start_sq == end_sq:
        return []
    ek_mask = c.BB_KNIGHT_ATTACKS[enemy_king_sq]
    if allow_end_check:
        ek_mask &= ~(1 << end_sq)
    bad = (occupied_mask & ~(1 << start_sq)) | ek_mask | forbidden_mask
    if bad & (1 << end_sq):
        return None
    q = deque([(start_sq, [])])
    vis = {start_sq}
    while q:
        sq, path = q.popleft()
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~bad):
            if nxt == end_sq:
                return path + [(sq, nxt)]
            if nxt not in vis:
                vis.add(nxt)
                q.append((nxt, path + [(sq, nxt)]))
    return None


def slider_path(board, piece_type, color, start_sq, end_sq, forbidden_mask=0):
    """Shortest quiet path (length 1..3) for a rook/bishop/queen/king avoiding checks."""
    if start_sq == end_sq:
        return []
    q = deque([(start_sq, [])])
    vis = {start_sq}
    occ = board.occupied & ~(1 << start_sq)
    ek = board.king(not color)
    while q:
        sq, path = q.popleft()
        if len(path) >= 3:
            continue
        # Generate pseudo attacks from sq on occ
        if piece_type == c.ROOK:
            att = c.BB_RANK_ATTACKS[sq][c.BB_RANK_MASKS[sq] & occ] | c.BB_FILE_ATTACKS[sq][c.BB_FILE_MASKS[sq] & occ]
        elif piece_type == c.BISHOP:
            att = c.BB_DIAG_ATTACKS[sq][c.BB_DIAG_MASKS[sq] & occ]
        elif piece_type == c.QUEEN:
            att = (
                c.BB_RANK_ATTACKS[sq][c.BB_RANK_MASKS[sq] & occ]
                | c.BB_FILE_ATTACKS[sq][c.BB_FILE_MASKS[sq] & occ]
                | c.BB_DIAG_ATTACKS[sq][c.BB_DIAG_MASKS[sq] & occ]
            )
        else:  # KING
            att = c.BB_KING_ATTACKS[sq] & ~c.BB_KING_ATTACKS[ek]
        att &= ~(occ | forbidden_mask)
        for nxt in c.scan_forward(att):
            if nxt == end_sq:
                return path + [(sq, nxt)]
            if nxt not in vis:
                vis.add(nxt)
                q.append((nxt, path + [(sq, nxt)]))
    return None


def plan_route(
    base,
    pre,
    last_moves,           # list of c.Move to execute AFTER reaching `pre` (e.g. [last_cap] or [cap, quiet])
    preserved_rooks,
    t0,
    early_caps=None,      # list of (from_sq, to_sq, victim_color, cap_color, mover_pt) e.g. [(d7,c6,W,B,PAWN)]
    parity_cycle=None,    # (col, [(s1,s2), ...])
    delay_early_caps=False,
    allow_double_pawn=False,
    max_steps=95,
    park_mode=0,
    save_w_pawns=0,
    save_b_pawns=0,
    extra_slider_steps=None,  # dict {color: [(s1,s2), ...]} executed after early_caps & parity_cycle
):
    """Unified multi-agent chess route planner from `base` (turn=t0) -> `pre` -> `last_moves`.
    Handles arbitrary single/double pawn pushes, multi-step rooks/bishops/queens/kings,
    1 or 2 early captures (pawn x knight, bishop x bishop, knight x knight, rook x knight, etc.),
    odd-length parity cycles, and unreserved rook/slider/knight shuttles.
    """
    early_caps = list(early_caps or [])
    # Extract pawn goals
    w_pawns = []
    b_pawns = []

    ec_w_pawn_froms = {f for f, t, vc, cc, pt in early_caps if cc == c.WHITE and pt == c.PAWN}
    ec_b_pawn_froms = {f for f, t, vc, cc, pt in early_caps if cc == c.BLACK and pt == c.PAWN}

    for sq in range(8, 16):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.WHITE):
            continue
        if sq in ec_w_pawn_froms:
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.WHITE):
            continue
        f = c.square_file(sq)
        found = next((r * 8 + f for r in range(2, 6) if pre.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.WHITE)), None)
        if found is None:
            return None
        if allow_double_pawn and found == sq + 16:
            w_pawns.append((sq, found))
        else:
            s = sq
            while s < found:
                w_pawns.append((s, s + 8))
                s += 8

    for sq in range(48, 56):
        if base.piece_at(sq) != c.Piece(c.PAWN, c.BLACK):
            continue
        if sq in ec_b_pawn_froms:
            continue
        if sq == c.A7 and c.A6 in ec_b_pawn_froms:
            b_pawns.append((c.A7, c.A6))
            continue
        if pre.piece_at(sq) == c.Piece(c.PAWN, c.BLACK):
            continue
        f = c.square_file(sq)
        found = next((r * 8 + f for r in range(5, 1, -1) if pre.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.BLACK)), None)
        if found is None:
            return None
        if allow_double_pawn and found == sq - 16:
            b_pawns.append((sq, found))
        else:
            s = sq
            while s > found:
                b_pawns.append((s, s - 8))
                s -= 8

    # Extract rook goals (allowing rooks on any square on their wing!)
    def extract_rooks(col):
        src = sorted(base.pieces(c.ROOK, col))
        dst = sorted(pre.pieces(c.ROOK, col))
        if len(src) != len(dst):
            return None
        if len(src) == 2:
            d1 = abs(c.square_file(src[0]) - c.square_file(dst[0])) + abs(c.square_rank(src[0]) - c.square_rank(dst[0])) + abs(c.square_file(src[1]) - c.square_file(dst[1])) + abs(c.square_rank(src[1]) - c.square_rank(dst[1]))
            d2 = abs(c.square_file(src[0]) - c.square_file(dst[1])) + abs(c.square_rank(src[0]) - c.square_rank(dst[1])) + abs(c.square_file(src[1]) - c.square_file(dst[0])) + abs(c.square_rank(src[1]) - c.square_rank(dst[0]))
            pairs = [(src[0], dst[0]), (src[1], dst[1])] if d1 <= d2 else [(src[0], dst[1]), (src[1], dst[0])]
        else:
            pairs = list(zip(src, dst))
        return [(s, d) for s, d in pairs if s != d]

    w_rooks = extract_rooks(c.WHITE)
    b_rooks = extract_rooks(c.BLACK)
    if w_rooks is None or b_rooks is None:
        return None

    # Extract bishop/queen/king goals!
    w_sliders = list((extra_slider_steps or {}).get(c.WHITE, []))
    b_sliders = list((extra_slider_steps or {}).get(c.BLACK, []))
    for pt in (c.BISHOP, c.QUEEN, c.KING):
        for col, slist in [(c.WHITE, w_sliders), (c.BLACK, b_sliders)]:
            bs = set(base.pieces(pt, col))
            ps = set(pre.pieces(pt, col))
            # Note: an early_cap might capture a bishop (e.g. Bf1 x Bc8)!
            ec_victims = {t for f, t, vc, cc, mpt in early_caps if vc == col and mpt == c.BISHOP}
            if bs != ps:
                rem_b = bs - ps
                add_p = ps - bs
                if len(rem_b) == 1 and len(add_p) == 1:
                    sf, st = next(iter(rem_b)), next(iter(add_p))
                    if not any(a == sf or b == st for a, b in slist):
                        slist.append((sf, st))
                elif len(rem_b) == 1 and len(add_p) == 0 and ec_victims:
                    # That bishop is sacrificed in early_cap!
                    pass
                else:
                    return None

    # Knight starts and destinations
    wk_base = sorted(base.pieces(c.KNIGHT, c.WHITE))
    bk_base = sorted(base.pieces(c.KNIGHT, c.BLACK))
    wk_pre = sorted(pre.pieces(c.KNIGHT, c.WHITE))
    bk_pre = sorted(pre.pieces(c.KNIGHT, c.BLACK))

    # Count knight sacrifices in early_caps
    w_kn_sacs = [t for f, t, vc, cc, pt in early_caps if vc == c.WHITE and pt in (c.PAWN, c.KNIGHT, c.ROOK)]
    b_kn_sacs = [t for f, t, vc, cc, pt in early_caps if vc == c.BLACK and pt in (c.PAWN, c.KNIGHT, c.ROOK)]
    if len(wk_pre) + len(w_kn_sacs) != len(wk_base):
        return None
    if len(bk_pre) + len(b_kn_sacs) != len(bk_base):
        return None

    wk_dst_full = wk_pre + w_kn_sacs
    bk_dst_full = bk_pre + b_kn_sacs

    w_assigns = [tuple(wk_dst_full)] if len(wk_dst_full) < 2 else [(wk_dst_full[0], wk_dst_full[1]), (wk_dst_full[1], wk_dst_full[0])]
    b_assigns = [tuple(bk_dst_full)] if len(bk_dst_full) < 2 else [(bk_dst_full[0], bk_dst_full[1]), (bk_dst_full[1], bk_dst_full[0])]

    for wa in w_assigns:
        for ba in b_assigns:
            seq = _sim_route(
                base, pre, last_moves, preserved_rooks, t0,
                list(w_pawns), list(b_pawns), list(w_rooks), list(b_rooks),
                list(w_sliders), list(b_sliders),
                list(wk_base), list(wa), list(bk_base), list(ba),
                list(early_caps), delay_early_caps, parity_cycle,
                save_w_pawns, save_b_pawns, max_steps, park_mode,
            )
            if seq is not None:
                return seq
    return None


def _sim_route(
    base, pre, last_moves, preserved_rooks, t0,
    wp_todo, bp_todo, wr_todo, br_todo, ws_todo, bs_todo,
    wk, wk_d, bk, bk_d,
    early_caps, delay_early_caps, parity_cycle,
    save_w_pawns, save_b_pawns, max_steps, park_mode,
):
    cur = base.copy(stack=False)
    cur.turn = t0
    moves = []
    seen = Counter([full_state(cur)])

    ec_pending = list(early_caps)  # (from_sq, to_sq, vcol, ccol, mpt)
    cycle_todo = list(parity_cycle[1]) if parity_cycle is not None else []
    cycle_col = parity_cycle[0] if parity_cycle is not None else None

    saved_wp = set()
    if save_w_pawns > 0 and ec_pending:
        wr_dsts = {rt for _, rt in wr_todo}
        for pf, pt in wp_todo:
            if pf not in wr_dsts:
                saved_wp.add((pf, pt))
                if len(saved_wp) >= save_w_pawns:
                    break
    saved_bp = set()
    if save_b_pawns > 0 and ec_pending:
        br_dsts = {rt for _, rt in br_todo}
        for pf, pt in bp_todo:
            if pf not in br_dsts:
                saved_bp.add((pf, pt))
                if len(saved_bp) >= save_b_pawns:
                    break

    TRAPPED_W = {c.G8, c.A8, c.H8, c.B8}
    TRAPPED_B = {c.A1, c.H1, c.G1, c.B1, c.A8, c.H8}

    def is_sac_knight(col, idx):
        d = wk_d[idx] if col == c.WHITE else bk_d[idx]
        return any(vc == col and t == d and mpt in (c.PAWN, c.KNIGHT, c.ROOK) for f, t, vc, cc, mpt in ec_pending)

    def get_wait_idx(col):
        dsts = wk_d if col == c.WHITE else bk_d
        trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        arr = wk if col == c.WHITE else bk
        alive = [i for i in range(len(dsts)) if arr[i] is not None]
        if not alive:
            return None
        if len(alive) == 1:
            return alive[0]
        if delay_early_caps and ec_pending:
            for i in alive:
                if is_sac_knight(col, i):
                    return i
        cands = [i for i in alive if dsts[i] not in trapped and not is_sac_knight(col, i)]
        if not cands:
            cands = alive
        return cands[park_mode % len(cands)]

    def do_move(m, expect_cap=False, allow_check=False):
        if not cur.is_legal(m) or cur.is_castling(m) or cur.is_capture(m) != expect_cap:
            return False
        cur.push(m)
        if not allow_check and cur.is_check():
            return False
        if (cur.castling_rights & preserved_rooks) != preserved_rooks:
            return False
        moves.append(m.uci())
        st = full_state(cur)
        seen[st] += 1
        return seen[st] < 5

    def non_sac_done():
        if [p for p in wp_todo if p not in saved_wp] or [p for p in bp_todo if p not in saved_bp]:
            return False
        if wr_todo or br_todo:
            return False
        for i in range(len(wk)):
            if wk[i] is not None and not is_sac_knight(c.WHITE, i) and wk[i] != wk_d[i]:
                return False
        for i in range(len(bk)):
            if bk[i] is not None and not is_sac_knight(c.BLACK, i) and bk[i] != bk_d[i]:
                return False
        return True

    def pawn_ready(col, pf, pt):
        if cur.piece_at(pf) != c.Piece(c.PAWN, col) or cur.piece_at(pt) is not None:
            return False
        if abs(pt - pf) == 16 and cur.piece_at((pf + pt) // 2) is not None:
            return False
        if col == c.WHITE and (pf, pt) in saved_wp and ec_pending:
            return False
        if col == c.BLACK and (pf, pt) in saved_bp and ec_pending:
            return False
        if col == c.BLACK and pf in (c.F7, c.H7) and any(bk[i] == c.G8 and bk_d[i] != c.G8 for i in range(len(bk))):
            return False
        if col == c.BLACK and pf == c.A7 and any(bk[i] == c.B8 and bk_d[i] != c.B8 for i in range(len(bk))):
            return False
        if col == c.WHITE and pf in (c.F2, c.H2) and any(wk[i] == c.G1 and wk_d[i] != c.G1 for i in range(len(wk))):
            return False
        if col == c.WHITE and pf == c.A2 and any(wk[i] == c.B1 and wk_d[i] != c.B1 for i in range(len(wk))):
            return False
        if col == c.BLACK and pt == c.A6 and cycle_todo and not any(f == c.A6 for f, t, vc, cc, pt2 in ec_pending):
            if any(s == c.A6 for pair in cycle_todo for s in pair):
                return False
        if col == c.BLACK and pf == c.H7:
            if any(wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8 for i in range(len(wk))):
                return False
            if not any(rt == c.H7 for _, rt in br_todo):
                if any(bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8 for i in range(len(bk))):
                    return False
        if col == c.BLACK and pf == c.A7:
            if not any(rt == c.A7 for _, rt in br_todo):
                if any(wk[i] is not None and wk_d[i] in (c.A8, c.B8) and wk[i] != wk_d[i] for i in range(len(wk))):
                    return False
                if any(bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8 for i in range(len(bk))):
                    return False
        if col == c.WHITE and pf == c.H2:
            if any(bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1 for i in range(len(bk))):
                return False
            if not any(rt == c.H2 for _, rt in wr_todo):
                if any(bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1 for i in range(len(bk))):
                    return False
        if col == c.WHITE and pf == c.A2:
            if not any(rt == c.A2 for _, rt in wr_todo):
                if any(bk[i] is not None and bk_d[i] in (c.A1, c.B1) and bk[i] != bk_d[i] for i in range(len(bk))):
                    return False
        if col == c.BLACK and pt in (c.D7, c.E6, c.F5, c.G4) and any(sf == c.C8 for sf, _ in bs_todo):
            return False
        if col == c.WHITE and pt in (c.D2, c.E3, c.F4, c.G5) and any(sf == c.C1 for sf, _ in ws_todo):
            return False
        return True

    def safe_step_for_knight(col, sq, prefer_not=None, forbid=0):
        ek = cur.king(not col)
        cands = []
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~cur.occupied & ~c.BB_KNIGHT_ATTACKS[ek] & ~forbid):
            m = c.Move(sq, nxt)
            if not cur.is_legal(m):
                continue
            b2 = cur.copy(stack=False); b2.push(m)
            if b2.is_check():
                continue
            rep = seen[full_state(b2)]
            if rep >= 4:
                continue
            cands.append(((rep, 1 if nxt == prefer_not else 0, abs(c.square_rank(nxt) - 3.5) + abs(c.square_file(nxt) - 3.5)), nxt))
        if not cands:
            return None
        cands.sort()
        return cands[0][1]

    def try_rook_or_slider_shuttle(col):
        my_r = wr_todo if col == c.WHITE else br_todo
        wings = ([(c.A1, [c.B1, c.A2]), (c.H1, [c.G1, c.H2])] if col == c.WHITE else [(c.A8, [c.B8, c.A7]), (c.H8, [c.G8, c.H7])])
        cands = []
        for corner, adjs in wings:
            if preserved_rooks & (1 << corner):
                continue
            if cycle_todo and col == cycle_col and any(s == corner for pair in cycle_todo for s in pair):
                continue
            for adj in adjs:
                for s1, s2 in [(corner, adj), (adj, corner)]:
                    if cur.piece_at(s1) == c.Piece(c.ROOK, col) and cur.piece_at(s2) is None:
                        if any(rf == s1 or rt == s1 for rf, rt in my_r):
                            continue
                        opp_d = bk_d if col == c.WHITE else wk_d
                        opp_k = bk if col == c.WHITE else wk
                        if any(opp_k[j] is not None and opp_d[j] == s2 and opp_k[j] != s2 for j in range(len(opp_k))):
                            continue
                        m = c.Move(s1, s2)
                        if cur.is_legal(m):
                            b2 = cur.copy(stack=False); b2.push(m)
                            if not b2.is_check():
                                rep = seen[full_state(b2)]
                                if rep < 4:
                                    cands.append((rep, m, s2, s1, "R"))
        # Also allow shuttling a freed bishop/queen (if not in ws_todo/bs_todo)!
        my_s = ws_todo if col == c.WHITE else bs_todo
        for pt in (c.BISHOP, c.QUEEN):
            for s1 in cur.pieces(pt, col):
                if any(a == s1 or b == s1 for a, b in my_s):
                    continue
                if cycle_todo and col == cycle_col and any(s == s1 for pair in cycle_todo for s in pair):
                    continue
                for m in cur.generate_legal_moves(from_mask=1 << s1):
                    if cur.is_capture(m):
                        continue
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check():
                        rep = seen[full_state(b2)]
                        if rep < 4:
                            cands.append((rep + 1, m, m.to_square, s1, "S"))
                            break
        if not cands:
            return None
        cands.sort(key=lambda x: x[0])
        _, m, s2, s1, kind = cands[0]
        if kind == "R":
            my_r.append((s2, s1))
        else:
            my_s.append((s2, s1))
        return m

    def cycle_squares_mask():
        m = 0
        for s1, s2 in cycle_todo:
            if ec_pending and any(f == c.A6 for f, t, vc, cc, pt in ec_pending) and (s1 in (c.A7, c.A6) or s2 in (c.A7, c.A6)):
                continue
            m |= (1 << s1) | (1 << s2)
        for s1, s2 in ws_todo + bs_todo:
            m |= (1 << s1) | (1 << s2)
        return m

    def entrance_protect_mask(col):
        m = 0
        if col == c.BLACK:
            for i in range(len(bk)):
                if bk[i] is not None and bk_d[i] == c.G1 and bk[i] != c.G1: m |= (1 << c.H3) | (1 << c.F3)
                if bk[i] is not None and bk_d[i] == c.H1 and bk[i] != c.H1: m |= (1 << c.G3)
                if bk[i] is not None and bk_d[i] == c.A1 and bk[i] != c.A1: m |= (1 << c.B3)
                if bk[i] is not None and bk_d[i] == c.A8 and bk[i] != c.A8: m |= (1 << c.B6)
                if bk[i] is not None and bk_d[i] == c.H8 and bk[i] != c.H8: m |= (1 << c.G6)
        else:
            for i in range(len(wk)):
                if wk[i] is not None and wk_d[i] == c.G8 and wk[i] != c.G8: m |= (1 << c.H6)
                if wk[i] is not None and wk_d[i] == c.A8 and wk[i] != c.A8: m |= (1 << c.B6)
                if wk[i] is not None and wk_d[i] == c.B8 and wk[i] != c.B8: m |= (1 << c.C6) | (1 << c.A6)
        return m

    def choose_move(col):
        my_k = wk if col == c.WHITE else bk
        my_k_d = wk_d if col == c.WHITE else bk_d
        my_p = wp_todo if col == c.WHITE else bp_todo
        my_r = wr_todo if col == c.WHITE else br_todo
        my_s = ws_todo if col == c.WHITE else bs_todo
        my_trapped = TRAPPED_W if col == c.WHITE else TRAPPED_B
        wait_idx = get_wait_idx(col)
        ek = cur.king(not col)
        c_mask = cycle_squares_mask()
        e_mask = entrance_protect_mask(col)

        # Answer Nd6+ check with c7xd6!
        if cur.is_check():
            for idx, (ef, et, vc, cc, mpt) in enumerate(ec_pending):
                if cc == col:
                    m = c.Move(ef, et)
                    if cur.is_legal(m) and cur.is_capture(m):
                        ec_pending.pop(idx)
                        arr = wk if vc == c.WHITE else bk
                        dsts = wk_d if vc == c.WHITE else bk_d
                        for j in range(len(arr)):
                            if arr[j] == et and dsts[j] == et:
                                arr[j] = None
                                break
                        return m, True, False
            return None, False, False

        # Execute ready early_cap!
        for idx, (ef, et, vc, cc, mpt) in enumerate(ec_pending):
            if cc == col:
                if cur.piece_at(ef) == c.Piece(mpt, cc) and cur.piece_at(et) is not None and cur.color_at(et) == vc:
                    can_fire = (not delay_early_caps) or non_sac_done()
                    if et == c.B6 and any(wk[j] is not None and wk_d[j] == c.A8 and wk[j] != c.A8 for j in range(len(wk))): can_fire = False
                    if et == c.A6 and any(wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8 for j in range(len(wk))): can_fire = False
                    if et == c.C6 and cur.piece_at(c.A6) is not None and any(wk[j] is not None and wk_d[j] == c.B8 and wk[j] != c.B8 for j in range(len(wk))): can_fire = False
                    if et == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))): can_fire = False
                    if can_fire:
                        m = c.Move(ef, et)
                        if cur.is_legal(m) and cur.is_capture(m):
                            b2 = cur.copy(stack=False); b2.push(m)
                            if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                                ec_pending.pop(idx)
                                if mpt != c.BISHOP:
                                    arr = wk if vc == c.WHITE else bk
                                    dsts = wk_d if vc == c.WHITE else bk_d
                                    for j in range(len(arr)):
                                        if arr[j] == et and dsts[j] == et:
                                            arr[j] = None
                                            break
                                return m, True, False

        # Parity cycle
        if not ec_pending and cycle_todo and col == cycle_col:
            s1, s2 = cycle_todo[0]
            m = c.Move(s1, s2)
            if cur.is_legal(m) and not cur.is_capture(m):
                b2 = cur.copy(stack=False); b2.push(m)
                if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                    cycle_todo.pop(0)
                    return m, False, False

        # Sliders (including multi-step!)
        if not ec_pending and not cycle_todo:
            for idx, (s1, s2) in enumerate(my_s):
                if col == c.BLACK and s2 == c.B7 and any(rt == c.B3 for _, rt in br_todo):
                    continue
                p_obj = cur.piece_at(s1)
                if p_obj is not None and p_obj.color == col:
                    m = c.Move(s1, s2)
                    if cur.is_legal(m) and not cur.is_capture(m):
                        b2 = cur.copy(stack=False); b2.push(m)
                        if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                            my_s.pop(idx)
                            return m, False, False
                    # Try 2-step slider path!
                    sp = slider_path(cur, p_obj.piece_type, col, s1, s2)
                    if sp:
                        nxt = sp[0][1]
                        m = c.Move(s1, nxt)
                        if cur.is_legal(m) and not cur.is_capture(m):
                            b2 = cur.copy(stack=False); b2.push(m)
                            if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks:
                                my_s[idx] = (nxt, s2)
                                return m, False, False

        # Evacuate blocking knights
        opp_d = {s for j, s in enumerate(bk_d if col == c.WHITE else wk_d) if (bk[j] if col == c.WHITE else wk[j]) is not None}
        block_targets = {rt for _, rt in my_r} | opp_d | {sq for sq in c.scan_forward(c_mask)}
        if col == c.BLACK and any(pf in (c.F7, c.H7) for pf, _ in my_p): block_targets.add(c.G8)
        if col == c.BLACK and any(pf == c.A7 for pf, _ in my_p): block_targets.add(c.B8)
        if col == c.WHITE and any(pf in (c.F2, c.H2) for pf, _ in my_p): block_targets.add(c.G1)
        if col == c.WHITE and any(pf == c.A2 for pf, _ in my_p): block_targets.add(c.B1)
        for i in range(len(my_k)):
            if my_k[i] is None: continue
            if my_k[i] in block_targets and my_k[i] != my_k_d[i]:
                p = knight_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False, False
                nxt = safe_step_for_knight(col, my_k[i], forbid=c_mask)
                if nxt is not None:
                    orig = my_k[i]; my_k[i] = nxt
                    return c.Move(orig, nxt), False, False

        # Stage early_caps
        for ef, et, vc, cc, mpt in ec_pending:
            if vc == col and mpt != c.BISHOP:
                ready = (not delay_early_caps) or non_sac_done()
                if ready:
                    for i in range(len(my_k)):
                        if my_k[i] is not None and my_k_d[i] == et and my_k[i] != et:
                            allow_chk = (et == c.D6 and col == c.WHITE)
                            p = knight_path(my_k[i], et, cur.occupied, ek, allow_end_check=allow_chk)
                            if p:
                                nxt = p[0][1]
                                m = c.Move(my_k[i], nxt)
                                if cur.is_legal(m):
                                    my_k[i] = nxt
                                    return m, False, (allow_chk and nxt == c.D6)
            if cc == col and ef == c.A6:
                for idx, (pf, pt) in enumerate(my_p):
                    if pf == c.A7 and pt == c.A6 and pawn_ready(col, pf, pt):
                        m = c.Move(pf, pt)
                        if cur.is_legal(m): my_p.pop(idx); return m, False, False

        # Pawns needed for rooks
        rook_dsts = {rt for _, rt in my_r}
        for idx, (pf, pt) in enumerate(my_p):
            if pf in rook_dsts and pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m): my_p.pop(idx); return m, False, False

        # Rooks (1 or 2 steps!)
        for idx, (rf, rt) in enumerate(my_r):
            if col == c.BLACK and rt == c.B3 and any(bk[j] is not None and bk_d[j] == c.A1 and bk[j] != c.A1 for j in range(len(bk))):
                continue
            if cur.piece_at(rf) == c.Piece(c.ROOK, col):
                m = c.Move(rf, rt)
                if cur.is_legal(m) and not cur.is_capture(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks and not (cycle_todo and (c_mask & (1 << rt))):
                        my_r.pop(idx); return m, False, False
                sp = slider_path(cur, c.ROOK, col, rf, rt)
                if sp:
                    nxt = sp[0][1]; m = c.Move(rf, nxt)
                    if cur.is_legal(m) and not cur.is_capture(m):
                        b2 = cur.copy(stack=False); b2.push(m)
                        if not b2.is_check() and (b2.castling_rights & preserved_rooks) == preserved_rooks and not (cycle_todo and (c_mask & (1 << nxt))):
                            my_r[idx] = (nxt, rt); return m, False, False

        # Trapped knights (prioritize G1 for Black)
        trap_order = list(range(len(my_k)))
        if col == c.BLACK: trap_order.sort(key=lambda i: 0 if my_k_d[i] == c.G1 else 1)
        for i in trap_order:
            if my_k[i] is None or is_sac_knight(col, i): continue
            if my_k_d[i] in my_trapped and my_k[i] != my_k_d[i]:
                free_k = [j for j in range(len(my_k)) if my_k[j] is not None and my_k[j] not in my_trapped]
                if (len(free_k) == 1 and i == free_k[0] and cycle_todo and col != cycle_col) or (col == c.WHITE and my_k_d[i] == c.B8 and any(rf == c.A8 and rt == c.B7 for rf, rt in br_todo)):
                    continue
                p = knight_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=c_mask)
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False, False

        # Ready pawns
        for idx, (pf, pt) in enumerate(my_p):
            if pawn_ready(col, pf, pt):
                m = c.Move(pf, pt)
                if cur.is_legal(m):
                    b2 = cur.copy(stack=False); b2.push(m)
                    if not b2.is_check(): my_p.pop(idx); return m, False, False

        # Non-waiter knights
        for i in range(len(my_k)):
            if my_k[i] is None or i == wait_idx or is_sac_knight(col, i): continue
            if my_k[i] != my_k_d[i] and not (e_mask & (1 << my_k_d[i])):
                p = knight_path(my_k[i], my_k_d[i], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[i]))
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[i], nxt)
                    if cur.is_legal(m): my_k[i] = nxt; return m, False, False

        # Waiter knight
        if wait_idx is not None and my_k[wait_idx] is not None and my_k[wait_idx] != my_k_d[wait_idx] and not is_sac_knight(col, wait_idx):
            if not (cycle_todo and col != cycle_col and my_k_d[wait_idx] in my_trapped) and not (e_mask & (1 << my_k_d[wait_idx])):
                p = knight_path(my_k[wait_idx], my_k_d[wait_idx], cur.occupied, ek, forbidden_mask=(c_mask | e_mask) & ~(1 << my_k_d[wait_idx]))
                if p:
                    nxt = p[0][1]; m = c.Move(my_k[wait_idx], nxt)
                    if cur.is_legal(m): my_k[wait_idx] = nxt; return m, False, False

        # Wait with knight
        order = ([wait_idx] if wait_idx is not None else []) + [j for j in range(len(my_k)) if j != wait_idx]
        for i in order:
            if my_k[i] is None: continue
            nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask | e_mask)
            if nxt is None: nxt = safe_step_for_knight(col, my_k[i], prefer_not=my_k_d[i], forbid=c_mask)
            if nxt is not None:
                orig = my_k[i]; my_k[i] = nxt
                return c.Move(orig, nxt), False, False

        # Wait with rook/slider shuttle
        sm = try_rook_or_slider_shuttle(col)
        if sm is not None:
            return sm, False, False

        return None, False, False

    for _ in range(max_steps):
        if cur.board_fen() == pre.board_fen() and cur.turn == pre.turn and not ec_pending:
            ok = True
            for lm in last_moves:
                if not cur.is_legal(lm) or cur.is_castling(lm):
                    ok = False; break
                cur.push(lm)
                if (cur.castling_rights & preserved_rooks) != preserved_rooks:
                    ok = False; break
                st = full_state(cur)
                seen[st] += 1
                if seen[st] >= 5:
                    ok = False; break
                moves.append(lm.uci())
            if ok:
                return moves
            return None

        m, is_cap, allow_chk = choose_move(cur.turn)
        if m is None:
            return None
        if not do_move(m, expect_cap=is_cap, allow_check=allow_chk):
            return None
    return None
