#!/usr/bin/env python3
"""
Stage-3 Depth-0 Solver for ALL 122 (nb=5, lp=10) 29-Piece Exits of W(30) = B(30)!
Constructs explicit BOTH-starter (White-first & Black-first) FIDE-draw-free full games
from chess.Board() via verified Checkmate-32/remove(v) prefixes (v in {c2, e2, f2, h2}),
proving W(29, 10) = B(29, 10) (0/56 empty-3 sets, 0 layouts)!
"""
from collections import deque
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
REMOVE_PATH = Path(
    '/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/'
    'Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/'
    'Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove'
)

def replay_full(starter_is_white: bool, ucis: list[str]):
    b = c.Board()
    b.turn = starter_is_white
    max_hm = 0
    for u in ucis:
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} in {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        if b.halfmove_clock > max_hm:
            max_hm = b.halfmove_clock
    return b, max_hm

def load_remove_pawns(wanted_sqs):
    """Load and verify Checkmate-32/remove prefixes for White home pawns (both starters, both end turns, KQkq)."""
    table = {}
    for line in REMOVE_PATH.read_text().splitlines():
        toks = line.split()
        if not toks:
            continue
        sq = c.parse_square(toks[0])
        if sq not in wanted_sqs:
            continue
        ucis = toks[3:]
        matched = False
        for starter in (c.WHITE, c.BLACK):
            b = c.Board()
            b.turn = starter
            ok = True
            for u in ucis:
                m = c.Move.from_uci(u)
                if not b.is_legal(m):
                    ok = False
                    break
                b.push(m)
            if ok:
                goal = c.Board()
                goal.remove_piece_at(sq)
                if (b.board_fen() == goal.board_fen()
                        and b.castling_rights == c.BB_CORNERS
                        and b.ep_square is None):
                    key = (sq, starter, b.turn)
                    assert key not in table or len(ucis) < len(table[key])
                    table[key] = ucis
                    matched = True
        assert matched, f"Failed to verify remove line for sq={c.square_name(sq)}: {line[:60]}"
    for sq in wanted_sqs:
        for st in (c.WHITE, c.BLACK):
            for et in (c.WHITE, c.BLACK):
                assert (sq, st, et) in table, f"Missing remove({c.square_name(sq)}, st={st}, et={et})"
    return table

def knight_path(occ_mask: int, forbidden_mask: int, src: int, dst: int):
    """Shortest knight path from src to dst avoiding occ_mask (except src) and forbidden_mask (except dst allowed)."""
    if src == dst:
        return [src]
    q = deque([(src, [src])])
    seen = {src}
    while q:
        u, path = q.popleft()
        atk = c.BB_KNIGHT_ATTACKS[u]
        while atk:
            lsb = atk & -atk
            v = lsb.bit_length() - 1
            atk ^= lsb
            if v in seen:
                continue
            if (occ_mask & (1 << v)) and v != dst:
                continue
            if (forbidden_mask & (1 << v)) and v != dst:
                continue
            if v == dst:
                return path + [v]
            seen.add(v)
            q.append((v, path + [v]))
    return None

def check_forbidden(color: bool) -> int:
    ek = c.E8 if color == c.WHITE else c.E1
    return c.BB_KNIGHT_ATTACKS[ek]

def solve_target_with_turn(target: c.Board, mv_uci: str, init_turn: bool):
    if mv_uci == 'a1c2':
        rem_sq = c.C2
    elif mv_uci in ('h1f2', 'g1f3'):
        rem_sq = c.F2
    elif mv_uci == 'g1e2':
        rem_sq = c.E2
    elif mv_uci == 'g1h3':
        rem_sq = c.H2
    else:
        raise ValueError(mv_uci)

    start = c.Board()
    start.remove_piece_at(rem_sq)

    t_wp = target.pieces(c.PAWN, c.WHITE)
    t_bp = target.pieces(c.PAWN, c.BLACK)
    t_wr = target.pieces(c.ROOK, c.WHITE)
    t_br = target.pieces(c.ROOK, c.BLACK)
    t_wn = list(target.pieces(c.KNIGHT, c.WHITE))
    t_bn = list(target.pieces(c.KNIGHT, c.BLACK))
    assert len(t_wn) == 1
    w_surv_dst = t_wn[0]
    t_bb = target.pieces(c.BISHOP, c.BLACK)
    is_oxp35 = (c.H3 in t_bb)

    if is_oxp35:
        b_cap_from, b_cap_to = c.D7, c.C6
        w_cap_from, w_cap_to = None, None
        assert set(t_bn) == {c.B3, c.C2}
        b_final_dst = c.C2
        b0_dst = c.B3
    else:
        if c.B7 not in t_bp and c.C6 in t_bp:
            b_cap_from, b_cap_to = c.B7, c.C6
        elif c.G7 not in t_bp and c.F6 in t_bp:
            b_cap_from, b_cap_to = c.G7, c.F6
        elif c.H7 not in t_bp and c.G6 in t_bp:
            b_cap_from, b_cap_to = c.H7, c.G6
        elif c.A7 not in t_bp and c.B6 in t_bp:
            b_cap_from, b_cap_to = c.A7, c.B6
        else:
            raise RuntimeError(f"Unknown Black PxN in {target.fen()}")

        if c.A2 not in t_wp and c.B3 in t_wp:
            w_cap_from, w_cap_to = c.A2, c.B3
        elif c.H2 not in t_wp and c.G3 in t_wp:
            w_cap_from, w_cap_to = c.H2, c.G3
        elif c.G2 not in t_wp and c.H3 in t_wp:
            w_cap_from, w_cap_to = c.G2, c.H3
        elif c.B2 not in t_wp and c.A3 in t_wp:
            w_cap_from, w_cap_to = c.B2, c.A3
        else:
            raise RuntimeError(f"Unknown White PxN in {target.fen()}")

        assert len(t_bn) == 1
        b_final_dst = t_bn[0]
        b0_dst = w_cap_to

    w_pawns_post = []
    if c.A2 not in t_wp and w_cap_from != c.A2:
        if c.A3 in t_wp:
            w_pawns_post.append((c.A2, c.A3))
        elif c.A4 in t_wp:
            w_pawns_post.append((c.A2, c.A3))
            w_pawns_post.append((c.A3, c.A4))
    if c.F2 not in t_wp and rem_sq != c.F2 and c.F3 in t_wp:
        w_pawns_post.append((c.F2, c.F3))
    if c.H2 not in t_wp and rem_sq != c.H2 and w_cap_from != c.H2 and c.H3 in t_wp:
        w_pawns_post.append((c.H2, c.H3))

    b_pawns_post = []
    if c.A7 not in t_bp and b_cap_from != c.A7 and c.A6 in t_bp:
        b_pawns_post.append((c.A7, c.A6))
    if c.F7 not in t_bp and c.F6 in t_bp:
        b_pawns_post.append((c.F7, c.F6))
    if c.H7 not in t_bp and b_cap_from != c.H7 and c.H6 in t_bp:
        b_pawns_post.append((c.H7, c.H6))

    w_rooks_post = []
    if c.A1 not in t_wr:
        dst = c.B1 if c.B1 in t_wr else c.A2
        assert dst in t_wr
        w_rooks_post.append((c.A1, dst))
    if c.H1 not in t_wr:
        dst = c.G1 if c.G1 in t_wr else c.H2
        assert dst in t_wr
        w_rooks_post.append((c.H1, dst))

    b_rooks_pre_wn = []
    b_rooks_post_wn = []
    if c.A8 not in t_br:
        dst = c.B8 if c.B8 in t_br else c.A7
        assert dst in t_br
        if w_surv_dst == c.A8:
            b_rooks_pre_wn.append((c.A8, dst))
        else:
            b_rooks_post_wn.append((c.A8, dst))
    if c.H8 not in t_br:
        dst = c.G8 if c.G8 in t_br else c.H7
        assert dst in t_br
        if w_surv_dst == c.H8:
            b_rooks_pre_wn.append((c.H8, dst))
        else:
            b_rooks_post_wn.append((c.H8, dst))

    reserved_w_move = None
    if is_oxp35:
        assert len(w_rooks_post) == 1
        reserved_w_move = w_rooks_post.pop()

    cur = start.copy(stack=False)
    cur.turn = init_turn
    moves: list[str] = []

    w_n = [c.B1, c.G1]
    b_n = [c.B8, c.G8]

    def push_mv(u: int, v: int, allow_check: bool = False):
        m = c.Move(u, v)
        assert cur.is_legal(m), f"Illegal {m.uci()} on {cur.fen()}"
        cur.push(m)
        if not allow_check:
            assert not cur.is_check(), f"Unexpected check after {m.uci()} on {cur.fen()}"
        moves.append(m.uci())
        assert len(moves) < 120, f"Loop detected! last 10 moves={moves[-10:]} fen={cur.fen()} w_n={w_n} b_n={b_n}"

    def safe_hop(color: bool, sq: int, avoid: set[int]) -> int:
        forb = check_forbidden(color)
        atk = c.BB_KNIGHT_ATTACKS[sq]
        cands = []
        while atk:
            lsb = atk & -atk
            v = lsb.bit_length() - 1
            atk ^= lsb
            if cur.piece_at(v) is not None:
                continue
            if forb & (1 << v):
                continue
            if v in avoid:
                continue
            r = c.square_rank(v)
            f = c.square_file(v)
            cands.append((abs(r - 3.5) + 0.3 * abs(f - 3.5), v))
        cands.sort()
        assert cands, f"No safe hop for {color} N@{c.square_name(sq)} on {cur.fen()}"
        return cands[0][1]

    def shuttle(color: bool, k_idx: int, avoid: set[int]):
        kn = w_n if color == c.WHITE else b_n
        u = kn[k_idx]
        v = safe_hop(color, u, avoid)
        push_mv(u, v)
        kn[k_idx] = v

    def do_as(color: bool, u: int, v: int, avoid: set[int] = set()):
        if cur.turn != color:
            if cur.turn == c.WHITE:
                shuttle(c.WHITE, 1, avoid | {u, v})
            else:
                shuttle(c.BLACK, 1, avoid | {u, v})
        push_mv(u, v)

    def route_kn(color: bool, k_idx: int, dst: int, extra_avoid: set[int] = set()):
        kn = w_n if color == c.WHITE else b_n
        forb = check_forbidden(color)
        for sq in extra_avoid:
            forb |= (1 << sq)
        while kn[k_idx] != dst:
            path = knight_path(cur.occupied, forb, kn[k_idx], dst)
            assert path is not None, f"No path {c.square_name(kn[k_idx])}->{c.square_name(dst)} on {cur.fen()}"
            if cur.turn != color:
                avoid_path = extra_avoid | set(path)
                if cur.turn == c.WHITE:
                    shuttle(c.WHITE, 1, avoid_path)
                else:
                    shuttle(c.BLACK, 1, avoid_path)
                continue
            nxt = path[1]
            push_mv(kn[k_idx], nxt)
            kn[k_idx] = nxt

    # Phase 1: Evacuate both Black knights to d5, e5
    route_kn(c.BLACK, 0, c.D5, {c.B6, c.C6, c.F6, c.G6})
    route_kn(c.BLACK, 1, c.E5, {c.B6, c.C6, c.F6, c.G6, c.D5})

    # Phase 2: Pre-WN Black rook moves
    for r_from, r_to in b_rooks_pre_wn:
        do_as(c.BLACK, r_from, r_to, avoid={r_from, r_to})

    # Phase 3: Move White surviving knight w_n[0] -> w_surv_dst
    route_kn(c.WHITE, 0, w_surv_dst)

    # Phase 4: Move w_n[1] -> d4 (vacates g1/b1 for rooks)
    route_kn(c.WHITE, 1, c.D4, {c.B1, c.G1, c.D5, c.E5})

    # Phase 5: Black pawn steps + remaining Black rook moves
    for p_from, p_to in b_pawns_post:
        for idx in (0, 1):
            if b_n[idx] == p_to:
                route_kn(c.BLACK, idx, c.C4 if idx == 0 else c.F5, {p_to})
        if w_n[1] == p_to:
            route_kn(c.WHITE, 1, c.D4, {p_to})
        do_as(c.BLACK, p_from, p_to, avoid={p_from, p_to})

    for r_from, r_to in b_rooks_post_wn:
        do_as(c.BLACK, r_from, r_to, avoid={r_from, r_to})

    # Phase 6: White pawn steps + non-reserved White rook moves
    for p_from, p_to in w_pawns_post:
        for idx in (0, 1):
            if b_n[idx] == p_to:
                route_kn(c.BLACK, idx, c.C4 if idx == 0 else c.F5, {p_to})
        if w_n[1] == p_to:
            route_kn(c.WHITE, 1, c.D4, {p_to})
        do_as(c.WHITE, p_from, p_to, avoid={p_from, p_to})

    for r_from, r_to in w_rooks_post:
        do_as(c.WHITE, r_from, r_to, avoid={r_from, r_to})

    # Phase 7: Stage b_n[0] -> b0_dst
    bc8_diag = {c.D7, c.E6, c.F5, c.G4, c.H3} if is_oxp35 else set()
    res_sqs = {reserved_w_move[0], reserved_w_move[1]} if reserved_w_move else set()
    avoid_fin = bc8_diag | res_sqs | {b_cap_to, b0_dst, w_surv_dst}
    if w_n[1] == b0_dst:
        route_kn(c.WHITE, 1, c.E4, {b0_dst})
    if b_n[1] == b0_dst:
        route_kn(c.BLACK, 1, c.E5, {b0_dst})
    route_kn(c.BLACK, 0, b0_dst, avoid_fin - {b0_dst})

    # Phase 8: Pick reachable central (w_pre, w_alt, b_stage)!
    w_forb = check_forbidden(c.WHITE)
    b_forb = check_forbidden(c.BLACK)
    def center_key(s):
        return (abs(c.square_rank(s) - 3.5) + 0.3 * abs(c.square_file(s) - 3.5), s)

    w_cands = []
    atk = c.BB_KNIGHT_ATTACKS[b_cap_to]
    while atk:
        lsb = atk & -atk; s = lsb.bit_length() - 1; atk ^= lsb
        if s in avoid_fin or (w_forb & (1 << s)): continue
        if cur.piece_at(s) is not None and s not in (w_n[1], b_n[1]): continue
        w_cands.append(s)
    w_cands.sort(key=center_key)

    b_cands = []
    atk = c.BB_KNIGHT_ATTACKS[b_final_dst]
    while atk:
        lsb = atk & -atk; s = lsb.bit_length() - 1; atk ^= lsb
        if s in avoid_fin or (b_forb & (1 << s)): continue
        if cur.piece_at(s) is not None and s not in (w_n[1], b_n[1]): continue
        b_cands.append(s)
    b_cands.sort(key=center_key)

    # Pick first (w_pre, w_alt, b_stage) where BOTH w_pre and b_stage are reachable!
    w_pre = w_alt = b_stage = None
    for ws in w_cands:
        # Check w_pre has a safe hop w_alt
        for bs in b_cands:
            if ws == bs: continue
            # Find w_alt adjacent to ws
            wa = None
            atk2 = c.BB_KNIGHT_ATTACKS[ws]
            wa_cands = []
            while atk2:
                lsb = atk2 & -atk2; s = lsb.bit_length() - 1; atk2 ^= lsb
                if s in avoid_fin or s == bs or (w_forb & (1 << s)): continue
                if cur.piece_at(s) is not None and s not in (w_n[1], b_n[1]): continue
                wa_cands.append(s)
            wa_cands.sort(key=center_key)
            for cand_wa in wa_cands:
                # Test reachability of b_stage avoiding avoid_fin | {ws, cand_wa}
                fb = b_forb
                for sq in (avoid_fin | {ws, cand_wa}):
                    fb |= (1 << sq)
                occ_test = (cur.occupied & ~(1 << w_n[1])) | (1 << ws)
                if knight_path(occ_test, fb, b_n[1], bs) is not None:
                    w_pre, w_alt, b_stage = ws, cand_wa, bs
                    break
            if w_pre is not None:
                break
        if w_pre is not None:
            break
    assert w_pre is not None, f"No reachable (w_pre, w_alt, b_stage) on {cur.fen()}"

    # If b_n[1] currently sits on w_pre or w_alt, nudge it out first!
    if b_n[1] in (w_pre, w_alt):
        hop = safe_hop(c.BLACK, b_n[1], avoid_fin | {w_pre, w_alt})
        do_as(c.BLACK, b_n[1], hop, avoid=avoid_fin | {w_pre, w_alt})
        b_n[1] = hop

    route_kn(c.WHITE, 1, w_pre, avoid_fin)
    # If b_n[1] bounced onto w_alt while routing w_n[1], pick fresh w_alt or nudge b_n[1]
    if b_n[1] == w_alt:
        hop = safe_hop(c.BLACK, b_n[1], avoid_fin | {w_pre, w_alt})
        do_as(c.BLACK, b_n[1], hop, avoid=avoid_fin | {w_pre, w_alt})
        b_n[1] = hop
        if w_n[1] != w_pre:
            route_kn(c.WHITE, 1, w_pre, avoid_fin)

    forb_b = check_forbidden(c.BLACK)
    for sq in (avoid_fin | {w_pre, w_alt}):
        forb_b |= (1 << sq)
    while b_n[1] != b_stage:
        if cur.turn == c.WHITE:
            nxt_w = w_alt if w_n[1] == w_pre else w_pre
            push_mv(w_n[1], nxt_w)
            w_n[1] = nxt_w
        else:
            path = knight_path(cur.occupied, forb_b, b_n[1], b_stage)
            assert path is not None, f"No path b_n[1] {c.square_name(b_n[1])}->{c.square_name(b_stage)} on {cur.fen()}"
            push_mv(b_n[1], path[1])
            b_n[1] = path[1]

    if cur.turn != c.WHITE or w_n[1] != w_pre:
        return None

    # Phase 9: Finale!
    push_mv(w_pre, b_cap_to, allow_check=True)
    push_mv(b_cap_from, b_cap_to)
    if is_oxp35:
        push_mv(c.H2, c.H3)
        push_mv(c.C8, c.H3)
        push_mv(reserved_w_move[0], reserved_w_move[1])
        push_mv(b_stage, b_final_dst, allow_check=True)
    else:
        push_mv(w_cap_from, w_cap_to)
        push_mv(b_stage, b_final_dst, allow_check=True)

    assert cur.board_fen() == target.board_fen(), f"Board mismatch!\n got: {cur.fen()}\nwant: {target.fen()}"
    assert cur.turn == target.turn
    assert (cur.castling_rights & target.castling_rights) == target.castling_rights
    assert cur.ep_square is None
    return rem_sq, init_turn, moves

def solve_target_both_turns(target: c.Board, mv_uci: str):
    for try_turn in (c.BLACK, c.WHITE):
        res = solve_target_with_turn(target, mv_uci, try_turn)
        if res is not None:
            return res
    raise RuntimeError(f"Failed both init_turns for {mv_uci} | {target.fen()}")

def main():
    rem_table = load_remove_pawns({c.C2, c.E2, c.F2, c.H2})
    print(f"Loaded and verified {len(rem_table)} Checkmate-32/remove prefixes (c2,e2,f2,h2 x 2 starters x 2 turns).")

    lines = (STAGE3 / 'py_low_and_510_hits.txt').read_text().splitlines()
    assert len(lines) == 122
    out_lines = []
    max_hm_all = 0
    max_len_all = 0
    for idx, l in enumerate(lines):
        parts = [x.strip() for x in l.split('|')]
        src, ctx, mv_uci, fen_after = parts[1], parts[3], parts[4].split('=')[1], parts[7]
        target = c.Board(fen_after)
        rem_sq, init_turn, suf = solve_target_both_turns(target, mv_uci)

        w_full = rem_table[(rem_sq, c.WHITE, init_turn)] + suf
        b_full = rem_table[(rem_sq, c.BLACK, init_turn)] + suf
        for starter, full in ((c.WHITE, w_full), (c.BLACK, b_full)):
            b_end, hm = replay_full(starter, full)
            assert b_end.board_fen() == target.board_fen()
            assert b_end.turn == target.turn
            assert (b_end.castling_rights & target.castling_rights) == target.castling_rights
            assert b_end.ep_square is None
            assert len(b_end.piece_map()) == 29
            max_hm_all = max(max_hm_all, hm)
            max_len_all = max(max_len_all, len(full))

        out_lines.append(
            f"{idx} | {src} | {ctx} | {mv_uci} | {' '.join(fen_after.split()[:4])} | "
            f"{c.square_name(rem_sq)} | {'w' if init_turn else 'b'} | "
            f"{' '.join(w_full)} | {' '.join(b_full)}"
        )

    out_path = STAGE3 / 'certs_122_29p10p.txt'
    out_path.write_text('\n'.join(out_lines) + '\n')
    print(f"SUCCESS: ALL {len(out_lines)} / 122 (nb=5, lp=10) 29-piece targets CLOSED at Depth 0!")
    print(f"  Total verified full chess.Board() games: {2 * len(out_lines)} (122 White-first + 122 Black-first)")
    print(f"  FIDE draw checks: 0 75-move draws, 0 5-fold draws (max_hm={max_hm_all} < 150, max_len={max_len_all})")
    print(f"  Saved to {out_path}")

if __name__ == '__main__':
    main()
