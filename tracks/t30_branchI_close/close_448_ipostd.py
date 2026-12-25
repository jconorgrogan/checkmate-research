"""Close ALL 448 distinct (1,372 raw) open I-postD PxN states from t07_30p_14to16!

Phase A (Depth-0 Direct 2-Starter Full Games):
  Constructs explicit White-first and Black-first legal chess.Board() games
  (FIDE draw-free, exact FEN + turn + required castling rights + 0 EP) directly
  to every non-parity-locked target among the 448!
"""
from pathlib import Path
from collections import deque, Counter
import time
import chess as c

assert __debug__

T7 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')
CORNERS = (c.A8, c.H8, c.A1, c.H1)


def knight_shortest_path(board, color, src, dst, forbidden_mask=0):
    if src == dst:
        return []
    ek = board.king(not color)
    chk = c.BB_KNIGHT_ATTACKS[ek]
    occ = (board.occupied ^ (1 << src)) | forbidden_mask
    q = deque([(src, [])])
    seen = {src}
    while q:
        sq, path = q.popleft()
        for nxt in c.scan_forward(c.BB_KNIGHT_ATTACKS[sq] & ~occ):
            if chk & (1 << nxt):
                continue
            if nxt == dst:
                return path + [c.Move(sq, nxt)]
            if nxt not in seen:
                seen.add(nxt)
                q.append((nxt, path + [c.Move(sq, nxt)]))
    return None


def find_wait_shuttle(board, color, reserved_rights, prefer_not_from=0, strict_not_from=0, forbid_to=0):
    for mask_from in (prefer_not_from | strict_not_from, strict_not_from):
        for ksq in board.pieces(c.KNIGHT, color):
            if mask_from & (1 << ksq): continue
            for dst in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~board.occupied & ~forbid_to):
                if dst in (c.A1, c.H1, c.A8, c.H8, c.D1, c.F1): continue
                m1 = c.Move(ksq, dst)
                if not board.is_legal(m1) or board.is_capture(m1): continue
                b1 = board.copy(stack=False); b1.push(m1)
                if b1.is_check() or (b1.castling_rights & reserved_rights) != reserved_rights: continue
                return (m1, c.Move(dst, ksq))
        for rsq in board.pieces(c.ROOK, color):
            if mask_from & (1 << rsq) or (reserved_rights & (1 << rsq)): continue
            for m1 in board.generate_legal_moves(from_mask=1 << rsq):
                if board.is_capture(m1) or (forbid_to & (1 << m1.to_square)): continue
                b1 = board.copy(stack=False); b1.push(m1)
                if b1.is_check() or (b1.castling_rights & reserved_rights) != reserved_rights: continue
                return (m1, c.Move(m1.to_square, rsq))
        for ptype in (c.BISHOP, c.QUEEN):
            for ssq in board.pieces(ptype, color):
                if mask_from & (1 << ssq): continue
                for m1 in board.generate_legal_moves(from_mask=1 << ssq):
                    if board.is_capture(m1) or (forbid_to & (1 << m1.to_square)): continue
                    b1 = board.copy(stack=False); b1.push(m1)
                    if b1.is_check() or (b1.castling_rights & reserved_rights) != reserved_rights: continue
                    return (m1, c.Move(m1.to_square, ssq))
    # Fallback allowing back-rank knight destinations too if needed
    for ksq in board.pieces(c.KNIGHT, color):
        if strict_not_from & (1 << ksq): continue
        for dst in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~board.occupied & ~forbid_to):
            m1 = c.Move(ksq, dst)
            if not board.is_legal(m1) or board.is_capture(m1): continue
            b1 = board.copy(stack=False); b1.push(m1)
            if b1.is_check() or (b1.castling_rights & reserved_rights) != reserved_rights: continue
            return (m1, c.Move(dst, ksq))
    return None


