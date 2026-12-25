#!/usr/bin/env python3
"""SA-62 Independent Clean-Room Audit of:
  1. wave4/late/closing.py (all 1,384 Lower-push replies + export ALL 54 repaired Code-3 sequences
     for independent clean-room C++20 clean_chess.hpp replay!)
  2. Gate-2 & Gate-4 full arithmetic, file-link, sum, and open-window verification of t51_fide30_close.md!
"""
import os, re, sys, shutil, subprocess
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__
assert c.__version__ == "2.0.0"

OUT = Path("/Users/computer/checkmate-work/tracks/t62_qc_t51")
T51 = Path("/Users/computer/checkmate-work/tracks/t51_fide30_close")
T18 = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p")
REPORT = Path("/Users/computer/checkmate-work/reports/t51_fide30_close.md")
BASEFD = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals")
TMP_BASE = OUT / "tmp_closing_base"
RIGHTS_BIN = T51 / "rights_bin"

# === PART 1: Gate-2 & Gate-4 Arithmetic + Link Verification on t51_fide30_close.md ===
print("=== PART 1: Gate-2 Link & Arithmetic Audit of t51_fide30_close.md ===")
txt = REPORT.read_text()
links = re.findall(r"file://([^)#\s]+)", txt)
missing_links = [p for p in links if not Path(p).exists()]
print(f"  Total file:// links: {len(links)}, missing: {len(missing_links)}")
if missing_links:
    print("  MISSING LINKS:", missing_links)

# Check valid.cpp 8-tag target sum!
# From t18: 01, 02 = 6,620,410 each; 11, 21 = 207,740,918 each
# From t51: 10, 20 = 272,022,635 each; 12, 22 = 207,740,918 each
sum_01_02_11_21 = 2 * 6620410 + 2 * 207740918
sum_10_12_20_22 = 2 * 272022635 + 2 * 207740918
sum_all8 = sum_01_02_11_21 + sum_10_12_20_22
print(f"  valid.cpp: 01+02+11+21={sum_01_02_11_21:,} (report: 428.72M), 10+12+20+22={sum_10_12_20_22:,} (report: 959.53M), ALL8={sum_all8:,} (report: 1,388,249,762)")
assert sum_all8 == 1388249762

# Check bc36 10 mobile-wN state sum!
sum_bc36_10 = 494003607 + 559589688 + 3509090210 + 3973516662
print(f"  bc36 4-root state sum={sum_bc36_10:,} (report L20/L76: 8,536,200,167)")
assert sum_bc36_10 == 8536200167

# Check wide.cpp 4-diag target sum & qxp+wide sum!
sum_wide = 4 * 14777250
sum_qxp_wide = 581856000 + sum_wide
print(f"  wide 4/4={sum_wide:,} (report: 59,109,000); qxp+wide={sum_qxp_wide:,} (report L138: 640.97M)")
assert sum_wide == 59109000
assert abs(sum_qxp_wide - 640965000) == 0

# Check third.py partition sum!
# Report L26 & L41: 600 cap + 1,000 disp + 9,600 ord clk=0 + 700 ply-1 + 700 BFS = 12,600!
# Wait: check L26! "(+4,400 transitions 5,200 -> 9,600)"
assert 600 + 1000 + 9600 + 700 + 700 == 12600
assert 5200 + 4400 == 9600
# Wait: check L108! "4,100 of 11,000 ordinary advances (400 sealed-BQ + 3,700 unlocked-BQ) remained open at c=1"
# Check t18 L104: 5,200 c=0 + 700 ply-1 + 1,000 sealed-BQ <=37 = 6,900; 11,000 - 6,900 = 4,100!
assert 11000 - (5200 + 700 + 1000) == 4100
assert 400 + 3700 == 4100

# Check closing.py sums!
# Report L31 & L47 & L131: 720 + 54 = 774; 774/1384 = 55.9248% -> 55.9%; 774 + 168 + 442 = 1384!
assert 720 + 54 == 774
assert 774 + 168 + 442 == 1384

# Check open windows L <= 149 - c (to reset) / 150 - c (to mate) => Open window [150-c, 150]!
# Wait: check EVERY row in Section 5.2 table (L136-142)!
checks_win = [
    ("qxp+wide", 15, 134, 135),
    ("locked+finish+last", 6, 143, 144),
    ("qq+repair+loop", 21, 128, 129),
    ("f+closing+unlock", 4, 145, 146),
    ("valid+runner (f.cpp)", 20, 129, 130),
    ("valid+runner (SA-35: 28+11+5=44)", 44, 105, 106),
    ("valid+runner (SA-28: 45+11+5=61)", 61, 88, 89),
]
for name, clk, allow_reset, allow_mate in checks_win:
    assert 149 - clk == allow_reset and 150 - clk == allow_mate, f"Window mismatch on {name}"
print("  ALL open-window formulas (149-c / 150-c) verified EXACT!")

# Check verify_t51.py docstring bug!
vpy = (T51 / "verify_t51.py").read_text()
if "43,625/43,625" in vpy:
    print("  NOTE (Minor Hygiene): verify_t51.py line 11 docstring says '43,625/43,625' whereas line 163 asserts 44,075!")

# === PART 2: Re-run closing.py & export ALL 54 repaired sequences for clean_chess.hpp replay ===
print("\n=== PART 2: Re-auditing closing.py & Exporting 54 Repaired Code-3 Witnesses ===")
sys.path.insert(0, str(BASEFD / "sol44"))
import discover
discover.BASE = TMP_BASE
sys.path.insert(0, str(BASEFD / "wave4/late"))
sys.argv = ["closing.py", "01"]
os.chdir(BASEFD / "wave4/late")
import runner

