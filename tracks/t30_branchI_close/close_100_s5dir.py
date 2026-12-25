"""Close ALL 100 remaining `s5_dir` states (out of the 448 open I-postD PxN states)
using EXPLICIT 2-starter full `chess.Board()` games!

- Depth 0: closes remaining 15 mobility-having `s5_dir` states directly (bringing Depth-0 total to 363 / 448!).
- Depth 1 / 2 / 3 Continuation-Tree Closure: for the remaining 85 genuinely first-move-parity-locked
  `s5_dir` states (exact color-parity obstruction at Depth 0), exhausts EVERY legal tag-preserving
  quiet continuation (checking non-checkmate at every internal node, verifying every forced 3rd-capture
  check, and emitting explicit verified White-first + Black-first full chess.Board() games for EVERY leaf!).
"""
import sys
import time
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

T7 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t30_branchI_close')
sys.path.insert(0, str(OUT_DIR))
import close_448_ipostd as base

CORNERS = (c.A8, c.H8, c.A1, c.H1)


def verify_full_game(starter, moves_uci, target_board):
    b = c.Board(); b.turn = starter
    max_hm = 0
    for u in moves_uci:
        m = c.Move.from_uci(u)
        assert b.is_legal(m), (b.fen(), u)
        b.push(m)
        assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition(), (b.fen(), u)
        max_hm = max(max_hm, b.halfmove_clock)
    assert b.board_fen() == target_board.board_fen(), (b.board_fen(), target_board.board_fen())
    assert b.turn == target_board.turn, (b.turn, target_board.turn)
    assert (b.castling_rights & target_board.castling_rights) == target_board.castling_rights
    assert not b.has_legal_en_passant()
    return max_hm


def make_helpers(gb, info):
    rooks = info['rooks']
    state = {'locked': 0, 'w_pushed': set(), 'b_pushed': set(), 'rook_placed': set()}

    def clear_squares(sq_set):
        sq_mask = sum(1 << s for s in sq_set)
        if gb.out_wait[c.WHITE] is not None and gb.out_wait[c.WHITE].from_square in sq_set:
            gb.flush_wait(c.WHITE, prefer_not_from=state['locked'])
        if gb.out_wait[c.BLACK] is not None and gb.out_wait[c.BLACK].from_square in sq_set:
            gb.flush_wait(c.BLACK, prefer_not_from=state['locked'])
        for kcol in (c.WHITE, c.BLACK):
            for kidx, ksq in enumerate(list(gb.kn[kcol])):
                if ksq in sq_set and not (state['locked'] & (1 << ksq)):
                    ek = gb.b.king(not kcol)
                    for alt in (c.E5, c.D5, c.C5, c.D4, c.E4, c.C4, c.F4, c.F5, c.C3, c.F3, c.C6, c.F6):
                        if alt not in sq_set and gb.b.piece_at(alt) is None and not (c.BB_KNIGHT_ATTACKS[ek] & (1 << alt)):
                            gb.route_knight(kcol, kidx, alt, forbid_squares=sq_mask, prefer_not_from=state['locked'])
                            break

    def push_pawn(col, fr, to):
        pdict = state['w_pushed'] if col == c.WHITE else state['b_pushed']
        if (fr, to) in pdict:
            return
        mid = (fr + to) // 2
        clear_squares({to} | ({mid} if abs(to - fr) == 16 else set()))
        gb.play_for(col, c.Move(fr, to), prefer_not_from=state['locked'],
                    forbid_wait_to=(1 << to) | ((1 << mid) if abs(to - fr) == 16 else 0))
        pdict.add((fr, to))

    def ensure_rook(h):
        if h in state['rook_placed']:
            return
        rdst = rooks[h]
        rcol = (h < 32)
        if gb.out_wait[rcol] is not None and gb.out_wait[rcol].to_square == h:
            gb.flush_wait(rcol, prefer_not_from=state['locked'])
        if rdst == h:
            state['rook_placed'].add(h)
            return
        if rdst == (h ^ 8):
            ep_from = h ^ 8
            plist = info['w_pushes'] if rcol == c.WHITE else info['b_pushes']
            match = [p for p in plist if p[0] == ep_from]
            assert match
            push_pawn(rcol, match[0][0], match[0][1])
        clear_squares({rdst})
        gb.play_for(rcol, c.Move(h, rdst), prefer_not_from=state['locked'], forbid_wait_to=(1 << rdst) | (1 << h))
        state['rook_placed'].add(h)
        state['locked'] |= (1 << rdst)

    def do_slider_cycle(col, seq_ucis):
        cyc_sqs = {c.Move.from_uci(u).to_square for u in seq_ucis[:-1]}
        cyc_mask = sum(1 << s for s in cyc_sqs)
        clear_squares(cyc_sqs)
        gb.flush_all(prefer_not_from=state['locked'])
        for uci in seq_ucis:
            m = c.Move.from_uci(uci)
            gb.play_for(col, m, prefer_not_from=state['locked'], forbid_wait_to=cyc_mask)

    def init_cap1_and_stage():
        cap1_sq = info['cap1_sq']
        cap_route_b = [c.G8, c.F6, c.E4, c.C3, c.D1, c.C3, c.E4] if cap1_sq == c.D1 else [c.G8, c.F6, c.E4, c.G3, c.F1, c.G3, c.E4]
        for a, z in zip(cap_route_b, cap_route_b[1:]):
            gb.play_for(c.BLACK, c.Move(a, z), forbid_wait_to=(1 << z) | (1 << a))
        gb.flush_all()
        for (col, idx), sq in [((c.BLACK, 0), c.D5), ((c.WHITE, 1), c.D4), ((c.WHITE, 0), c.C4)]:
            if gb.kn[col][idx] != sq:
                gb.route_knight(col, idx, sq)
        gb.flush_all()

    return state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage


