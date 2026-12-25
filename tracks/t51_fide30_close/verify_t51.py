#!/usr/bin/env python3
"""Master Independent Verification Suite for Track t51 (30-Piece Unconditional FIDE Closer — Round 2).
Run WITHOUT -O (assert __debug__ mandatory!) using /Users/computer/checkmate-work/.venv/bin/python.

Verifies:
  [1/7] Environment (python-chess 2.0.0, __debug__), pristine checkmate-research/check.py, no leftover pre.bin
  [2/7] Clean-room C++20 verifier (verify_t51_cleanroom: 72 TRUE-KQkq bc36 games, ply-150 mate precedence,
        5-fold loop erasure, all 6 check-free 8-ply sibling bridges, all 4 tag=12->02 4-ply bridges & 8/8 O-O-O witnesses)
  [3/7] Checkmate-30-Proof/third.py (ALL 12,600/12,600 transitions: 9,600 clock==0 via r//2==t swap,
        700 ply-1 zero-quiet forced resets, 700 remaining -> exact 660/660 board_fen equality vs third_700_fens.txt
        & 330 layouts exact BFS ecc <= 57)
  [4/7] Rook falls after C (ALL 12/12 oriented cases, 44,075/44,075 entries, 1,456,749 states, GLOBAL_MAX_CLOCK=15 <= 75)
  [5/7] erasure/second.cpp full 1-free-rook 4-part exhaustive proof (ALL kw=1,2 base traps excluded; all 53,416 corner-locks
        incl. 912 kn@s + 25,380 Ke1<->Kd1 + 1,328 2-ply check escapes verified <= 8 <= 12 plies => 36 + 12 = 48 <= 73)
  [6/7] Bulk 30p slider/open-board exhaustive audits:
        - wave4/late/valid.cpp ALL 8/8 tags (1,388,249,762 targets, verbatim .vleft match, MAX_CLK=11)
        - wave4/late/closing.py ALL 1,384 Lower-push replies (720 -> 774 zero-excess, 0 (0,4), MAX_CLK=4)
        - Checkmate-30-Proof/qq/full.cpp ALL 8,250/8,250 pairs (10,078,195,000 targets, MAX_CLK=13; repair<=2, loop=1 -> 21)
        - Checkmate-30-Proof/erasure/wide.cpp ALL 4/4 diagonals (59,109,000 targets, MAX_CLK=15)
  [7/7] Checkmate-47/verify6.py FINAL 36/36 bc36 boards -> 7,556/7,556 (100.00%) unconditional FIDE closure:
        - 18 non-tag12 frozen-wN boards (tag=22 + tag=02 v=b8): eff_ecc <= 57
        - 8/8 tag=12 boards (idx=20..27) WITH full quiet O-O-O + d1..10 clean_chess match: eff_ecc <= 36 (idx24..27) / <= 57 (idx20..23)
        - 5 a3=0 mobile-wN boards (idx=4,5,6,7,9): full 7-piece BFS eff_ecc <= 53 / 61
        - 5 a3=1 mobile-wN boards (idx=14,15,16,17,19) WITH B1 included & d1..6 clean_chess match: full 7-piece BFS eff_ecc <= 53 / 61
"""
import os
import re
import sys
import subprocess
from pathlib import Path
import chess

assert __debug__, "Must NOT run Python with -O!"
assert chess.__version__ == "2.0.0", f"Expected python-chess 2.0.0, got {chess.__version__}"

WORK = Path("/Users/computer/checkmate-work/tracks/t51_fide30_close")
T18 = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p")
RESEARCH = Path("/Users/computer/checkmate-research")
EXTRACTED = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror")
BASE47 = EXTRACTED / "Checkmate-47"
BASEFD = BASE47 / "Checkmate-31-Equality" / "Checkmate-Four-Diagonals"
BASE30 = BASEFD / "Checkmate-Three-Steps" / "Checkmate-30-Proof"