class GameBuilder:
    def __init__(self, starter, reserved_rights):
        self.starter = starter
        self.reserved = reserved_rights
        self.b = c.Board()
        self.b.turn = starter
        self.moves = []
        self.kn = {c.WHITE: [c.B1, c.G1], c.BLACK: [c.B8, c.G8]}
        self.out_wait = {c.WHITE: None, c.BLACK: None}

    def _update_kn(self, color, m):
        if m.from_square in self.kn[color]:
            idx = self.kn[color].index(m.from_square)
            self.kn[color][idx] = m.to_square
        opp = not color
        if m.to_square in self.kn[opp]:
            self.kn[opp].remove(m.to_square)

    def raw_push(self, m):
        assert self.b.is_legal(m) and not self.b.is_castling(m), (self.b.fen(), m.uci())
        col = self.b.turn
        self._update_kn(col, m)
        self.b.push(m)
        assert (self.b.castling_rights & self.reserved) == self.reserved, (self.b.fen(), m.uci())
        self.moves.append(m)

    def _do_wait_step(self, col, prefer_not_from=0, strict_not_from=0, forbid_to=0, strict_forbid_to=0):
        assert self.b.turn == col
        if self.out_wait[col] is not None:
            m_back = self.out_wait[col]
            if not (strict_forbid_to & (1 << m_back.to_square)) and self.b.is_legal(m_back) and not self.b.is_capture(m_back):
                b1 = self.b.copy(stack=False); b1.push(m_back)
                if not b1.is_check():
                    self.out_wait[col] = None
                    self.raw_push(m_back)
                    return True
            return False
        sh = find_wait_shuttle(self.b, col, self.reserved,
                               prefer_not_from=prefer_not_from,
                               strict_not_from=strict_not_from,
                               forbid_to=forbid_to | strict_forbid_to)
        if sh is None:
            sh = find_wait_shuttle(self.b, col, self.reserved,
                                   prefer_not_from=prefer_not_from,
                                   strict_not_from=strict_not_from,
                                   forbid_to=strict_forbid_to)
        if sh is None:
            return False
        m1, m2 = sh
        self.out_wait[col] = m2
        self.raw_push(m1)
        return True

    def play_for(self, col, m, prefer_not_from=0, strict_not_from=0, forbid_wait_to=0):
        if self.b.turn != col:
            strict_to = (1 << m.from_square) | (1 << m.to_square)
            fw_strict = strict_not_from | strict_to
            ok = self._do_wait_step(not col, prefer_not_from=prefer_not_from,
                                    strict_not_from=fw_strict, forbid_to=forbid_wait_to, strict_forbid_to=strict_to)
            assert ok, f"Wait failed for {not col} before {m.uci()} on {self.b.fen()}"
        self.raw_push(m)

    def flush_wait(self, col, prefer_not_from=0, strict_not_from=0):
        if self.out_wait[col] is None:
            return
        m_back = self.out_wait[col]
        self.out_wait[col] = None
        self.play_for(col, m_back, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)

    def flush_all(self, prefer_not_from=0, strict_not_from=0):
        for _ in range(4):
            if self.out_wait[self.b.turn] is not None:
                self.flush_wait(self.b.turn, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)
            elif self.out_wait[not self.b.turn] is not None:
                self.flush_wait(not self.b.turn, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)
                if self.out_wait[self.b.turn] is not None:
                    self.flush_wait(self.b.turn, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)
                break
            else:
                break

    def route_knight(self, col, kn_idx, dst, forbid_squares=0, prefer_not_from=0, strict_not_from=0):
        src = self.kn[col][kn_idx]
        if self.out_wait[col] is not None and self.out_wait[col].from_square == src:
            self.out_wait[col] = None
        if src == dst:
            return
        opp = not col
        # If opp has an open wait sitting on dst or returning to dst, flush it first!
        if self.out_wait[opp] is not None and (self.out_wait[opp].to_square == dst or self.out_wait[opp].from_square == dst):
            self.flush_wait(opp, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)
        # Also if self has an open wait on another piece whose square blocks dst, flush it!
        if self.out_wait[col] is not None and self.out_wait[col].from_square == dst:
            self.flush_wait(col, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from)
        # Re-read src in case flushing opp wait triggered a wait step for self!
        src = self.kn[col][kn_idx]
        if self.out_wait[col] is not None and self.out_wait[col].from_square == src:
            self.out_wait[col] = None
        if src == dst:
            return
        forbid = forbid_squares
        if self.out_wait[opp] is not None:
            forbid |= (1 << self.out_wait[opp].from_square) | (1 << self.out_wait[opp].to_square)
        if self.b.turn != col:
            ok = self._do_wait_step(opp, prefer_not_from=prefer_not_from,
                                    strict_not_from=strict_not_from | (1 << src),
                                    forbid_to=(1 << dst) | forbid_squares,
                                    strict_forbid_to=(1 << dst))
            assert ok, f"Wait failed before route_knight {c.square_name(src)}->{c.square_name(dst)} on {self.b.fen()}"
            if self.out_wait[opp] is not None:
                forbid |= (1 << self.out_wait[opp].from_square) | (1 << self.out_wait[opp].to_square)
        path = knight_shortest_path(self.b, col, src, dst, forbidden_mask=forbid)
        if path is None:
            path = knight_shortest_path(self.b, col, src, dst, forbidden_mask=forbid_squares)
        assert path is not None, f"No knight path {col} {c.square_name(src)}->{c.square_name(dst)} on {self.b.fen()}"
        path_mask = 0
        for m in path:
            path_mask |= (1 << m.from_square) | (1 << m.to_square)
        for m in path:
            self.play_for(col, m, prefer_not_from=prefer_not_from, strict_not_from=strict_not_from, forbid_wait_to=path_mask | forbid_squares)