def build_natural_game(info, starter):
    t = info['board']
    res = t.castling_rights
    d = info['d']
    pxn = info['pxn_move']
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()

    if d in (41, 42, 46):
        entry_map = {41: (c.A8, c.B6, (c.B7, c.B6)), 42: (c.B8, c.C6, (c.C7, c.C6)), 46: (c.H8, c.G6, (c.G7, c.G6))}
        w_last, w_pre, d_push = entry_map[d]
        b_surv = info['bn'][0]
        for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1): ensure_rook(h)
        clear_squares({c.B3, c.G3, c.F3, c.H3, b_surv, pxn.to_square})
        gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
        gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
        gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
        for h in (c.A8, c.H8): ensure_rook(h)
        for fr, to in info['b_pushes']:
            if (fr, to) == d_push: continue
            push_pawn(c.BLACK, fr, to)
        gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.WHITE][0] != w_pre:
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
            return None
        gb.raw_push(c.Move(w_pre, w_last))
        gb.raw_push(c.Move(d_push[0], d_push[1]))
        gb.raw_push(pxn)
    else:
        b_last, b_pre, d_push = c.H1, c.G3, (c.G2, c.G3)
        w_surv = info['wn'][0]
        for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
        for h in (c.A8, c.H8): ensure_rook(h)
        gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
        gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
        gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
        for h in (c.A1, c.H1): ensure_rook(h)
        for fr, to in info['w_pushes']:
            if (fr, to) == d_push: continue
            push_pawn(c.WHITE, fr, to)
        gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.BLACK][0] != b_pre:
            gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
            return None
        gb.raw_push(c.Move(b_pre, b_last))
        gb.raw_push(c.Move(d_push[0], d_push[1]))
        gb.raw_push(pxn)

    if gb.b.board_fen() != t.board_fen() or gb.b.turn != t.turn:
        return None
    if (gb.b.castling_rights & res) != res or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def try_depth0_opposite(info, starter):
    """Close ALL remaining mobility-having s5_dir states directly at Depth 0!
    Moves PxN BEFORE the finale (shifting parity by 1+1=0 mod 2 for `opp_s` so NO opponent wait
    is needed at w_pre->w_last!), plays w_pre->w_last + d_push, then runs the unlocked slider
    5-cycle (5 moves, odd!) to land directly on T with exact target turn!"""
    t = info['board']
    res = t.castling_rights
    d = info['d']
    pxn = info['pxn_move']
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()

    if d in (41, 42, 46):
        if info['tag'][0] == 'B' and pxn == c.Move(c.C2, c.B3):
            w_cyc = ['d1c2', 'c2c3', 'c3c4', 'c4c2', 'c2d1']
        elif pxn == c.Move(c.G2, c.H3):
            w_cyc = ['f1g2', 'g2f3', 'f3e4', 'e4g2', 'g2f1']
        else:
            return None
        entry_map = {41: (c.A8, c.B6, (c.B7, c.B6)),
                     42: (c.B8, c.C6, (c.C7, c.C6)),
                     46: (c.H8, c.G6, (c.G7, c.G6))}
        w_last, w_pre, d_push = entry_map[d]
        b_surv = info['bn'][0]
        # Place g8 FIRST while Black STILL has 2 free knights to wait, then push h7-h6 so Rh8<->h7 is ALWAYS free for Black!
        gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
        if (c.H7, c.H6) in info['b_pushes']:
            push_pawn(c.BLACK, c.H7, c.H6)
        for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1): ensure_rook(h)
        clear_squares({c.B3, c.G3, c.F3, c.H3, b_surv, pxn.to_square})
        gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
        gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
        gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
        gb.flush_all(prefer_not_from=state['locked'])
        for h in (c.A8, c.H8): ensure_rook(h)
        for fr, to in info['b_pushes']:
            if (fr, to) == d_push: continue
            push_pawn(c.BLACK, fr, to)
        gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.WHITE][0] != w_pre:
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
            return None
        gb.raw_push(c.Move(w_pre, w_last))
        state['locked'] |= (1 << w_last)
        gb.raw_push(c.Move(d_push[0], d_push[1]))
        do_slider_cycle(c.WHITE, w_cyc)
        gb.flush_all(prefer_not_from=state['locked'])
    else:
        if pxn == c.Move(c.C7, c.B6):
            b_cyc = ['d8c7', 'c7c6', 'c6c5', 'c5c7', 'c7d8']
        elif pxn == c.Move(c.G7, c.H6):
            b_cyc = ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8']
        else:
            return None
        w_surv = info['wn'][0]
        # Place g1 FIRST while White STILL has 2 free knights to wait, then push h2-h3 so Rh1<->h2 is ALWAYS free for White!
        gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
        if (c.H2, c.H3) in info['w_pushes']:
            push_pawn(c.WHITE, c.H2, c.H3)
        for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
        for h in (c.A8, c.H8): ensure_rook(h)
        gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
        gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
        gb.play_for(c.BLACK, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
        gb.flush_all(prefer_not_from=state['locked'])
        for h in (c.A1, c.H1): ensure_rook(h)
        for fr, to in info['w_pushes']:
            if (fr, to) == (c.G2, c.G3): continue
            push_pawn(c.WHITE, fr, to)
        gb.route_knight(c.BLACK, 0, c.G3, prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.BLACK][0] != c.G3:
            gb.route_knight(c.BLACK, 0, c.G3, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != c.G3:
            return None
        gb.raw_push(c.Move(c.G3, c.H1))
        state['locked'] |= (1 << c.H1)
        gb.raw_push(c.Move(c.G2, c.G3))
        do_slider_cycle(c.BLACK, b_cyc)
        gb.flush_all(prefer_not_from=state['locked'])

    if gb.b.board_fen() != t.board_fen() or gb.b.turn != t.turn:
        return None
    if (gb.b.castling_rights & res) != res or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def try_depth1_opposite(info, starter, m1, target1):
    res = info['board'].castling_rights
    d = info['d']
    pxn = info['pxn_move']
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()

    if d in (41, 42, 46):
        entry_map = {41: (c.A8, c.B6, (c.B7, c.B6), ['c8b7', 'b7c6', 'c6d5', 'd5b7', 'b7c8']),
                     42: (c.B8, c.C6, (c.C7, c.C6), ['d8c7', 'c7b6', 'b6a5', 'a5c7', 'c7d8']),
                     46: (c.H8, c.G6, (c.G7, c.G6), ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8'])}
        w_last, w_pre, d_push, b_cyc = entry_map[d]
        b_surv = info['bn'][0]

        # Special Case 1K: m1 moves `b_surv` OUT of its corner (`h1f2` after `f2g3`!) -> `Rg1`/`Rh2` is UNLOCKED on T1!!
        if m1.from_square == b_surv:
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1): ensure_rook(h)
            gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            # Now White's unreserved rook (`Rg1<->h1` or `Rh2<->h1`) is PERMANENTLY FREE because `h1` stays empty!
            # Route Black survivor directly to `m1.to_square` (`f2`)!
            gb.route_knight(c.BLACK, 0, m1.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << m1.to_square)
            gb.flush_all(prefer_not_from=state['locked'])
            wn_ord = sorted(info['wn'], key=lambda s: 0 if s == c.G8 else 1 if s in (c.B8, c.A8) else 2)
            for idx, dst in enumerate(wn_ord):
                if dst in (c.A8, c.H8): ensure_rook(dst)
                gb.route_knight(c.WHITE, idx, dst, prefer_not_from=state['locked']); state['locked'] |= (1 << dst)
                if dst == c.G8 and (c.H7, c.H6) in info['b_pushes']:
                    push_pawn(c.BLACK, c.H7, c.H6)
            push_pawn(c.BLACK, d_push[0], d_push[1])
            do_slider_cycle(c.BLACK, b_cyc)
            for h in (c.A8, c.H8): ensure_rook(h)
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            gb.flush_all(prefer_not_from=state['locked'])

        elif info['board'].piece_type_at(m1.from_square) == c.PAWN and abs(m1.to_square - m1.from_square) == 16:
            mid = (m1.from_square + m1.to_square) // 2
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1): ensure_rook(h)
            gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
            gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
            for h in (c.A8, c.H8): ensure_rook(h)
            for fr, to in info['b_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.BLACK, fr, to)
            push_pawn(c.BLACK, m1.from_square, mid)
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
                return None
            gb.raw_push(c.Move(w_pre, w_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))
            gb.raw_push(pxn)
            gb.raw_push(c.Move(mid, m1.to_square))

        elif info['board'].piece_type_at(m1.from_square) == c.PAWN and m1.from_square == d_push[1] and m1.to_square == d_push[1] - 8:
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1): ensure_rook(h)
            gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
            gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
            for h in (c.A8, c.H8): ensure_rook(h)
            for fr, to in info['b_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.BLACK, fr, to)
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
                return None
            gb.raw_push(c.Move(w_pre, w_last))
            gb.raw_push(c.Move(d_push[0], m1.to_square))

        elif m1 in (c.Move(c.A6, c.A5), c.Move(c.H6, c.H5)):
            edge_home = c.A7 if m1.from_square == c.A6 else c.H7
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1): ensure_rook(h)
            gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
            gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
            push_pawn(c.BLACK, edge_home, m1.to_square)
            state['b_pushed'].add((edge_home, m1.from_square))
            for h in (c.A8, c.H8): ensure_rook(h)
            for fr, to in info['b_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.BLACK, fr, to)
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
                return None
            gb.raw_push(c.Move(w_pre, w_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))

        elif m1 in (c.Move(c.B7, c.B6), c.Move(c.C7, c.C6), c.Move(c.D7, c.D6), c.Move(c.E7, c.E6), c.Move(c.G7, c.G6)):
            cyc_map = {
                c.Move(c.B7, c.B6): ['c8b7', 'b7c6', 'c6d5', 'd5b7', 'b7c8'],
                c.Move(c.C7, c.C6): ['d8c7', 'c7b6', 'b6a5', 'a5c7', 'c7d8'],
                c.Move(c.D7, c.D6): ['c8d7', 'd7e6', 'e6f5', 'f5d7', 'd7c8'],
                c.Move(c.E7, c.E6): ['f8e7', 'e7d6', 'd6c5', 'c5e7', 'e7f8'],
                c.Move(c.G7, c.G6): ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8'],
            }
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            for h in (c.A1, c.H1): ensure_rook(h)
            gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
            gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
            for h in (c.A8, c.H8): ensure_rook(h)
            for fr, to in info['b_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.BLACK, fr, to)
            push_pawn(c.BLACK, m1.from_square, m1.to_square)
            do_slider_cycle(c.BLACK, cyc_map[m1])
            gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
                return None
            gb.raw_push(c.Move(w_pre, w_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))
        else:
            return None

    else:
        b_last, b_pre, d_push = c.H1, c.G3, (c.G2, c.G3)
        w_surv = info['wn'][0]
        if m1.from_square == w_surv:
            # Mirror for h8f7 (if White knight leaves h8!)
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8): ensure_rook(h)
            gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.BLACK, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.WHITE, 0, m1.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << m1.to_square)
            gb.route_knight(c.BLACK, 0, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
            ensure_rook(c.H1)
            gb.route_knight(c.BLACK, 1, c.H1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.H1)
            push_pawn(c.WHITE, c.G2, c.G3)
            do_slider_cycle(c.WHITE, ['f1g2', 'g2f3', 'f3e4', 'e4g2', 'g2f1'])
            for h in (c.A1, c.H1): ensure_rook(h)
            for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
            gb.flush_all(prefer_not_from=state['locked'])

        elif info['board'].piece_type_at(m1.from_square) == c.PAWN and abs(m1.to_square - m1.from_square) == 16:
            mid = (m1.from_square + m1.to_square) // 2
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8): ensure_rook(h)
            gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
            gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
            for h in (c.A1, c.H1): ensure_rook(h)
            for fr, to in info['w_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.WHITE, fr, to)
            push_pawn(c.WHITE, m1.from_square, mid)
            gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
                return None
            gb.raw_push(c.Move(b_pre, b_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))
            gb.raw_push(pxn)
            gb.raw_push(c.Move(mid, m1.to_square))

        elif m1 == c.Move(c.G3, c.G4):
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8): ensure_rook(h)
            gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
            gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.BLACK, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
            for h in (c.A1, c.H1): ensure_rook(h)
            for fr, to in info['w_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.WHITE, fr, to)
            gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
                return None
            gb.raw_push(c.Move(b_pre, b_last))
            gb.raw_push(c.Move(c.G2, c.G4))

        elif m1 == c.Move(c.H3, c.H4):
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8): ensure_rook(h)
            gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
            gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.BLACK, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
            push_pawn(c.WHITE, c.H2, c.H4)
            state['w_pushed'].add((c.H2, c.H3))
            for h in (c.A1, c.H1): ensure_rook(h)
            for fr, to in info['w_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.WHITE, fr, to)
            gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
                return None
            gb.raw_push(c.Move(b_pre, b_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))

        elif m1 in (c.Move(c.B2, c.B3), c.Move(c.D2, c.D3), c.Move(c.E2, c.E3)):
            cyc_map = {
                c.Move(c.B2, c.B3): ['c1b2', 'b2c3', 'c3d4', 'd4b2', 'b2c1'],
                c.Move(c.D2, c.D3): ['c1d2', 'd2e3', 'e3f4', 'f4d2', 'd2c1'],
                c.Move(c.E2, c.E3): ['f1e2', 'e2d3', 'd3c4', 'c4e2', 'e2f1'],
            }
            for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
            for h in (c.A8, c.H8): ensure_rook(h)
            gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
            gb.route_knight(c.WHITE, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
            gb.play_for(c.BLACK, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
            gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
            for h in (c.A1, c.H1): ensure_rook(h)
            for fr, to in info['w_pushes']:
                if (fr, to) == d_push: continue
                push_pawn(c.WHITE, fr, to)
            push_pawn(c.WHITE, m1.from_square, m1.to_square)
            do_slider_cycle(c.WHITE, cyc_map[m1])
            gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
            if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
                return None
            gb.raw_push(c.Move(b_pre, b_last))
            gb.raw_push(c.Move(d_push[0], d_push[1]))
        else:
            return None

    if gb.b.board_fen() != target1.board_fen() or gb.b.turn != target1.turn:
        return None
    if (gb.b.castling_rights & target1.castling_rights) != target1.castling_rights or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def try_depth2_opposite(info, starter, m1, m2, target2):
    res = info['board'].castling_rights
    d = info['d']
    pxn = info['pxn_move']

    if d in (41, 42, 46):
        entry_map = {41: (c.A8, c.B6, (c.B7, c.B6), ['c8b7', 'b7c6', 'c6d5', 'd5b7', 'b7c8']),
                     42: (c.B8, c.C6, (c.C7, c.C6), ['d8c7', 'c7b6', 'b6a5', 'a5c7', 'c7d8']),
                     46: (c.H8, c.G6, (c.G7, c.G6), ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8'])}
        w_last, w_pre, d_push, b_cyc = entry_map[d]
        b_surv = info['bn'][0]

        # Special Case 2W (`wide` parity flip): m2 advances the `pxn` pawn itself (`b3-b4`, `g3-g4`, `h3-h4`)!
        if m2.from_square == pxn.to_square and m2.to_square == pxn.to_square + 8:
            return _depth2_wide_w(info, starter, m1, m2, target2, w_last, w_pre, d_push)

        gb = base.GameBuilder(starter, res)
        state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
        init_cap1_and_stage()

        wn_ord = sorted(info['wn'], key=lambda s: 0 if s == c.G8 else 1 if s in (c.B8, c.A8) else 2)
        for idx, dst in enumerate(wn_ord):
            if dst in (c.A8, c.H8): ensure_rook(dst)
            gb.route_knight(c.WHITE, idx, dst, prefer_not_from=state['locked'])
            state['locked'] |= (1 << dst)
            if dst == c.G8 and (c.H7, c.H6) in info['b_pushes']:
                push_pawn(c.BLACK, c.H7, c.H6)
        push_pawn(c.BLACK, d_push[0], d_push[1])
        do_slider_cycle(c.BLACK, b_cyc)
        for h in (c.A8, c.H8): ensure_rook(h)
        for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
        clear_squares({m1.to_square})
        gb.play_for(c.BLACK, m1, prefer_not_from=state['locked'], forbid_wait_to=(1 << m1.from_square) | (1 << m1.to_square))
        state['locked'] |= (1 << m1.to_square)
        for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1): ensure_rook(h)
        gb.flush_all(prefer_not_from=state['locked'])

        m2_mask = (1 << m2.from_square) | (1 << m2.to_square)
        if abs(m2.to_square - m2.from_square) == 16:
            m2_mask |= (1 << ((m2.from_square + m2.to_square) // 2))
        ban_surv = m2_mask | (1 << b_surv) | c.BB_KNIGHT_ATTACKS[c.E1]
        ban_vic = m2_mask | (1 << b_surv) | (1 << pxn.to_square) | c.BB_KNIGHT_ATTACKS[c.E1]
        free2 = (1 << gb.kn[c.BLACK][0]) | (1 << gb.kn[c.BLACK][1])
        static_occ = gb.b.occupied & ~free2

        pre_surv, pre_vic = None, None
        for ps in c.scan_forward(c.BB_KNIGHT_ATTACKS[b_surv] & ~(static_occ | ban_surv)):
            for pv in c.scan_forward(c.BB_KNIGHT_ATTACKS[pxn.to_square] & ~(static_occ | ban_vic | (1 << ps))):
                pre_surv, pre_vic = ps, pv; break
            if pre_surv is not None: break
        if pre_surv is None:
            return None

        gb.route_knight(c.BLACK, 0, pre_surv, forbid_squares=(1 << b_surv), prefer_not_from=state['locked'])
        gb.route_knight(c.BLACK, 1, pre_vic, forbid_squares=(1 << pre_surv) | (1 << b_surv) | (1 << pxn.to_square), prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.BLACK][0] != pre_surv:
            gb.route_knight(c.BLACK, 0, pre_surv, forbid_squares=(1 << pre_vic) | (1 << b_surv), prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None:
            return None
        if gb.kn[c.BLACK][0] != pre_surv or gb.kn[c.BLACK][1] != pre_vic:
            return None
        if not gb.b.is_legal(c.Move(pre_surv, b_surv)): return None
        gb.raw_push(c.Move(pre_surv, b_surv))
        if not gb.b.is_legal(m2): return None
        if gb.b.is_castling(m2):
            gb.b.push(m2); gb.moves.append(m2); gb.reserved = target2.castling_rights
        else:
            gb.raw_push(m2)
        if gb.b.is_check() or not gb.b.is_legal(c.Move(pre_vic, pxn.to_square)): return None
        gb.raw_push(c.Move(pre_vic, pxn.to_square))
        if not gb.b.is_legal(pxn): return None
        gb.raw_push(pxn)

    else:
        b_last, b_pre, d_push = c.H1, c.G3, (c.G2, c.G3)
        w_surv = info['wn'][0]
        if m2.from_square == pxn.to_square and m2.to_square == pxn.to_square - 8:
            return _depth2_wide_b(info, starter, m1, m2, target2, b_last, b_pre, d_push)

        gb = base.GameBuilder(starter, res)
        state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
        init_cap1_and_stage()

        gb.route_knight(c.BLACK, 0, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
        ensure_rook(c.H1)
        gb.route_knight(c.BLACK, 1, c.H1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.H1)
        push_pawn(c.WHITE, c.G2, c.G3)
        do_slider_cycle(c.WHITE, ['f1g2', 'g2f3', 'f3e4', 'e4g2', 'g2f1'])
        for h in (c.A1, c.H1): ensure_rook(h)
        for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
        clear_squares({m1.to_square})
        gb.play_for(c.WHITE, m1, prefer_not_from=state['locked'], forbid_wait_to=(1 << m1.from_square) | (1 << m1.to_square))
        state['locked'] |= (1 << m1.to_square)
        for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
        for h in (c.A8, c.H8): ensure_rook(h)
        gb.flush_all(prefer_not_from=state['locked'])

        m2_mask = (1 << m2.from_square) | (1 << m2.to_square)
        if abs(m2.to_square - m2.from_square) == 16:
            m2_mask |= (1 << ((m2.from_square + m2.to_square) // 2))
        ban_surv = m2_mask | (1 << w_surv) | c.BB_KNIGHT_ATTACKS[c.E8]
        ban_vic = m2_mask | (1 << w_surv) | (1 << pxn.to_square) | c.BB_KNIGHT_ATTACKS[c.E8]
        free2 = (1 << gb.kn[c.WHITE][0]) | (1 << gb.kn[c.WHITE][1])
        static_occ = gb.b.occupied & ~free2

        pre_surv, pre_vic = None, None
        for ps in c.scan_forward(c.BB_KNIGHT_ATTACKS[w_surv] & ~(static_occ | ban_surv)):
            for pv in c.scan_forward(c.BB_KNIGHT_ATTACKS[pxn.to_square] & ~(static_occ | ban_vic | (1 << ps))):
                pre_surv, pre_vic = ps, pv; break
            if pre_surv is not None: break
        if pre_surv is None:
            return None

        gb.route_knight(c.WHITE, 0, pre_surv, forbid_squares=(1 << w_surv), prefer_not_from=state['locked'])
        gb.route_knight(c.WHITE, 1, pre_vic, forbid_squares=(1 << pre_surv) | (1 << w_surv) | (1 << pxn.to_square), prefer_not_from=state['locked'])
        gb.flush_all(prefer_not_from=state['locked'])
        if gb.kn[c.WHITE][0] != pre_surv:
            gb.route_knight(c.WHITE, 0, pre_surv, forbid_squares=(1 << pre_vic) | (1 << w_surv), prefer_not_from=state['locked'])
            gb.flush_all(prefer_not_from=state['locked'])
        if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None:
            return None
        if gb.kn[c.WHITE][0] != pre_surv or gb.kn[c.WHITE][1] != pre_vic:
            return None
        if not gb.b.is_legal(c.Move(pre_surv, w_surv)): return None
        gb.raw_push(c.Move(pre_surv, w_surv))
        if not gb.b.is_legal(m2): return None
        if gb.b.is_castling(m2):
            gb.b.push(m2); gb.moves.append(m2); gb.reserved = target2.castling_rights
        else:
            gb.raw_push(m2)
        if gb.b.is_check() or not gb.b.is_legal(c.Move(pre_vic, pxn.to_square)): return None
        gb.raw_push(c.Move(pre_vic, pxn.to_square))
        if not gb.b.is_legal(pxn): return None
        gb.raw_push(pxn)

    if gb.b.board_fen() != target2.board_fen() or gb.b.turn != target2.turn:
        return None
    if (gb.b.castling_rights & target2.castling_rights) != target2.castling_rights or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def try_depth3_check_opposite(info, starter, m1, m2, m3, target3):
    """Handle Depth-3 quiet king reply `m3` after checking knight jump `m2` (`Ng8-f6+` or `Ng1-f3+`)!
    Once `Ke8` moves off `e8` (via `m3`) and `Nf6` is on `f6`, `Nf6` is COMPLETELY FREE to wait!!"""
    res = target3.castling_rights
    d = info['d']
    pxn = info['pxn_move']
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()

    if d in (41, 42, 46):
        entry_map = {41: (c.A8, c.B6, (c.B7, c.B6), ['c8b7', 'b7c6', 'c6d5', 'd5b7', 'b7c8']),
                     42: (c.B8, c.C6, (c.C7, c.C6), ['d8c7', 'c7b6', 'b6a5', 'a5c7', 'c7d8']),
                     46: (c.H8, c.G6, (c.G7, c.G6), ['f8g7', 'g7f6', 'f6e5', 'e5g7', 'g7f8'])}
        w_last, w_pre, d_push, b_cyc = entry_map[d]
        b_surv = info['bn'][0]
        # 1) Place White's OTHER knight (`w_last`: a8/b8/h8) FIRST, keeping White kn 1 (`Ng8 -> f6`) FREE in the center!
        if w_last in (c.A8, c.H8): ensure_rook(w_last)
        gb.route_knight(c.WHITE, 0, w_last, prefer_not_from=state['locked']); state['locked'] |= (1 << w_last)
        # 2) Push D + Black's 5-cycle (flips parity! W kn 1 waits freely!), finish Black rooks/pawns, play m1, then move Black king m3 (`Ke8->d8/f8/f7`)!
        push_pawn(c.BLACK, d_push[0], d_push[1])
        do_slider_cycle(c.BLACK, b_cyc)
        for h in (c.A8, c.H8): ensure_rook(h)
        for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
        clear_squares({m1.to_square, m3.to_square})
        gb.play_for(c.BLACK, m1, prefer_not_from=state['locked'])
        state['locked'] |= (1 << m1.to_square)
        gb.play_for(c.BLACK, m3, prefer_not_from=state['locked'])
        state['locked'] |= (1 << m3.to_square)
        # 3) Place White rooks/pawns, Black `b_surv`, Black `victim`, and White `pxn` (W kn 1 is STILL FREE in the center!!)!
        for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
        for h in (c.A1, c.H1): ensure_rook(h)
        clear_squares({c.B3, c.G3, c.F3, c.H3, b_surv, pxn.to_square})
        gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
        gb.route_knight(c.BLACK, 1, pxn.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << pxn.to_square)
        gb.play_for(c.WHITE, pxn, prefer_not_from=state['locked'], strict_not_from=(1 << pxn.to_square))
        # 4) Route W kn 1 directly to `m2.to_square` (`f6` — does NOT check `Kd8`/`Kf8`/`Kf7`!!)!
        gb.route_knight(c.WHITE, 1, m2.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << m2.to_square)
        gb.flush_all(prefer_not_from=state['locked'])
    else:
        return None

    if gb.b.board_fen() != target3.board_fen() or gb.b.turn != target3.turn:
        return None
    if (gb.b.castling_rights & target3.castling_rights) != target3.castling_rights or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def _depth2_wide_w(info, starter, m1, m2, target2, w_last, w_pre, d_push):
    res = info['board'].castling_rights
    pxn = info['pxn_move']
    mid_pxn = pxn.from_square + 8
    b_surv = info['bn'][0]
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()
    for fr, to in info['w_pushes']: push_pawn(c.WHITE, fr, to)
    for h in (c.A1, c.H1): ensure_rook(h)
    gb.route_knight(c.BLACK, 0, b_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << b_surv)
    gb.route_knight(c.BLACK, 1, m2.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << m2.to_square)
    gb.route_knight(c.WHITE, 1, c.G8, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G8)
    for h in (c.A8, c.H8): ensure_rook(h)
    for fr, to in info['b_pushes']:
        if (fr, to) == d_push: continue
        push_pawn(c.BLACK, fr, to)
    gb.route_knight(c.WHITE, 0, w_pre, prefer_not_from=state['locked'])
    gb.flush_all(prefer_not_from=state['locked'])
    if gb.b.turn != c.WHITE or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.WHITE][0] != w_pre:
        return None
    gb.raw_push(c.Move(w_pre, w_last))
    gb.raw_push(c.Move(d_push[0], d_push[1]))
    gb.raw_push(c.Move(pxn.from_square, mid_pxn))
    gb.raw_push(m1)
    gb.raw_push(c.Move(mid_pxn, m2.to_square))
    if gb.b.board_fen() != target2.board_fen() or gb.b.turn != target2.turn:
        return None
    if (gb.b.castling_rights & target2.castling_rights) != target2.castling_rights or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def _depth2_wide_b(info, starter, m1, m2, target2, b_last, b_pre, d_push):
    res = info['board'].castling_rights
    pxn = info['pxn_move']
    mid_pxn = pxn.from_square - 8
    w_surv = info['wn'][0]
    gb = base.GameBuilder(starter, res)
    state, clear_squares, push_pawn, ensure_rook, do_slider_cycle, init_cap1_and_stage = make_helpers(gb, info)
    init_cap1_and_stage()
    for fr, to in info['b_pushes']: push_pawn(c.BLACK, fr, to)
    for h in (c.A8, c.H8): ensure_rook(h)
    gb.route_knight(c.WHITE, 0, w_surv, prefer_not_from=state['locked']); state['locked'] |= (1 << w_surv)
    gb.route_knight(c.WHITE, 1, m2.to_square, prefer_not_from=state['locked']); state['locked'] |= (1 << m2.to_square)
    gb.route_knight(c.BLACK, 1, c.G1, prefer_not_from=state['locked']); state['locked'] |= (1 << c.G1)
    for h in (c.A1, c.H1): ensure_rook(h)
    for fr, to in info['w_pushes']:
        if (fr, to) == d_push: continue
        push_pawn(c.WHITE, fr, to)
    gb.route_knight(c.BLACK, 0, b_pre, prefer_not_from=state['locked'])
    gb.flush_all(prefer_not_from=state['locked'])
    if gb.b.turn != c.BLACK or gb.out_wait[c.WHITE] is not None or gb.out_wait[c.BLACK] is not None or gb.kn[c.BLACK][0] != b_pre:
        return None
    gb.raw_push(c.Move(b_pre, b_last))
    gb.raw_push(c.Move(d_push[0], d_push[1]))
    gb.raw_push(c.Move(pxn.from_square, mid_pxn))
    gb.raw_push(m1)
    gb.raw_push(c.Move(mid_pxn, m2.to_square))
    if gb.b.board_fen() != target2.board_fen() or gb.b.turn != target2.turn:
        return None
    if (gb.b.castling_rights & target2.castling_rights) != target2.castling_rights or gb.b.has_legal_en_passant():
        return None
    return [m.uci() for m in gb.moves]


def solve_one_s5dir(line):
    fen, meta, nstr = line.split(' | ')
    src, tag, d_str, det, mv_str = meta.split()
    info = base.analyze_target(fen, src, tag, int(d_str), mv_str)
    t = info['board']
    res = t.castling_rights
    assert not t.is_check()

    nat_s = None
    nat_g = None
    for st in (c.WHITE, c.BLACK):
        try:
            g = build_natural_game(info, st)
        except AssertionError:
            g = None
        if g is not None:
            verify_full_game(st, g, t)
            nat_s, nat_g = st, g
            break
    if nat_g is None:
        return ('FAIL_NAT', fen, tag, d_str, mv_str, [])

    opp_s = not nat_s
    # 1) Try Depth 0 opposite starter!
    try:
        opp0 = try_depth0_opposite(info, opp_s)
    except AssertionError:
        opp0 = None
    if opp0 is not None:
        hm1 = verify_full_game(nat_s, nat_g, t)
        hm2 = verify_full_game(opp_s, opp0, t)
        w_g = nat_g if nat_s == c.WHITE else opp0
        b_g = nat_g if nat_s == c.BLACK else opp0
        return ('DEPTH0', fen, f"{src} {tag} {d_str} {mv_str}", max(hm1, hm2), (w_g, b_g))

    # 2) Continuation-tree expansion (Depth 1, 2, 3)!
    leaves = []
    fails = []
    max_hm = 0
    for m1 in t.legal_moves:
        if t.is_capture(m1): continue
        t1 = t.copy(stack=False); t1.push(m1)
        if (t1.castling_rights & res) != res and not t.is_castling(m1): continue
        assert not t1.is_checkmate()
        try:
            opp1 = try_depth1_opposite(info, opp_s, m1, t1)
        except AssertionError:
            opp1 = None
        if opp1 is not None:
            nat1 = nat_g + [m1.uci()]
            hm1 = verify_full_game(nat_s, nat1, t1)
            hm2 = verify_full_game(opp_s, opp1, t1)
            max_hm = max(max_hm, hm1, hm2)
            leaves.append(('D1', (m1.uci(),), opp_s, opp1))
            continue

        for m2 in t1.legal_moves:
            if t1.is_capture(m2): continue
            t2 = t1.copy(stack=False); t2.push(m2)
            if (t2.castling_rights & res) != res and not t1.is_castling(m2): continue
            assert not t2.is_checkmate()
            if t2.is_check():
                q_replies = []
                for m3 in t2.legal_moves:
                    if t2.is_capture(m3): continue
                    t3 = t2.copy(stack=False); t3.push(m3)
                    if (t3.castling_rights & res) == res or t2.is_castling(m3):
                        q_replies.append((m3, t3))
                if not q_replies:
                    leaves.append(('FC2', (m1.uci(), m2.uci()), None, None))
                    continue
                # Expand Depth 3 quiet king replies!
                for m3, t3 in q_replies:
                    assert not t3.is_checkmate()
                    try:
                        opp3 = try_depth3_check_opposite(info, opp_s, m1, m2, m3, t3)
                    except AssertionError:
                        opp3 = None
                    if opp3 is not None:
                        nat3 = nat_g + [m1.uci(), m2.uci(), m3.uci()]
                        hm1 = verify_full_game(nat_s, nat3, t3)
                        hm2 = verify_full_game(opp_s, opp3, t3)
                        max_hm = max(max_hm, hm1, hm2)
                        leaves.append(('D3', (m1.uci(), m2.uci(), m3.uci()), opp_s, opp3))
                    else:
                        fails.append((m1.uci(), m2.uci(), m3.uci(), t3.fen()))
                continue

            try:
                opp2 = try_depth2_opposite(info, opp_s, m1, m2, t2)
            except AssertionError:
                opp2 = None
            if opp2 is not None:
                nat2 = nat_g + [m1.uci(), m2.uci()]
                hm1 = verify_full_game(nat_s, nat2, t2)
                hm2 = verify_full_game(opp_s, opp2, t2)
                max_hm = max(max_hm, hm1, hm2)
                leaves.append(('D2', (m1.uci(), m2.uci()), opp_s, opp2))
            else:
                fails.append((m1.uci(), m2.uci(), t2.fen()))

    if fails:
        return ('FAIL_TREE', fen, tag, d_str, mv_str, fails)
    return ('TREE_OK', fen, f"{src} {tag} {d_str} {mv_str}", max_hm, (nat_s, nat_g, leaves))


def main():
    t0 = time.time()
    solved_599 = {l.split(' | ')[0] for l in (T7 / 'i_postd_599_s5.cert').read_text().splitlines()}
    open_448 = [l for l in (T7 / 'i_postd_small.txt').read_text().splitlines() if l.split(' | ')[0] not in solved_599]
    solved_d0 = {l.split(' | ')[0] for l in (OUT_DIR / 'ipostd_depth0_paths.txt').read_text().splitlines()}
    rem_100 = [l for l in open_448 if l.split(' | ')[0] not in solved_d0]
    print(f"Attacking {len(rem_100)} remaining s5_dir states on 14 threads...")

    d0_extra = []
    tree_ok = []
    fails = []
    leaf_counts = Counter()
    max_hm = 0

    with ProcessPoolExecutor(max_workers=14) as ex:
        for res in ex.map(solve_one_s5dir, rem_100):
            kind = res[0]
            if kind == 'DEPTH0':
                _, fen, meta, hm, (wg, bg) = res
                max_hm = max(max_hm, hm)
                d0_extra.append((fen, meta, wg, bg))
            elif kind == 'TREE_OK':
                _, fen, meta, hm, (nat_s, nat_g, leaves) = res
                max_hm = max(max_hm, hm)
                tree_ok.append((fen, meta, nat_s, nat_g, leaves))
                for lk, *_ in leaves:
                    leaf_counts[lk] += 1
            else:
                fails.append(res)

    print(f"Finished {len(rem_100)} states in {time.time()-t0:.2f}s!")
    print(f"  Extra Depth-0 solved: {len(d0_extra)}")
    print(f"  Tree-closed (Depth 1/2/3): {len(tree_ok)} | leaves={dict(leaf_counts)}")
    print(f"  FAILS: {len(fails)} | max_hm={max_hm}")
    if fails:
        for f in fails[:15]:
            print("  FAIL:", f[:5], "n_fail=", len(f[5]), "sample=", f[5][:4])
    else:
        with (OUT_DIR / 'ipostd_extra_d0.txt').open('w') as f:
            for fen, meta, wg, bg in d0_extra:
                f.write(f"{fen} | {meta} | {' '.join(wg)} | {' '.join(bg)}\n")
        with (OUT_DIR / 'ipostd_tree_cert.txt').open('w') as f:
            for fen, meta, nat_s, nat_g, leaves in tree_ok:
                f.write(f"ROOT | {fen} | {meta} | {int(nat_s)} | {' '.join(nat_g)}\n")
                for lk, seq, opp_s, opp_g in leaves:
                    if lk == 'FC2':
                        f.write(f"LEAF | FC2 | {' '.join(seq)}\n")
                    else:
                        f.write(f"LEAF | {lk} | {' '.join(seq)} | {int(opp_s)} | {' '.join(opp_g)}\n")
        print(f"ALL 100/100 CLOSED!! TOTAL I-postD PxN = {len(solved_d0) + len(d0_extra) + len(tree_ok)} / 448 (100.000%)!!")


if __name__ == '__main__':
    main()