def verify_tail_full(t, b, d, tail, p):
    s = 8 + d % 8
    origs = [s, (s + d) // 2] if abs(s - d) == 16 and (s % 8 in (0, 7) or (s % 8 == 5 and t[1] != '0')) else [s]
    best = None
    for orig in origs:
        if b.piece_at(orig): continue
        g = runner.stage(b, d, orig); g.turn = True; D = c.Move(orig, d)
        pre_d = discover.distance(g)
        if pre_d == 255: continue
        q = g.copy(stack=False); q.halfmove_clock = 0
        if not q.is_legal(D): continue
        q.push(D)
        if (t[::-1], q.mirror().board_fen()) in discover.forced: continue
        ok = True
        for w in tail:
            if not q.is_legal(w): ok = False; break
            q.push(w)
        if ok and runner.key(q) == runner.key(p) and not q.has_legal_en_passant():
            cand = (q.halfmove_clock, pre_d, g.fen(), [D.uci()] + [w.uci() for w in tail], p.fen())
            if best is None or cand[0] < best[0]:
                best = cand
    return best

repaired_54 = []
orig_c = Counter(); rep_c = Counter()
try:
    for tag in ("10", "11", "20", "21"):  # check all 8 actually!
        pass
    for tag in ("01", "02", "10", "11", "12", "20", "21", "22"):
        tag_dir = TMP_BASE / "global/base" / tag
        tag_dir.mkdir(parents=True, exist_ok=True)
        pre_path = tag_dir / "pre.bin"
        subprocess.run([str(RIGHTS_BIN), "0", tag], cwd=str(tag_dir), check=True, stdout=subprocess.DEVNULL)
        discover.table.cache_clear()
        rows = []
        for l in open(BASEFD / f"wave4/late/{tag}.vleft"):
            t, *w = l.split()
            rows.append((t.zfill(2), *map(int, w[:3]), runner.decode(t.zfill(2), *map(int, w))))
        for l in open(BASEFD / f"wave4/late/{tag}.alt"):
            j, m_s, *_ = l.split(); i = int(j); mv = c.Move.from_uci(m_s)
            t, x, y, d, b = rows[i]
            if d >= 32: continue
            p = runner.step(b, mv)
            c_orig = 0 if b.piece_type_at(mv.from_square) == c.PAWN else 1
            # Original order: 1, 2, 3, 4
            ores = None; ocode = 0
            if mv.from_square == y and b.piece_at(x - 8) == c.Piece(2, True):
                h = x + 8; z = y - 8
                for prev in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~p.occupied & ~(1 << y)):
                    q = runner.stage(p, x - 8, prev); q = runner.stage(q, h, y); q = runner.stage(q, z, x - 8); q.set_piece_at(z, c.Piece(2, True))
                    r0 = verify_tail_full(t, q, d, [c.Move(x - 8, z), c.Move(prev, x - 8), c.Move(y, h)], p)
                    if r0: ores = r0; ocode = 1; break
            if ores is None and p.piece_at(x) == c.Piece(2, False):
                for w in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~p.occupied):
                    for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[w] & ~p.occupied):
                        a = runner.stage(p, x, z)
                        if mv.from_square == y: continue
                        q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                        for f in a.generate_legal_moves():
                            if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                            r0 = verify_tail_full(t, q, d, [c.Move(x, y), f, c.Move(z, w), runner.rev(f), c.Move(w, x)], p)
                            if r0: ores = r0; ocode = 2; break
                        if ores: break
                    if ores: break
            if ores is None and b.piece_at(x) == c.Piece(2, False):
                for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    a = runner.stage(b, x, z); q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                    for f in a.generate_legal_moves():
                        if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                        r0 = verify_tail_full(t, q, d, [c.Move(x, y), f, c.Move(z, x), runner.rev(f), mv], p)
                        if r0: ores = r0; ocode = 3; break
                    if ores: break
            if ores is None and mv.from_square == y and b.piece_at(x - 8) == c.Piece(2, False):
                for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~b.occupied):
                    a = runner.stage(b, x - 8, z); q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                    for f in a.generate_legal_moves():
                        if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                        r0 = verify_tail_full(t, q, d, [c.Move(x, y), f, c.Move(z, x - 8), runner.rev(f), mv], p)
                        if r0: ores = r0; ocode = 4; break
                    if ores: break
            assert ores is not None
            orig_c[(ocode, c_orig, ores[0])] += 1

            # If orig was (2, 0, 4), verify Code 3 repairs it to clock == 0 and save witness!
            if ocode == 2 and c_orig == 0 and ores[0] == 4:
                r3 = None
                assert b.piece_at(x) == c.Piece(2, False)
                for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    a = runner.stage(b, x, z); q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                    for f in a.generate_legal_moves():
                        if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                        r0 = verify_tail_full(t, q, d, [c.Move(x, y), f, c.Move(z, x), runner.rev(f), mv], p)
                        if r0: r3 = r0; break
                    if r3: break
                assert r3 is not None and r3[0] == 0
                repaired_54.append((tag, i, m_s, r3[1], r3[2], " ".join(r3[3]), r3[4]))
        discover.table.cache_clear()
        pre_path.unlink()
finally:
    if TMP_BASE.exists():
        shutil.rmtree(TMP_BASE)

print("  closing.py orig_c:", dict(sorted(orig_c.items())))
print(f"  Exported {len(repaired_54)} repaired Code-3 witnesses (expected 54)!")
assert len(repaired_54) == 54
with open(OUT / "closing_54_witnesses.txt", "w") as out:
    for row in repaired_54:
        out.write("\t".join(map(str, row)) + "\n")
print("  Wrote closing_54_witnesses.txt cleanly (0 leftover pre.bin)!")