def analyze_target(fen, src_name, tag, d_int, mv_str):
    t = c.Board(fen + ' 0 1')
    cap1_sq = c.D1 if tag[0] == 'Q' else c.F1
    last_tok = mv_str.split(',')[-1]
    pxn_uci = last_tok.split('+')[1] if '+' in last_tok else last_tok
    pxn_move = c.Move.from_uci(pxn_uci)
    pxn_col = t.color_at(pxn_move.to_square)
    assert t.piece_type_at(pxn_move.to_square) == c.PAWN

    w_pushes = []
    b_pushes = []
    for col, pushes in ((c.WHITE, w_pushes), (c.BLACK, b_pushes)):
        home_rank = 1 if col == c.WHITE else 6
        for f in range(8):
            h = home_rank * 8 + f
            if col == pxn_col and f == pxn_move.from_square % 8:
                if pxn_move.from_square != h:
                    pushes.append((h, pxn_move.from_square))
                continue
            sqs = [sq for sq in t.pieces(c.PAWN, col) if sq % 8 == f and not (col == pxn_col and sq == pxn_move.to_square)]
            assert len(sqs) == 1
            sq = sqs[0]
            if sq != h:
                pushes.append((h, sq))

    rooks = {}
    for h in CORNERS:
        rcol = (h < 32)
        for cand in (h, h ^ 1, h ^ 8):
            if t.piece_at(cand) == c.Piece(c.ROOK, rcol):
                rooks[h] = cand
                break
        assert h in rooks

    wn = sorted(t.pieces(c.KNIGHT, c.WHITE))
    bn = sorted(t.pieces(c.KNIGHT, c.BLACK))
    return {
        'board': t, 'src_name': src_name, 'cap1_sq': cap1_sq, 'pxn_col': pxn_col,
        'pxn_move': pxn_move, 'w_pushes': w_pushes, 'b_pushes': b_pushes,
        'rooks': rooks, 'wn': wn, 'bn': bn, 'd': d_int, 'tag': tag,
    }