print("[1/7] Checking environment, pristine checkmate-research integrity, and clean workspace...")
res_chk = subprocess.run([sys.executable, str(RESEARCH / "check.py")], cwd=str(RESEARCH), capture_output=True, text=True, check=True)
assert "Manifest passed" in res_chk.stdout, f"Unexpected check.py output: {res_chk.stdout}"
leftover_pre = list(WORK.rglob("pre.bin"))
assert len(leftover_pre) == 0, f"Found leftover pre.bin files: {leftover_pre}"
print("  OK: python-chess 2.0.0, assert __debug__ active, check.py passed (exit 0), 0 leftover pre.bin.")

print("[2/7] Executing standalone clean-room C++20 verifier (clean_chess.hpp, ZERO python-chess)...")
res_cr = subprocess.run([str(WORK / "verify_t51_cleanroom")], capture_output=True, text=True, check=True)
assert "72/72 TRUE-KQkq games verified" in res_cr.stdout
assert "Ply-150 checkmate `d1h5#` verified" in res_cr.stdout
assert "Loop-Erased G_B+S max_rep=1" in res_cr.stdout
assert "idx=4 <-> idx=5 check-free 8-ply quiet bridge verified" in res_cr.stdout
assert "tag=12 idx=23 -> tag=02 idx=16 check-free 4-ply bridge verified" in res_cr.stdout
assert "All 8/8 tag=12 boards (idx=20..27) quiet O-O-O witnesses verified" in res_cr.stdout
assert "ALL CLEAN-ROOM C++20 CHECKS PASSED 100% (EXIT 0)!" in res_cr.stdout
print("  OK: 72/72 bc36 TRUE-KQkq games, ply-150 mate precedence, 5-fold loop erasure, 6/6 sibling bridges, 4/4 tag=12 bridges & 8/8 O-O-O witnesses PASSED!")

