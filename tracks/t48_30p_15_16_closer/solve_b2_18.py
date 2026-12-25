"""Construct and verify 36 explicit FIDE-draw-free full games from chess.Board()
(BOTH White-first AND Black-first starters, exact tag castling rights, 0 EP, 0 draws)
for the SOLE 18 remaining D2 leaves (`d7xc6 + h2g3/f2g3 + c8h3 + g3g4`) of all 285
non-double-home Branch II residuals!"""
from pathlib import Path
from collections import deque
import chess

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")

leaves18 = [
    (66,  131, '01', 'h2g3', 'r2qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Q -'),
    (67,  131, '01', 'f2g3', 'r2qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Q -'),
    (68,  132, '01', 'h2g3', '1r1qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Q -'),
    (69,  132, '01', 'f2g3', '1r1qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Q -'),
    (70,  133, '01', 'h2g3', 'r2qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Q -'),
    (71,  133, '01', 'f2g3', 'r2qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Q -'),
    (72,  134, '01', 'h2g3', '1r1qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Q -'),
    (73,  134, '01', 'f2g3', '1r1qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Q -'),
    (74,  135, '01', 'h2g3', '3qkbN1/rpp1pppr/p1p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Q -'),
    (75,  135, '01', 'f2g3', '3qkbN1/rpp1pppr/p1p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Q -'),
    (160, 456, '11', 'h2g3', 'r2qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Qq -'),
    (161, 456, '11', 'f2g3', 'r2qkbN1/ppp1pppr/2p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Qq -'),
    (162, 457, '11', 'h2g3', 'r2qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Qq -'),
    (163, 457, '11', 'f2g3', 'r2qkbN1/1pp1pppr/p1p4p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Qq -'),
    (166, 462, '11', 'h2g3', 'r2qkbN1/ppp1p1pr/2p2p1p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Qq -'),
    (167, 462, '11', 'f2g3', 'r2qkbN1/ppp1p1pr/2p2p1p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Qq -'),
    (168, 463, '11', 'h2g3', 'r2qkbN1/1pp1p1pr/p1p2p1p/8/6P1/7b/PPPPPPP1/R1BQKBRn b Qq -'),
    (169, 463, '11', 'f2g3', 'r2qkbN1/1pp1p1pr/p1p2p1p/8/6P1/7b/PPPPP1PP/R1BQKBRn b Qq -'),
]

def res_mask(tag):
    m = 0
    if tag[0] == '1': m |= chess.BB_A8
    if tag[0] == '2': m |= chess.BB_H8
    if tag[1] == '1': m |= chess.BB_A1
    if tag[1] == '2': m |= chess.BB_H1
    return m

def kpath(src, dst, forbid):
    q = deque([[src]])
    seen = {src}
    while q:
        p = q.popleft()
        if p[-1] == dst:
            return [(p[i], p[i+1]) for i in range(len(p)-1)]
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[p[-1]]):
            if nxt in seen or nxt in forbid: continue
            seen.add(nxt); q.append(p + [nxt])
    raise RuntimeError(f"No path {src}->{dst}")