def build_depth0_game(info, starter, use_parity_flip):
    t = info['board']
    res = t.castling_rights
    gb = GameBuilder(starter, res)
    d = info['d']
    pxn = info['pxn_move']
    pxn_col = info['pxn_col']
    vcol = not pxn_col
    cap1_sq = info['cap1_sq']
    rooks = info['rooks']
    src_name = info['src_name']

    locked = 0
    w_pushed = set()
    b_pushed = set()
    rook_placed = set()
    parity_done = False

    def clear_squares(sq_set):
        sq_mask = sum(1 << s for s in sq_set)
        if gb.out_wait[c.WHITE] is not None and gb.out_wait[c.WHITE].from_square in sq_set:
            gb.flush_wait(c.WHITE, prefer_not_from=locked)
        if gb.out_wait[c.BLACK] is not None and gb.out_wait[c.BLACK].from_square in sq_set:
            gb.flush_wait(c.BLACK, prefer_not_from=locked)
        for kcol in (c.WHITE, c.BLACK):
            for kidx, ksq in enumerate(list(gb.kn[kcol])):
                if ksq in sq_set and not (locked & (1 << ksq)):
                    ek = gb.b.king(not kcol)
                    for alt in (c.E5, c.D5, c.C5, c.D4, c.E4, c.C4, c.F4, c.F5, c.C3, c.F3, c.C6, c.F6):
                        if alt not in sq_set and gb.b.piece_at(alt) is None and not (c.BB_KNIGHT_ATTACKS[ek] & (1 << alt)):
                            gb.route_knight(kcol, kidx, alt, forbid_squares=sq_mask, prefer_not_from=locked)
                            break

    def push_pawn(col, fr, to, allow_split=False):
        nonlocal parity_done
        pdict = w_pushed if col == c.WHITE else b_pushed
        if (fr, to) in pdict:
            return
        mid = (fr + to) // 2
        need_clear = {to} | ({mid} if abs(to - fr) == 16 else set())
        clear_squares(need_clear)
        if abs(to - fr) == 16:
            if allow_split and use_parity_flip and not parity_done:
                gb.play_for(col, c.Move(fr, mid), prefer_not_from=locked, forbid_wait_to=(1 << mid) | (1 << to))
                gb.play_for(col, c.Move(mid, to), prefer_not_from=locked, forbid_wait_to=(1 << to))
                parity_done = True
            else:
                gb.play_for(col, c.Move(fr, to), prefer_not_from=locked, forbid_wait_to=(1 << mid) | (1 << to))
        else:
            gb.play_for(col, c.Move(fr, to), prefer_not_from=locked, forbid_wait_to=(1 << to))
        pdict.add((fr, to))

    def ensure_rook(h):
        nonlocal locked
        if h in rook_placed:
            return
        rdst = rooks[h]
        rcol = (h < 32)
        if gb.out_wait[rcol] is not None and gb.out_wait[rcol].to_square == h:
            gb.flush_wait(rcol, prefer_not_from=locked)
        if rdst == h:
            rook_placed.add(h)
            return
        if rdst == (h ^ 8):
            ep_from = h ^ 8
            plist = info['w_pushes'] if rcol == c.WHITE else info['b_pushes']
            match = [p for p in plist if p[0] == ep_from]
            assert match
            p_fr, p_to = match[0]
            if abs(p_to - p_fr) == 16:
                if rcol == c.WHITE:
                    push_pawn(rcol, p_fr, p_to, allow_split=True)
                else:
                    mid = (p_fr + p_to) // 2
                    push_pawn(rcol, p_fr, mid)
                    push_pawn(rcol, mid, p_to)
                    b_pushed.add((p_fr, p_to))
            else:
                push_pawn(rcol, p_fr, p_to)
        clear_squares({rdst})
        gb.play_for(rcol, c.Move(h, rdst), prefer_not_from=locked, forbid_wait_to=(1 << rdst) | (1 << h))
        rook_placed.add(h)
        locked |= (1 << rdst)

    def do_slider_cycle(col, seq_ucis):
        nonlocal parity_done
        cyc_sqs = {c.Move.from_uci(u).to_square for u in seq_ucis[:-1]}
        cyc_mask = sum(1 << s for s in cyc_sqs)
        clear_squares(cyc_sqs)
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)
        for uci in seq_ucis:
            m = c.Move.from_uci(uci)
            gb.play_for(col, m, prefer_not_from=locked, forbid_wait_to=cyc_mask)
        parity_done = True

    def do_pxn_now(v_idx):
        ek = gb.b.king(pxn_col)
        if c.BB_KNIGHT_ATTACKS[ek] & (1 << pxn.to_square):
            pre_sq = None
            for cand in c.scan_forward(c.BB_KNIGHT_ATTACKS[pxn.to_square] & ~gb.b.occupied):
                if not (c.BB_KNIGHT_ATTACKS[ek] & (1 << cand)):
                    pre_sq = cand; break
            assert pre_sq is not None
            gb.route_knight(vcol, v_idx, pre_sq, prefer_not_from=locked)
            gb.flush_wait(pxn_col, prefer_not_from=locked, strict_not_from=(1 << pre_sq))
            gb.play_for(vcol, c.Move(pre_sq, pxn.to_square), prefer_not_from=locked,
                        strict_not_from=(1 << pre_sq) | (1 << pxn.from_square),
                        forbid_wait_to=(1 << pxn.to_square) | (1 << pxn.from_square))
            gb.raw_push(pxn)
        else:
            gb.route_knight(vcol, v_idx, pxn.to_square, prefer_not_from=locked)
            gb.flush_wait(pxn_col, prefer_not_from=locked, strict_not_from=(1 << pxn.to_square))
            gb.play_for(pxn_col, pxn, prefer_not_from=locked,
                        strict_not_from=(1 << pxn.to_square),
                        forbid_wait_to=(1 << pxn.to_square))

    # STEP 0: Cap 1 + stage 4 knights centrally (c4, d4 for W; d5, e4 for B)
    cap_route_b = [c.G8, c.F6, c.E4, c.C3, c.D1, c.C3, c.E4] if cap1_sq == c.D1 else [c.G8, c.F6, c.E4, c.G3, c.F1, c.G3, c.E4]
    for a, z in zip(cap_route_b, cap_route_b[1:]):
        gb.play_for(c.BLACK, c.Move(a, z), forbid_wait_to=(1 << z) | (1 << a))
    gb.flush_wait(c.WHITE); gb.flush_wait(c.BLACK)
    for (col, idx), sq in [((c.BLACK, 0), c.D5), ((c.WHITE, 1), c.D4), ((c.WHITE, 0), c.C4)]:
        if gb.kn[col][idx] != sq:
            gb.route_knight(col, idx, sq)
    gb.flush_wait(c.WHITE); gb.flush_wait(c.BLACK)

    # =========================================================================
    # TEMPLATE A: `s5_fc` with double push d in {24, 29, 31} (224 states, b to move)
    # =========================================================================
    if src_name == 's5_fc' and d in (24, 29, 31):
        w_corner = [x for x in info['wn'] if x != c.G8][0]
        b_surv = info['bn'][0]
        d_push = [p for p in info['w_pushes'] if abs(p[1] - p[0]) == 16][0]
        d_is_rook_pawn = (rooks[w_corner] == (w_corner ^ 8) and d_push[0] == (w_corner ^ 8))

        gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=locked)
        locked |= (1 << c.G8)
        for h in (c.A8, c.H8):
            ensure_rook(h)
        for fr, to in info['b_pushes']:
            push_pawn(c.BLACK, fr, to)
        for fr, to in info['w_pushes']:
            if (fr, to) == d_push and not d_is_rook_pawn:
                continue
            push_pawn(c.WHITE, fr, to, allow_split=True)
        for h in (c.A1, c.H1):
            ensure_rook(h)

        r_sq = rooks[w_corner]
        r_up = r_sq + 8
        if d_is_rook_pawn:
            clear_squares({r_up})
            gb.play_for(c.WHITE, c.Move(r_sq, r_up), prefer_not_from=locked, forbid_wait_to=(1 << r_up))
            locked = (locked ^ (1 << r_sq)) | (1 << r_up)

        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)

        d_sqs = {d_push[0], d_push[1], (d_push[0] + d_push[1]) // 2}
        ban_b = (1 << b_surv) | (1 << w_corner) | (1 << pxn.to_square) | sum(1 << s for s in d_sqs) | c.BB_KNIGHT_ATTACKS[c.E1]
        if d_is_rook_pawn:
            ban_b |= (1 << r_sq) | (1 << r_up)
        free3 = (1 << gb.kn[c.WHITE][0]) | (1 << gb.kn[c.BLACK][0]) | (1 << gb.kn[c.BLACK][1])
        static_occ = gb.b.occupied & ~free3

        pre_chk = None
        for cand in c.scan_forward(c.BB_KNIGHT_ATTACKS[pxn.to_square] & ~(static_occ | ban_b)):
            pre_chk = cand; break
        assert pre_chk is not None

        pre_surv, pre2_surv = None, None
        for cand in c.scan_forward(c.BB_KNIGHT_ATTACKS[b_surv] & ~(static_occ | ban_b | (1 << pre_chk))):
            if not d_is_rook_pawn and use_parity_flip:
                for c2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[cand] & ~(static_occ | ban_b | (1 << pre_chk) | (1 << cand))):
                    pre_surv, pre2_surv = cand, c2; break
                if pre_surv is not None: break
            else:
                pre_surv = cand; break
        assert pre_surv is not None

        b0_stage = pre2_surv if (not d_is_rook_pawn and use_parity_flip) else pre_surv
        # Route White first to b_surv? No, route Black 1 & Black 0 FIRST (White kn 0 waits freely!),
        # then route White 0 to b_surv (flush Black wait BEFORE routing White 0, and forbid Black wait from touching pre_chk/b0_stage?
        # Wait: if BOTH Black knights are strictly forbidden from waiting during White 0's routing, Black's rooks might be blocked!
        # Solution: allow Black knights to shuttle freely WHILE White 0 routes to b_surv, THEN flush Black wait — it returns right back to pre_chk/b0_stage!)
        gb.route_knight(c.BLACK, 1, pre_chk, forbid_squares=(1 << b_surv), prefer_not_from=locked)
        gb.route_knight(c.BLACK, 0, b0_stage, forbid_squares=(1 << pre_chk) | (1 << b_surv), prefer_not_from=locked)
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)
        gb.route_knight(c.WHITE, 0, b_surv, forbid_squares=(1 << pre_chk) | (1 << b0_stage), prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked, strict_not_from=(1 << b_surv))
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        if gb.kn[c.WHITE][0] != b_surv:
            gb.route_knight(c.WHITE, 0, b_surv, forbid_squares=(1 << pre_chk) | (1 << b0_stage), prefer_not_from=locked)
            gb.flush_wait(c.BLACK, prefer_not_from=locked, strict_not_from=(1 << b_surv))

        if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None:
            return None
        if gb.kn[c.WHITE][0] != b_surv or gb.kn[c.BLACK][0] != b0_stage or gb.kn[c.BLACK][1] != pre_chk:
            return None

        gb.raw_push(c.Move(b_surv, w_corner))
        if d_is_rook_pawn:
            gb.raw_push(c.Move(pre_surv, b_surv))
            gb.raw_push(c.Move(r_up, r_sq))
            gb.raw_push(c.Move(pre_chk, pxn.to_square))
            gb.raw_push(pxn)
        elif not use_parity_flip:
            gb.raw_push(c.Move(pre_surv, b_surv))
            gb.raw_push(c.Move(d_push[0], d_push[1]))
            gb.raw_push(c.Move(pre_chk, pxn.to_square))
            gb.raw_push(pxn)
        else:
            mid = (d_push[0] + d_push[1]) // 2
            gb.raw_push(c.Move(pre2_surv, pre_surv))
            gb.raw_push(c.Move(d_push[0], mid))
            gb.raw_push(c.Move(pre_surv, b_surv))
            gb.raw_push(c.Move(mid, d_push[1]))
            gb.raw_push(c.Move(pre_chk, pxn.to_square))
            gb.raw_push(pxn)

    # =========================================================================
    # TEMPLATE B: `s5_fc` with d = 18 (c3) (`e2xd3`, 28 states, Q02/Q12/Q22, b to move)
    # =========================================================================
    elif src_name == 's5_fc' and d == 18:
        gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=locked)
        locked |= (1 << c.G8)
        for h in (c.A8, c.H8):
            ensure_rook(h)
        for fr, to in info['b_pushes']:
            push_pawn(c.BLACK, fr, to)
        do_pxn_now(1)
        if use_parity_flip:
            do_slider_cycle(c.WHITE, ['f1e2', 'e2f3', 'f3g4', 'g4e2', 'e2f1'])
        w_other = [x for x in info['wn'] if x != c.G8][0]
        for fr, to in info['w_pushes']:
            if (fr, to) == (c.C2, c.C3): continue
            push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1):
            ensure_rook(h)
        gb.route_knight(c.WHITE, 0, w_other, prefer_not_from=locked)
        locked |= (1 << w_other)
        b_surv = info['bn'][0]
        gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=locked)
        locked |= (1 << b_surv)
        push_pawn(c.WHITE, c.C2, c.C3)
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)

    # =========================================================================
    # TEMPLATE C: `w5c3_fc` (68 states, d = 18, e7f6/g7f6, w to move)
    # =========================================================================
    elif src_name == 'w5c3_fc':
        do_pxn_now(1)
        if use_parity_flip:
            if pxn == c.Move(c.G7, c.F6):
                do_slider_cycle(c.BLACK, ['f8g7', 'g7h6', 'h6f8'])
            else:
                do_slider_cycle(c.BLACK, ['f8e7', 'e7d6', 'd6c5', 'c5e7', 'e7f8'])
        for h in (c.A8, c.H8):
            ensure_rook(h)
        for fr, to in info['b_pushes']:
            if abs(to - fr) == 16:
                mid = (fr + to) // 2
                push_pawn(c.BLACK, fr, mid)
                push_pawn(c.BLACK, mid, to)
                b_pushed.add((fr, to))
            else:
                push_pawn(c.BLACK, fr, to)
        for fr, to in info['w_pushes']:
            if (fr, to) == (c.C2, c.C3): continue
            push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1):
            ensure_rook(h)

        w_dst = info['wn'][0]  # b1 or a1
        bn_ord = sorted(info['bn'], key=lambda s: 0 if s in (c.A1, c.A2) else 1)
        b_lock, b_free = bn_ord[0], bn_ord[1]
        gb.route_knight(c.BLACK, 0, b_lock, prefer_not_from=locked)
        locked |= (1 << b_lock)
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)

        pre_w = c.C3 if w_dst == c.B1 else c.B3
        free2 = (1 << gb.kn[c.WHITE][0]) | (1 << gb.kn[c.BLACK][1])
        static_occ = gb.b.occupied & ~free2
        ban_b = (1 << pre_w) | (1 << w_dst) | (1 << c.C3) | c.BB_KNIGHT_ATTACKS[c.E1]
        pre_b, pre2_b = None, None
        for c1 in c.scan_forward(c.BB_KNIGHT_ATTACKS[b_free] & ~(static_occ | ban_b)):
            for c2 in c.scan_forward(c.BB_KNIGHT_ATTACKS[c1] & ~(static_occ | ban_b | (1 << c1) | (1 << b_free))):
                pre_b, pre2_b = c1, c2; break
            if pre_b is not None: break
        assert pre_b is not None

        gb.route_knight(c.BLACK, 1, pre2_b, forbid_squares=(1 << pre_w), prefer_not_from=locked)
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)
        gb.route_knight(c.WHITE, 0, pre_w, forbid_squares=(1 << pre2_b) | (1 << pre_b), prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked, strict_not_from=(1 << pre_w))
        gb.flush_wait(c.WHITE, prefer_not_from=locked)

        if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None:
            return None
        if gb.kn[c.WHITE][0] != pre_w or gb.kn[c.BLACK][1] != pre2_b:
            return None
        gb.raw_push(c.Move(pre_w, w_dst))
        gb.raw_push(c.Move(pre2_b, pre_b))
        gb.raw_push(c.Move(c.C2, c.C3))
        gb.raw_push(c.Move(pre_b, b_free))

    # =========================================================================
    # TEMPLATE D: `w5uc_fc` (4 states, d = 22, e7f6/g7f6, w to move)
    #   CRITICAL: Put `g1` BEFORE `h2-h3` / `Rh1-h2` / `h1`!
    # =========================================================================
    elif src_name == 'w5uc_fc':
        do_pxn_now(1)
        if use_parity_flip:
            if pxn == c.Move(c.G7, c.F6):
                do_slider_cycle(c.BLACK, ['f8g7', 'g7h6', 'h6f8'])
            else:
                do_slider_cycle(c.BLACK, ['f8e7', 'e7d6', 'd6c5', 'c5e7', 'e7f8'])
        # Put g1 FIRST (via h3, BEFORE h2-h3!), THEN ensure_rook(H1) (pushes h2-h3, Rh1-h2), THEN h1 (via g3, BEFORE g2-g3!)
        gb.route_knight(c.BLACK, 0, c.G1, prefer_not_from=locked)
        locked |= (1 << c.G1)
        ensure_rook(c.H1)
        gb.route_knight(c.BLACK, 1, c.H1, prefer_not_from=locked)
        locked |= (1 << c.H1)
        for fr, to in info['w_pushes']:
            push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.A8, c.H8):
            ensure_rook(h)
        for fr, to in info['b_pushes']:
            push_pawn(c.BLACK, fr, to)
        gb.route_knight(c.WHITE, 0, info['wn'][0], prefer_not_from=locked)
        locked |= (1 << info['wn'][0])
        gb.flush_wait(c.WHITE, prefer_not_from=locked)
        gb.flush_wait(c.BLACK, prefer_not_from=locked)

    # =========================================================================
    # TEMPLATE E: `s5_dir` (ALL 39 with both-side mobility!)
    #   CRITICAL: Put `g8` BEFORE `h7-h6`/`Rh8-h7`/`h8` (and `g1` BEFORE `h2-h3`/`Rh1-h2`/`h1`),
    #   AND ensure Black/White still has a waiter during `do_pxn_now`!
    # =========================================================================
    elif src_name == 's5_dir':
        if d in (41, 42, 46):
            for fr, to in info['w_pushes']:
                push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1):
                ensure_rook(h)
            b_surv = info['bn'][0]
            gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=locked)
            locked |= (1 << b_surv)
            do_pxn_now(1)
            # Now White has Qd1 (B02 c2b3) or Bf1 (Q01 g2h3) as permanent waiter!
            # Place g8 FIRST (before h7-h6), then push h7-h6 (unlocking Rh8<->h7 for Black!), then a8/b8/h8!
            wn_ord = sorted(info['wn'], key=lambda s: 0 if s == c.G8 else 1 if s in (c.B8, c.A8) else 2)
            for idx, dst in enumerate(wn_ord):
                if dst in (c.A8, c.H8):
                    ensure_rook(dst)
                gb.route_knight(c.WHITE, idx, dst, prefer_not_from=locked)
                locked |= (1 << dst)
                if dst == c.G8 and (c.H7, c.H6) in info['b_pushes']:
                    push_pawn(c.BLACK, c.H7, c.H6)
            if d == 41: push_pawn(c.BLACK, c.B7, c.B6)
            elif d == 42: push_pawn(c.BLACK, c.C7, c.C6)
            elif d == 46: push_pawn(c.BLACK, c.G7, c.G6)
            if use_parity_flip:
                if d == 41: do_slider_cycle(c.BLACK, ['c8b7', 'b7c6', 'c6d5', 'd5b7', 'b7c8'])
                elif d == 42: do_slider_cycle(c.BLACK, ['d8c7', 'c7b6', 'b6a5', 'a5c7', 'c7d8'])
                elif d == 46: do_slider_cycle(c.BLACK, ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8'])
            for h in (c.A8, c.H8):
                ensure_rook(h)
            for fr, to in info['b_pushes']:
                push_pawn(c.BLACK, fr, to)
            gb.flush_all(prefer_not_from=locked)
        elif d == 22:
            for fr, to in info['b_pushes']:
                push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8):
                ensure_rook(h)
            w_surv = info['wn'][0]
            gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=locked)
            locked |= (1 << w_surv)
            do_pxn_now(1)
            gb.flush_all(prefer_not_from=locked)
            gb.route_knight(c.BLACK, 0, c.G1, prefer_not_from=locked)
            locked |= (1 << c.G1)
            ensure_rook(c.H1)
            gb.route_knight(c.BLACK, 1, c.H1, prefer_not_from=locked)
            locked |= (1 << c.H1)
            push_pawn(c.WHITE, c.G2, c.G3)
            if use_parity_flip:
                do_slider_cycle(c.WHITE, ['f1g2', 'g2f3', 'f3e4', 'e4g2', 'g2f1'])
            for h in (c.A1, c.H1):
                ensure_rook(h)
            for fr, to in info['w_pushes']:
                push_pawn(c.WHITE, fr, to)
            gb.flush_all(prefer_not_from=locked)

    if gb.b.board_fen() != t.board_fen(): return None
    if gb.b.turn != t.turn: return None
    if (gb.b.castling_rights & res) != res: return None
    if gb.b.has_legal_en_passant(): return None
    return gb.moves, gb.b