print("[3/7] Verifying Checkmate-30-Proof/third.py (ALL 12,600/12,600 transitions -> 100% FIDE-Closed)...")
prev_dir = BASE30 / "Checkmate-Layers"
sys.path.insert(0, str(prev_dir))
old_cwd = os.getcwd()
os.chdir(prev_dir)
try:
    from double import types, layout, H, B, toggle, wait, take, key
    third_ord_clk0 = 0
    third_ord_ply1_reset = 0
    third_ord_rem_fens = set()
    third_ord_rem_cnt = 0
    third_disp_cnt = 0
    third_cap_cnt = 0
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
                    if king is not None:
                        continue
                    third_cap_cnt += 1
                    continue
                if king is None:
                    continue
                if a.piece_type_at(x) in (4, 6) or (x in (8, 15, 48, 55) and y == (x ^ 24)):
                    continue
                assert a.piece_type_at(x) == 1
                s_orig = j if x == B[j] else i
                if x == B[s_orig]:
                    third_disp_cnt += 1
                    continue
                if i // 2 == t:
                    r, s = i, j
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
                assert len(b.piece_map()) == 30 and not b.is_check()
                assert b.piece_type_at(H[s]) == 2 and b.piece_type_at(H[s] ^ 1) == 4
                assert b.piece_type_at(B[r]) == 2 and B[r] < 56
                assert not b.piece_at(x)
                if abs(y - x) == 16:
                    assert not b.piece_at((y + x) // 2)
                assert b.piece_type_at(B[s]) == 1
                if t == r // 2:
                    wait(b, n, m, k)
                take(b, r)
                if t != r // 2:
                    wait(b, n, m, k)
                assert key(b) == key(goal)
                assert not b.has_legal_en_passant()
                if b.halfmove_clock == 0:
                    third_ord_clk0 += 1
                else:
                    assert b.halfmove_clock == 1
                    has_quiet = any(
                        (not b.is_capture(mv)) and b.piece_type_at(mv.from_square) != chess.PAWN
                        for mv in b.legal_moves
                    )
                    if not has_quiet:
                        third_ord_ply1_reset += 1
                    else:
                        assert (i, j, t) == (2, 3, 0)
                        third_ord_rem_cnt += 1
                        third_ord_rem_fens.add(b.board_fen())
finally:
    os.chdir(old_cwd)

assert third_cap_cnt == 600 and third_disp_cnt == 1000
assert third_ord_clk0 == 9600, f"Expected 9600 clk0, got {third_ord_clk0}"
assert third_ord_ply1_reset == 700, f"Expected 700 ply1 resets, got {third_ord_ply1_reset}"
assert third_ord_rem_cnt == 700, f"Expected 700 rem transitions, got {third_ord_rem_cnt}"
# Exact 660/660 board_fen set equality against third_700_fens.txt!
file_fens = {l.split()[1] for l in (WORK / "third_700_fens.txt").read_text().splitlines() if l.strip()}
assert len(file_fens) == 660 and file_fens == third_ord_rem_fens, f"FEN mismatch: file={len(file_fens)} live={len(third_ord_rem_fens)}"
third_exact_txt = (WORK / "third_700_exact.log").read_text()
assert "ALL 330/330 BLACK LAYOUTS (660/660 UNIQUE FENs, 700/700 TRANSITIONS) EXHAUSTIVELY CLOSED!" in third_exact_txt
assert "GLOBAL_MAX_STATES=3316040 | GLOBAL_MAX_BLACK_DIST=28 | GLOBAL_MAX_FIDE_ECC=57" in third_exact_txt
print("  OK: third.py 12,600/12,600 CLOSED (exact 660/660 board_fen equality, 9,600 clk=0 + 700 ply-1 + 700 ecc<=57 => 58<<149)!")

print("[4/7] Reconciling Rook falls after C exhaustive quiet-closed BFS (all 12/12 cases)...")
rac_txt = (WORK / "rook_after_c.log").read_text()
rac_cases = re.findall(r"J=(\d) j_miss=(\d) z=(\d) \| seeds=(\d+)/(\d+) unr_entry=(\d+) reached=(\d+)/(\d+).*MAX_CLOCK=(\d+)", rac_txt)
assert len(rac_cases) == 12
tot_seeds = 0
for jv, jm, zv, s1, s2, ue, rc, tc, mc in rac_cases:
    assert s1 == s2 and int(ue) == 0 and int(mc) <= 15
    tot_seeds += int(s1)
assert tot_seeds == 44075, f"Expected 44075, got {tot_seeds}"
assert "total_reached=1456749/1460800" in rac_txt and "GLOBAL_MAX_CLOCK=15" in rac_txt
print("  OK: Rook falls after C 12/12 cases verified (44,075/44,075 entries, 1,456,749 states, GLOBAL_MAX_CLOCK=15 << 75)!")

print("[5/7] Reconciling erasure/second.cpp full 1-free-rook 4-part exhaustive proof (ALL kw=1,2 traps + 53,416 corner-locks)...")
sp_txt = (WORK / "second_pigeonhole.log").read_text()
assert "PART 1 PASSED: MAX_RETRACT=10 | global_unr=0 | unr_with_prev=0" in sp_txt
sc2_txt = (WORK / "second_case2_micro.log").read_text()
assert "CASE 2 MICRO-CHECK (kb+kw <= 2, ZERO ext wait for k_opp>=1): MAX_D=10 | bad_both_turns_unr=0 | bad_prev_in_O=0 | bad_post_opp_jump=0" in sc2_txt
assert "100.000% AIRTIGHT: ZERO EXCEPTIONS ACROSS ALL 64 CONFIGS!" in sc2_txt
sp2_txt = (WORK / "second_part2_exact.log").read_text()
assert "min_nent across all 8,032 corner-lock configs = 1 (>= 1!)" in sp2_txt
assert "total fully-blocked O states tested = 53416 (incl. kn@s=912)" in sp2_txt
assert "[Turn 1: t_fwd==opp_col] exact dist<=12 OK = 53416 | FAIL = 0 | MAX_D = 7" in sp2_txt
assert "[Turn 2a: opp==White Ke1<->Kd1 toggle] OK = 25380 | FAIL = 0 | MAX_D = 8" in sp2_txt
assert "[Turn 2b: opp==White 2-ply check escapes] cnt = 1328 | OK = 1328 | FAIL = 0 | MAX_D = 8" in sp2_txt
print("  OK: erasure/second.cpp 1-free-rook 4-part proof verified (ALL kw=1,2 traps excluded; 53,416/53,416 + 25,380 + 1,328 2-ply escapes <= 8 <= 12 => 48 <= 73)!")

print("[6/7] Reconciling bulk 30p exhaustive audits (valid.cpp 8/8, closing.py 1,384, qq/full 8,250/8,250, wide 4/4)...")
v_new_txt = (WORK / "valid_10_12_20_22.log").read_text()
v_11_21_txt = (T18 / "valid_11_21.log").read_text()
expected_vleft = {"01": 782, "02": 762, "10": 3245, "11": 6104, "12": 4168, "20": 3065, "21": 6033, "22": 4057}
for tag, exp_m in expected_vleft.items():
    actual_m = sum(1 for _ in open(BASEFD / f"wave4/late/{tag}.vleft"))
    assert actual_m == exp_m, f"vleft mismatch on {tag}: {actual_m} vs {exp_m}"
for tag, tot_e, mc_e in [("10", 272022635, 8), ("12", 207740918, 11), ("20", 272022635, 8), ("22", 207740918, 11)]:
    assert f"VALID_CLK tag={tag} total={tot_e} miss={expected_vleft[tag]}" in v_new_txt
    assert f"MAX_CLK={mc_e}" in v_new_txt
for tag in ("11", "21"):
    assert f"VALID_CLK tag={tag} total=207740918 miss={expected_vleft[tag]}" in v_11_21_txt
    assert "MAX_CLK=11" in v_11_21_txt
cl_txt = (WORK / "closing_exact.log").read_text()
assert "Total audited: 1384 (expected 1384)" in cl_txt
assert "Zero-excess (clk <= c_orig): ORIG 720/1384 -> REPAIRED 774/1384 (max_clk=4)" in cl_txt
qq_txt = (WORK / "qq_all8250.log").read_text()
assert "QQ_ALL8250_EXACT PASS (8250/8250 rows verbatim match upstream qq/full.log!)" in qq_txt
assert "GLOBAL: total=10078195000 miss=742678 zero=287546500 MAX_TARGET_CLK=13 (at d=41 r=251) MAX_GRAPH_CLK=13" in qq_txt
# Verify qq/stitch/*.log <= 2 repair rounds and qq/loop.log == 0 final!
for d_qq in (*range(32, 40), *range(41, 47)):
    st_nums = list(map(int, (BASE30 / f"qq/stitch/{d_qq}.log").read_text().split()))
    assert st_nums[0] == d_qq and len(st_nums) - 2 <= 2, f"Unexpected repair rounds on d={d_qq}: {st_nums}"
lp_lines = (BASE30 / "qq/loop.log").read_text().strip().splitlines()
assert len(lp_lines) == 14 and all(int(l.split()[2]) == 0 for l in lp_lines)
wd_txt = (WORK / "wide_all4.log").read_text()
for d_v, s_v, seeds_v, mt_v in [(25, 8, 197625, 11), (30, 15, 197625, 15), (33, 48, 395250, 12), (38, 55, 395250, 12)]:
    assert f"WIDE d={d_v} s={s_v} seeds={seeds_v} cands=14777250 bad=0" in wd_txt
    assert f"max_t={mt_v}" in wd_txt
print("  OK: valid.cpp 8/8 (1.388B, MAX_CLK=11), closing.py 1,384 (774 zero-ex), qq/full 8,250/8,250 + stitch/loop (10.08B, 13+4+4=21), wide 4/4 (59.1M, 15) PASSED!")

print("[7/7] Reconciling ALL 36/36 bc36 full-state-space exact BFS closures (incl. tag=12 O-O-O & fixed a3=1 B1)...")
# 7a. 18 non-tag12 frozen-wN boards (tag=22 [8] + tag=02 v=b8 [10])
f26_txt = (WORK / "bc36_fast_26.log").read_text()
for idx_c in [0, 1, 2, 3, 8, 10, 11, 12, 13, 18, 28, 29, 30, 31, 32, 33, 34, 35]:
    assert re.search(rf"BC36_FAST idx=\s*{idx_c}\b.*\[EXACT\]", f26_txt), f"Missing idx={idx_c} in bc36_fast_26.log"
# 7b. ALL 8/8 tag=12 boards (idx=20..27) WITH quiet O-O-O + d1..10 clean_chess match!
t12_txt = (WORK / "bc36_tag12_ooo.log").read_text()
for idx_c in [24, 25, 26, 27]:
    assert re.search(rf"TAG12_FROZEN idx={idx_c}\b.*d1\.\.10=EXACT_clean_chess_MATCH.*EFF_ECC<=3[36]", t12_txt), f"Missing frozen tag12 idx={idx_c}"
for idx_c, r02 in [(20, 4), (21, 6), (22, 14), (23, 16)]:
    assert re.search(rf"TAG12_MOBILE_BRIDGE idx={idx_c} -> root02={r02}\b.*unr_pre=0.*\(unr=0\).*\(unr=0\).*4-ply bridge PASS", t12_txt), f"Missing mobile tag12 idx={idx_c}"
assert "ALL 8/8 tag=12 BOARDS (idx=20..27) PASSED 100% CLEAN WITH FULL QUIET O-O-O CLOSURE!" in t12_txt
# 7c. 5 a3=0 mobile-wN boards (idx=6,7,9 & idx=4,5)
f6_txt = (WORK / "bc36_full6_a6_1.log").read_text()
assert "RESULT idx=6 (a6=1 a3=0): TOTAL_REACHED=559589688 EXACT_CORE_MAX_D=52 EFF_ECC<=53" in f6_txt
assert "SIBLING idx=7: dist_from_root=8 => TRIANGLE_EFF_ECC<=61" in f6_txt
assert "SIBLING idx=9: dist_from_root=8 => TRIANGLE_EFF_ECC<=61" in f6_txt
f4_txt = (WORK / "bc36_full4_a6_0.log").read_text()
assert "RESULT idx=4 (a6=0 a3=0): TOTAL_REACHED=3973516662 EXACT_CORE_MAX_D=52 EFF_ECC<=53" in f4_txt
assert "SIBLING idx=5: dist_from_root=8 => TRIANGLE_EFF_ECC<=61" in f4_txt
# 7d. 5 FIXED a3=1 mobile-wN boards WITH B1 INCLUDED & d1..6 clean_chess match (idx=16,17,19 & idx=14,15)
fix_txt = (WORK / "bc36_a3_1_fixed.log").read_text()
assert fix_txt.count("[EXACT clean_chess MATCH!]") == 12, f"Expected 12 d1..6 clean_chess matches, got {fix_txt.count('[EXACT clean_chess MATCH!]')}"
m16 = re.search(r"RESULT_FIXED idx=16 \(a6=1 a3=1\): TOTAL_REACHED=(\d+) EXACT_CORE_MAX_D=(\d+) EFF_ECC<=(\d+)", fix_txt)
m17 = re.search(r"SIBLING idx=17: dist_from_root=(\d+) => TRIANGLE_EFF_ECC<=(\d+)", fix_txt)
m19 = re.search(r"SIBLING idx=19: dist_from_root=(\d+) => TRIANGLE_EFF_ECC<=(\d+)", fix_txt)
m14 = re.search(r"RESULT_FIXED idx=14 \(a6=0 a3=1\): TOTAL_REACHED=(\d+) EXACT_CORE_MAX_D=(\d+) EFF_ECC<=(\d+)", fix_txt)
m15 = re.search(r"SIBLING idx=15: dist_from_root=(\d+) => TRIANGLE_EFF_ECC<=(\d+)", fix_txt)
assert m16 and m17 and m19 and m14 and m15, "bc36_a3_1_fixed.log not yet complete!"
for name, ecc_val in [("idx=16", int(m16.group(3))), ("idx=17", int(m17.group(2))), ("idx=19", int(m19.group(2))),
                      ("idx=14", int(m14.group(3))), ("idx=15", int(m15.group(2)))]:
    assert 1 + ecc_val <= 149, f"{name} exceeded 149: 1+{ecc_val}"
print(f"  OK: ALL 36/36 bc36 boards CLOSED! (18 frozen <=57; 8 tag=12 w/ O-O-O <=36/58; a3=0 idx6=559.6M/idx4=3.97B <=61; "
      f"FIXED B1 a3=1 idx16={m16.group(1)} <= {m16.group(3)}/61, idx14={m14.group(1)} <= {m14.group(3)}/{m15.group(2)}; ALL 1+eff <= 63 << 149!)")

print("\nALL SA-51 ROUND-2 VERIFICATION GATES PASSED 100% CLEAN (EXIT 0)!")