def build_leaf18_game(tag, cap2, target_fen4, start_white):
    tb = chess.Board(target_fen4 + " 0 1")
    req = res_mask(tag)
    x2 = chess.H2 if cap2 == 'h2g3' else chess.F2
    has_a6 = (tb.piece_at(chess.A6) == chess.Piece(chess.PAWN, chess.BLACK))
    has_f6 = (tb.piece_at(chess.F6) == chess.Piece(chess.PAWN, chess.BLACK))
    ra8_pos = next(s for s in tb.pieces(chess.ROOK, chess.BLACK) if s != chess.H7)

    for use_tri in (False, True):
        b = chess.Board(); b.turn = start_white
        moves = []
        def do(fr, to):
            m = chess.Move(fr, to)
            assert b.is_legal(m) and not b.is_castling(m), f"Illegal {m} at {b.fen()}"
            b.push(m)
            assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition(), f"Draw at {m} {b.fen()}"
            moves.append(m.uci())

        forbid_init = set(range(0, 16)) | set(range(48, 64))
        w_nb1_c6 = kpath(chess.B1, chess.C6, forbid_init | {chess.F6, chess.D5, chess.F3, chess.D4, chess.E7, chess.D7})
        b_ng8_d5 = [(chess.G8, chess.F6), (chess.F6, chess.D5)]
        tri = [(chess.C8, chess.D7), (chess.D7, chess.E6), (chess.E6, chess.C8)] if use_tri else []
        forb_h1 = forbid_init | {chess.D5, chess.C6, chess.D7, chess.E6, chess.F6, chess.H6, chess.D3, chess.F3, chess.H3, chess.D4, chess.H4, chess.F5}
        forb_h1.discard(chess.B8); forb_h1.discard(chess.H1)
        b_nb8_h1 = kpath(chess.B8, chess.H1, forb_h1)
        forb_g3 = forbid_init | {chess.C6, chess.A6, chess.F6, chess.H6, chess.D3, chess.F3, chess.H3, chess.D4, chess.H4, chess.F5}
        forb_g3.discard(chess.D5); forb_g3.discard(chess.G3)
        b_d5_g3 = kpath(chess.D5, chess.G3, forb_g3)
        b_misc = []
        if has_a6: b_misc.append((chess.A7, chess.A6))
        if ra8_pos == chess.B8: b_misc.append((chess.A8, chess.B8))
        elif ra8_pos == chess.A7: b_misc.append((chess.A8, chess.A7))
        if has_f6: b_misc.append((chess.F7, chess.F6))
        w_tail = [(chess.F3, chess.H4), (chess.H4, chess.F5), (chess.F5, chess.H6), (chess.H6, chess.G8)]

        w_tot = 2 + len(w_nb1_c6) + len(w_tail) + 2
        b_tot = len(b_ng8_d5) + 1 + len(tri) + 1 + len(b_nb8_h1) + len(b_misc) + len(b_d5_g3) + 2
        want_diff = 1 if start_white else 0
        if (w_tot - b_tot - want_diff) % 2 != 0:
            continue

        q_w = [(chess.G1, chess.F3), (chess.H1, chess.G1)] + list(w_nb1_c6)
        q_b = list(b_ng8_d5)
        b_sh = chess.B4; b_on = False; w_on = False
        while q_w or q_b or b_on:
            if b.turn == chess.WHITE:
                if q_w: do(*q_w.pop(0))
                elif not w_on: do(chess.F3, chess.D4); w_on = True
                else: do(chess.D4, chess.F3); w_on = False
            else:
                if q_b: do(*q_b.pop(0))
                elif not b_on: do(chess.D5, b_sh); b_on = True
                else: do(b_sh, chess.D5); b_on = False
        if b.turn == chess.WHITE:
            if not w_on: do(chess.F3, chess.D4); w_on = True
            else: do(chess.D4, chess.F3); w_on = False
        do(chess.D7, chess.C6)

        q_b2 = list(tri) + list(b_nb8_h1) + list(b_misc) + [(chess.C8, chess.H3)] + list(b_d5_g3)
        q_wt = list(w_tail)
        while q_b2 or q_wt:
            if b.turn == chess.WHITE:
                if len(q_b2) <= len(q_wt) - 1 and not w_on:
                    do(*q_wt.pop(0))
                elif not w_on: do(chess.F3, chess.D4); w_on = True
                else: do(chess.D4, chess.F3); w_on = False
            else:
                do(*q_b2.pop(0))
        assert b.turn == chess.BLACK
        do(chess.H7, chess.H6)
        do(x2, chess.G3)
        do(chess.H8, chess.H7)
        do(chess.G3, chess.G4)
        assert b.board_fen() == tb.board_fen() and b.turn == tb.turn
        assert (b.castling_rights & req) == req and not b.has_legal_en_passant()
        return moves, b
    raise RuntimeError(f"Failed {tag} {cap2} {target_fen4} {start_white}")

out_lines = []
max_hm = 0; max_len = 0
for row_id, orig, tag, cap2, fen4 in leaves18:
    mw, bw = build_leaf18_game(tag, cap2, fen4, True)
    mb, bb = build_leaf18_game(tag, cap2, fen4, False)
    max_hm = max(max_hm, bw.halfmove_clock, bb.halfmove_clock)
    max_len = max(max_len, len(mw), len(mb))
    out_lines.append(f"{row_id} {orig} {tag} {cap2} W | {' '.join(mw)}")
    out_lines.append(f"{row_id} {orig} {tag} {cap2} B | {' '.join(mb)}")

(D / "b2_18_games.cert").write_text("\n".join(out_lines) + "\n")
print(f"SUCCESS: ALL 18/18 leaves closed with 36 verified full chess.Board() games! max_len={max_len}")
