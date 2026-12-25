#!/usr/bin/env python3
"""
SA-28 Reproducible Adversarial Verification Suite for Track 06 (t06_fide_lift).
Reproduces every counterexample and quantitative discrepancy cited in reports/t28_qc_t06.md.
Run with: /Users/computer/checkmate-work/.venv/bin/python verify_t28_findings.py (no -O!)
"""
import csv, pathlib, chess
from collections import Counter

assert __debug__
assert chess.__version__ == "2.0.0"

ROOT = pathlib.Path("/Users/computer/checkmate-work/extracted")
CSO = ROOT / "Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Starting-Order"
CC = ROOT / "Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Castling"
P30 = ROOT / "Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof"

def replay(turn_w: bool, moves: list[str]) -> chess.Board:
    b = chess.Board()
    b.turn = turn_w
    for u in moves:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
    return b

print("[1] Reproducing Theorem 2 Counterexamples (t06_fide_lift.md lines 59-65):")
# CE1: z=b6 + edge step a7-a6 -> EXACT SAME _transposition_key() (all 4 castling rights!) with clock_new == 0!
orig_b6 = replay(True, ["b1a3", "a7a6", "a3b1", "b7b6"])
opp_b6  = replay(False, ["b7b6", "b1a3", "c8b7", "a3b1", "b7a6", "b1a3", "a6c8", "a3b1", "a7a6"])
assert orig_b6._transposition_key() == opp_b6._transposition_key()
assert orig_b6.halfmove_clock == 0 and opp_b6.halfmove_clock == 0
print("  CE1 PASSED: z=b6 + a7a6 achieves clock_new=0 (identical _transposition_key, all 4 rights) — refutes Thm 2.1 & 2.2 (>=6).")

# CE2: z=f6 + edge step h7-h6 (tag 00) -> clock_new == 0!
orig_f6 = replay(True, ["b1a3", "h7h6", "a3b1", "f7f6"])
opp_f6  = replay(False, ["f7f6", "b1a3", "e8f7", "a3b1", "f7e6", "b1a3", "e6d6", "a3b1", "d6e5", "b1a3", "e5e6", "a3b1", "e6f7", "b1a3", "f7e8", "a3b1", "h7h6"])
assert orig_f6.board_fen() == opp_f6.board_fen() and orig_f6.turn == opp_f6.turn
assert not orig_f6.has_legal_en_passant() and not opp_f6.has_legal_en_passant()
assert orig_f6.halfmove_clock == 0 and opp_f6.halfmove_clock == 0
print("  CE2 PASSED: z=f6 + h7h6 achieves clock_new=0 (tag 00) — refutes Thm 2.1 & 2.2 (>=14).")

# CE3: z=f6 + White edge step a2-a3 ONLY (zero other Black pawns moved!) -> clock_new == 1 (<14)!
orig_f6_w = replay(True, ["a2a3", "f7f6"])
opp_f6_w  = replay(False, ["f7f6", "g1h3", "e8f7", "h3g1", "f7e6", "g1h3", "e6d6", "h3g1", "d6e5", "g1h3", "e5e6", "h3g1", "e6f7", "g1h3", "f7e8", "h3g1", "b8a6", "a2a3", "a6b8"])
assert orig_f6_w.board_fen() == opp_f6_w.board_fen() and orig_f6_w.turn == opp_f6_w.turn
assert opp_f6_w.halfmove_clock == 1
print("  CE3 PASSED: z=f6 + a2a3 (zero other Black pawns) achieves clock_new=1 (<14) — refutes Thm 2.2.")

# CE4: CSO certificates.csv z=a5 conf=59 (one of the 180 boards in Thm 2.3) -> clock_new == 1 (<8)!
orig_59 = replay(False, "g8f6 g1h3 h8g8 h3f4 b8c6 b1c3 c6e5 c3a4 e5g6 a1b1 g6h8 f4g6 f6d5 b1a1 d5b6 a1b1 a7a6 b1a1 a8a7 a2a3 b6a8 a4b6 a6a5".split())
opp_59  = replay(True,  "g1h3 g8f6 h3f4 h8g8 b1c3 b8c6 c3a4 c6e5 a1b1 e5g6 b1a1 g6h8 f4g6 f6d5 a1b1 d5b6 b1a1 a7a5 a1b1 a8a7 b1a1 b6a8 a4b6 a7a6 a2a3 a6a7".split())
assert opp_59._transposition_key() == orig_59._transposition_key()
assert orig_59.halfmove_clock == 0 and opp_59.halfmove_clock == 1
print("  CE4 PASSED: CSO a5 conf=59 achieves clock_new=1 (identical _transposition_key) — refutes Thm 2.3 (claimed forced = 8).")

# Census of the 180 a5/h5 rows
with open(CSO / "certificates.csv") as f:
    rows = list(csv.reader(f))[1:]
n180 = n_other_w = n_other_b = n_none = 0
for r in rows:
    z = int(r[0])
    if z not in (32, 39): continue
    b0 = replay(False, r[4].split()); b1 = replay(True, r[5].split())
    if max(b0.halfmove_clock, b1.halfmove_clock) != 8: continue
    n180 += 1
    conf = int(r[1]); d = [conf // (5**j) % 5 for j in range(4)]
    ob = (d[1] >= 2) if z == 32 else (d[0] >= 2)
    ow = (d[2] >= 2) or (d[3] >= 2)
    n_other_b += int(ob); n_other_w += int(ow); n_none += int(not ob and not ow)
assert (n180, n_other_b, n_other_w, n_none) == (180, 80, 164, 8)
print(f"  Census of 180 a5/h5 rows: 172/180 have another edge pawn (80 Black, 164 White), only 8/180 have none.")

print("\n[2] Reproducing expandf final0/1/2.log full-move vs half-move (ply) error:")
# B02 allowed=59
cols59 = [0]*12
for l in (P30 / "expandf/final0.log").read_text().splitlines():
    toks = l.split()
    if toks[0] == "total": continue
    if (int(toks[0]) & ~59) == 0:
        for i, v in enumerate(map(int, toks[1:])): cols59[i] += v
assert cols59[0] == 105539920 and cols59[3] == 100 and cols59[10] == 14875 and cols59[11] == 0
# B12 & B22 allowed=63
c1 = list(map(int, [l for l in (P30 / "expandf/final1.log").read_text().splitlines() if l.startswith("total")][0].split()[1:]))
c2 = list(map(int, [l for l in (P30 / "expandf/final2.log").read_text().splitlines() if l.startswith("total")][0].split()[1:]))
assert c1[0] == 87044680 and c1[11] == 60
assert c2[0] == 87044720 and c2[11] == 50
print(f"  expandf B02(59): 12-ply returns c4+c11={cols59[3]+cols59[10]} -> 12+1+12 = 25 (SA-6 claimed <=18!)")
print(f"  expandf B12/B22(63): 14-ply returns c12={c1[11]},{c2[11]} -> 10+1+14 = 25 (SA-6 claimed <=18!)")

print("\n[3] Reproducing Castling tag 02 f6 == 42 omission (t06_fide_lift.md line 95):")
d02_45 = list(map(int, (CC / "results/02/45.log").read_text().split()))
assert d02_45[0] == 45 and d02_45[3] == 27  # 15 + 27 = 42!
print("  Checkmate-Castling/results/02/45.log: dep=27 => 15+27=42 (line 95 said 'only at f6, tags 00 and 01').")

print("\nALL SA-28 REPRODUCIBLE AUDIT CHECKS PASSED.")
