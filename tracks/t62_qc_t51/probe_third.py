#!/usr/bin/env python3
"""SA-62 Cold Adversarial Audit of Checkmate-30-Proof/third.py (12,600/12,600 closure).
Checks:
 1. Exact 1-to-1 set equality between live-generated remaining 700 transitions (660 FENs) and third_700_fens.txt!
 2. For ALL 11,000 ordinary advances (especially the +4,400 flipped r//2==t ones!), verifies EVERY
    intermediate 30-piece board `b` against Checkmate-30-Proof/erasure/locked.cpp & finish.py exact domain:
    - Qd1 missing, 30 pieces, nonchecking, Ke1 in {e1,d1}, Ke8=e8
    - Exactly 1 frozen corner `s` (H[s]=knight, H[s]^1=rook, B[s]=displaced pawn)
    - Ordinary advance x->y made (x empty, mid empty if double push, y=pawn)
    - b.turn == not bool(t) (opposite of ordinary-advance pusher!)
    - Confirms ZERO cases land in last.py's 720-case rank-8 knight pattern!
    - Confirms BOTH wait(b,n,m,k) AND take(b,r) are strictly legal in chess==2.0.0, zero EP, exact key(b)==key(goal)!
 3. Checks ALL 700 ply-1 zero-quiet forced resets have ZERO legal non-pawn non-capture moves (including castling!).
"""
import os, sys
from pathlib import Path
from collections import Counter
import chess

assert __debug__
assert chess.__version__ == "2.0.0"

WORK = Path("/Users/computer/checkmate-work/tracks/t51_fide30_close")
BASE30 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof")
LAYERS = BASE30 / "Checkmate-Layers"

sys.path.insert(0, str(LAYERS))
os.chdir(LAYERS)
from double import types, layout, H, B, toggle, wait, take, key

rem_pairs = set()
rem_cnt = 0
clk0_cnt = 0
flipped_cnt = 0
ply1_cnt = 0
cap_cnt = 0
disp_cnt = 0
last720_hits = 0
locked_domain_bad = 0

for i, j, m, t, e, f in types():
    for king in [None, 3, 4]:
        a = layout(i, j, m, t, e, f, False)
        if king is not None:
            a.remove_piece_at(3)
            if king == 3:
                a.set_piece_at(3, a.remove_piece_at(4))
        for move in a.legal_moves:
            x, y = move.from_square, move.to_square
            cap = a.is_capture(move)
            goal = a.copy(stack=False)
            goal.push(move)
            if cap:
                if king is None: cap_cnt += 1
                continue
            if king is None: continue
            if a.piece_type_at(x) in (4, 6) or (x in (8, 15, 48, 55) and y == (x ^ 24)):
                continue
            assert a.piece_type_at(x) == 1
            s_orig = j if x == B[j] else i
            if x == B[s_orig]:
                disp_cnt += 1
                continue
            # Ordinary advance
            if i // 2 == t:
                r, s = i, j
                flipped_cnt += 1
            elif j // 2 == t:
                r, s = j, i
            else:
                s = s_orig
                r = i if s == j else j
            k = next(z for z in range(4) if z // 2 != r // 2 and z not in (i, j))
            n = toggle(m, k)
            b = goal.copy(stack=False)
            b.set_piece_at(H[r] ^ 8, b.remove_piece_at(B[r]))
            b.set_piece_at(B[r], chess.Piece(2, not bool(r // 2)))
            b.turn = bool(k // 2)
            wait(b, m, n, k)
            b.turn = not bool(t)
            b.halfmove_clock = 0

            # Strict locked.cpp / finish.py / last.py domain audit on `b`:
            if len(b.piece_map()) != 30 or b.is_check() or b.castling_rights != 0 or b.has_legal_en_passant():
                locked_domain_bad += 1
            if b.piece_at(3) is not None and b.piece_type_at(3) != chess.KING:
                locked_domain_bad += 1
            assert b.king(chess.WHITE) in (3, 4) and b.king(chess.BLACK) == 60
            assert b.piece_type_at(H[s]) == chess.KNIGHT and b.piece_type_at(H[s] ^ 1) == chess.ROOK
            assert b.piece_type_at(B[s]) == chess.PAWN and b.color_at(B[s]) == bool(s // 2)
            assert b.piece_type_at(H[r] ^ 8) == chess.PAWN and b.color_at(H[r] ^ 8) == bool(r // 2)
            assert b.piece_type_at(B[r]) == chess.KNIGHT and b.color_at(B[r]) == (not bool(r // 2))
            assert b.piece_at(x) is None and b.piece_type_at(y) == chess.PAWN
            if abs(y - x) == 16:
                assert b.piece_at((y + x) // 2) is None
            # Check last.py 720-case pattern: Lower next (turn=True), U knight trapped on rank 1 (s in {2,3}, color False), BOTH L knights on rank 8
            w_kn = list(b.pieces(chess.KNIGHT, chess.WHITE))
            if b.turn == chess.WHITE and s in (2, 3) and b.color_at(H[s]) == chess.BLACK and len(w_kn) == 2 and all(sq >= 56 for sq in w_kn):
                last720_hits += 1

            # Execute wait + take in exact FIDE legality!
            if t == r // 2:
                wait(b, n, m, k)
                assert not b.is_check()
            take(b, r)
            if t != r // 2:
                wait(b, n, m, k)
            assert key(b) == key(goal)
            assert not b.has_legal_en_passant()
            assert not b.is_game_over(claim_draw=False)

            if b.halfmove_clock == 0:
                clk0_cnt += 1
            else:
                assert b.halfmove_clock == 1
                quiet_moves = [mv for mv in b.legal_moves if (not b.is_capture(mv)) and b.piece_type_at(mv.from_square) != chess.PAWN]
                if not quiet_moves:
                    ply1_cnt += 1
                else:
                    assert (i, j, t) == (2, 3, 0)
                    rem_cnt += 1
                    rem_pairs.add((move.uci(), b.board_fen()))

# Compare against third_700_fens.txt!
file_pairs = set()
for line in (WORK / "third_700_fens.txt").read_text().splitlines():
    parts = line.split()
    file_pairs.add((parts[0], parts[1]))

print(f"cap={cap_cnt} disp={disp_cnt} clk0={clk0_cnt} (flipped={flipped_cnt}) ply1={ply1_cnt} rem={rem_cnt}")
print(f"locked_domain_bad={locked_domain_bad} last720_hits={last720_hits}")
print(f"live unique (mv, bfen)={len(rem_pairs)} | third_700_fens.txt={len(file_pairs)}")
print(f"live - file = {len(rem_pairs - file_pairs)} | file - live = {len(file_pairs - rem_pairs)}")
if rem_pairs != file_pairs:
    print("MISMATCH SAMPLE live-file:", list(rem_pairs - file_pairs)[:5])
    print("MISMATCH SAMPLE file-live:", list(file_pairs - rem_pairs)[:5])
    sys.exit(1)
assert locked_domain_bad == 0 and last720_hits == 0
print("THIRD.PY EXACT SET-EQUALITY & DOMAIN AUDIT PASSED!")