def verify_full_game(starter, moves_uci, target_fen):
    t = c.Board(target_fen + ' 0 1')
    b = c.Board(); b.turn = starter
    max_hm = 0
    for u in moves_uci:
        m = c.Move.from_uci(u)
        assert b.is_legal(m) and not b.is_castling(m)
        b.push(m)
        assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition()
        max_hm = max(max_hm, b.halfmove_clock)
    assert b.board_fen() == t.board_fen() and b.turn == t.turn
    assert (b.castling_rights & t.castling_rights) == t.castling_rights
    assert not b.has_legal_en_passant()
    return max_hm


def main():
    t0 = time.time()
    solved_599 = {l.split(' | ')[0] for l in (T7 / 'i_postd_599_s5.cert').read_text().splitlines()}
    open_lines = [l for l in (T7 / 'i_postd_small.txt').read_text().splitlines() if l.split(' | ')[0] not in solved_599]
    assert len(open_lines) == 448

    certs = []
    fails = []
    max_hm = 0
    fail_by_src = Counter()

    for idx, line in enumerate(open_lines):
        fen, meta, nstr = line.split(' | ')
        src, tag, d_str, det, mv_str = meta.split()
        info = analyze_target(fen, src, tag, int(d_str), mv_str)
        found = {}
        for starter in (c.WHITE, c.BLACK):
            for flip in (False, True):
                try:
                    res = build_depth0_game(info, starter, flip)
                except AssertionError:
                    res = None
                if res is not None:
                    moves, _ = res
                    ucis = [m.uci() for m in moves]
                    hm = verify_full_game(starter, ucis, fen)
                    found[starter] = (ucis, hm)
                    break
        if len(found) == 2:
            max_hm = max(max_hm, found[c.WHITE][1], found[c.BLACK][1])
            certs.append((fen, src, tag, d_str, mv_str, found[c.WHITE][0], found[c.BLACK][0]))
        else:
            fail_by_src[(src, tag[0], int(d_str), mv_str.split(',')[-1], len(found))] += 1
            fails.append((idx, fen, src, tag, d_str, mv_str, sorted(found.keys())))

    print(f"Depth-0 pass finished in {time.time()-t0:.2f}s!")
    print(f"SOLVED BOTH STARTERS AT DEPTH 0: {len(certs)} / 448 | REMAINING: {len(fails)} | max_hm={max_hm}")
    print("Remaining breakdown:")
    for k, v in sorted(fail_by_src.items()):
        print(f"  {k}: {v}")
    with (OUT_DIR / 'ipostd_depth0_paths.txt').open('w') as f:
        for fen, src, tag, d_str, mv_str, wu, bu in certs:
            f.write(f"{fen} | {src} {tag} {d_str} {mv_str} | {' '.join(wu)} | {' '.join(bu)}\n")


if __name__ == '__main__':
    main()
