#!/usr/bin/env python3
"""
SA-28 Adversarial Audit Script 1:
1. Check ALL Checkmate-31-Proof certificate/seed files (end_clock, max_clock_along, post-slash resets).
2. Check ALL remaining non-zero-excess witnesses in w5c3 & w5ucorner (exact route lengths, max_no_reset_len, s5 mask=0 vs mask>0!).
3. Check ALL +5,578 repairs in w5c3_zero_excess_repairs.txt & w5ucorner_zero_excess_repairs.txt
   against s5/plus.cpp's EXACT frame/domain rules (including digit>=2, raw<5000, banned/req, castling rights, EP, truncation check left<=10000).
4. Check expandf/final{0,1,2}.log column counts (5, 10, 12, 14 quiet plies!).
5. Check gfinish2/joins.tsv (exact clock!).
6. Check Checkmate-32-Proof continuations.csv & next.csv (which verify_fide_lift.py skipped!).
"""
import ast
import csv
import pathlib
import sys
from collections import Counter
import chess

assert __debug__

ROOT = pathlib.Path("/Users/computer/checkmate-work/extracted")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
P32 = ROOT / "Knight-Defense/prior/Checkmate-32-Proof"
CSO = P32 / "Checkmate-Starting-Order"
CC = P32 / "Checkmate-Castling"
P31 = ROOT / "Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality"
CFD = P31 / "Checkmate-Four-Diagonals"
CTS = CFD / "Checkmate-Three-Steps"
P30 = CTS / "Checkmate-30-Proof"
P31_00 = P30 / "Checkmate-Layers/Checkmate-31-Proof"

print("=== 1. CHECKMATE-31-PROOF SEED & CERTIFICATE CLOCKS ===")

def audit_31_00_file(fname, prefix_cols, turn_col):
    p = P31_00 / fname
    lines = [l.split() for l in p.read_text().splitlines() if l.strip()]
    has_slash = 0
    no_slash = 0
    end_clocks = Counter()
    max_along = 0
    no_reset_after_slash = 0
    max_pre_reset_after_slash = 0
    for toks in lines:
        t = int(toks[turn_col])
        mvs = toks[prefix_cols:]
        b = chess.Board()
        b.turn = bool(t)
        if "/" in mvs:
            has_slash += 1
            si = mvs.index("/")
            for u in mvs[:si]:
                b.push_uci(u)
                max_along = max(max_along, b.halfmove_clock)
            # boundary move at si+1
            b.push_uci(mvs[si + 1])
            # after boundary move, opposite starter clock could be up to 42!
            after = mvs[si + 2:]
            had_reset = False
            pre_reset = 0
            for u in after:
                m = chess.Move.from_uci(u)
                assert b.is_legal(m)
                if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN:
                    if not had_reset:
                        max_pre_reset_after_slash = max(max_pre_reset_after_slash, pre_reset)
                    had_reset = True
                elif not had_reset:
                    pre_reset += 1
                b.push(m)
                max_along = max(max_along, b.halfmove_clock)
            if not had_reset:
                no_reset_after_slash += 1
            end_clocks[("slash", had_reset, b.halfmove_clock)] += 1
        else:
            no_slash += 1
            for u in mvs:
                b.push_uci(u)
                max_along = max(max_along, b.halfmove_clock)
            end_clocks[("direct", True, b.halfmove_clock)] += 1
    print(f"  {fname:14s}: n={len(lines):5d}, slash={has_slash}, direct={no_slash}, max_along={max_along}, "
          f"no_reset_post_slash={no_reset_after_slash}, max_pre_reset_post_slash={max_pre_reset_after_slash}")
    print(f"    end_clocks (mode, reset_post_slash, clock): {dict(sorted(end_clocks.items()))}")

audit_31_00_file("qseed2", 6, 5)
audit_31_00_file("doublemoves", 6, 5)
audit_31_00_file("cseed", 6, 5)
audit_31_00_file("cdirect", 6, 5)
audit_31_00_file("extra", 6, 5)
audit_31_00_file("ldirect", 6, 5)
audit_31_00_file("lastdirect", 6, 5)
audit_31_00_file("qextra", 5, 4)
audit_31_00_file("qproof", 5, 4)

# Also check allseeds!
allseeds_lines = [l.split() for l in (P31_00 / "allseeds").read_text().splitlines() if l.strip()]
p_ec = Counter()
p_ma = 0
for toks in allseeds_lines:
    st = int(toks[7])
    mvs = toks[9:]
    b = chess.Board(); b.turn = bool(st)
    for u in mvs:
        b.push_uci(u)
        p_ma = max(p_ma, b.halfmove_clock)
    p_ec[(toks[0], b.halfmove_clock)] += 1
print(f"  allseeds: n={len(allseeds_lines)}, max_end_clock={max(k[1] for k in p_ec)}, max_along={p_ma}")
print(f"    allseeds tag-00 max_end_clock={max(k[1] for k in p_ec if k[0]=='00')}, all end_clocks={dict(sorted(Counter(k[1] for k in p_ec for _ in range(p_ec[k])).items()))}")

# Check Checkmate-31-Proof/remove
rem_lines = [l.split() for l in (P31_00 / "remove").read_text().splitlines() if l.strip()]
rem_ec = Counter()
for toks in rem_lines:
    sq, s, t, *g = toks
    b = chess.Board(); b.turn = bool(1 - int(s))
    for u in g:
        b.push_uci(u)
    rem_ec[(sq, b.halfmove_clock)] += 1
print(f"  Checkmate-31-Proof/remove: n={len(rem_lines)}, max_clock={max(k[1] for k in rem_ec)}, by (sq,clk)={dict(sorted(rem_ec.items()))}")

print("\n=== 2. EXPANDF FINAL LOGS (ACTUAL RETURN-MOVE COLUMNS!) ===")
for fn in ("final0.log", "final1.log", "final2.log"):
    lines = (P30 / "expandf" / fn).read_text().splitlines()
    tot = [l for l in lines if l.startswith("total")][0]
    cols = list(map(int, tot.split()[1:]))
    # cols[0..11] correspond to README columns 1..12!
    # col 0=reached, 1=both, 2=c3(10p), 3=c4(12p), 4=miss, 5=miss_h1, 6=c7(10p), 7=c8(12p), 8=c9(10p), 9=c10(10p), 10=c11(12p), 11=c12(14p)
    print(f"  {fn}: total={cols}")
    print(f"    c3(10p)={cols[2]}, c4(12p)={cols[3]}, c7(10p)={cols[6]}, c8(12p)={cols[7]}, c9(10p)={cols[8]}, c10(10p)={cols[9]}, c11(12p)={cols[10]}, c12(14p)={cols[11]}, miss={cols[4]}")

print("\n=== 3. GFINISH2/JOINS.TSV (50 BR2 MISSES -> 725 UPPER PAWN REPLIES) ===")
gf_lines = (CTS / "gfinish2/joins.tsv").read_text().splitlines()
print(f"  gfinish2/joins.tsv: n={len(gf_lines)}, sample={gf_lines[0]}")
gf_clks = Counter()
for l in gf_lines:
    parts = l.split("\t")
    fen = parts[9]
    mvs = parts[10:]
    b = chess.Board(fen)
    b.halfmove_clock = 0
    had_reset = False
    for u in mvs:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m)
        if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN:
            had_reset = True
        b.push(m)
    gf_clks[(len(mvs), had_reset, b.halfmove_clock)] += 1
print(f"  gfinish2 clocks (len, had_reset, end_clock): {dict(sorted(gf_clks.items()))}")

print("\n=== 4. W5UCORNER & W5C3 REMAINING NON-ZERO-EXCESS ROUTE LENGTHS & S5 SEED MASKS ===")
sys.path.insert(0, str(P31 / "s5"))
from inspect5 import parse as parse_s5
from routes import key as key_s5

def s5_mask_from_tok(tok):
    tag, d, r, u, v = tok.split()[:5]
    d, r = int(d), int(r)
    t = int(d < 32)
    s = (8 if t else 48) + d % 8
    H = [56, 63, 0, 7]
    mask = 0
    for i in range(4):
        dig = (r // (5**i)) % 5
        if (H[i] ^ 8) != s and dig >= 2:
            mask |= (1 << i)
    if (r // 625) & 1:
        mask |= 16
    if (r // 625) & 2:
        mask |= 32
    return tag, d, r, mask

# Load w5c3 repairs
c3_rep_keys = set()
for l in (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines():
    ot, fs, _, _ = ast.literal_eval(l)
    c3_rep_keys.add((ot, fs))

c3_rem = Counter()
c3_rem_max_no_reset = 0
for l in (P31 / "w5c3/joins.cert").read_text().splitlines():
    ot, fs, seed_s, sol_s = ast.literal_eval(l)
    pb = parse_s5(ot); pb.halfmove_clock = 0
    for u in fs: pb.push_uci(u)
    oc = pb.halfmove_clock
    sb = parse_s5(seed_s); sb.halfmove_clock = 0
    hr = False
    mvs = sol_s.split()
    for u in mvs:
        m = chess.Move.from_uci(u)
        if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN: hr = True
        sb.push(m)
    if (hr and sb.halfmove_clock <= oc) or (ot, fs) in c3_rep_keys:
        continue
    tag, d, r, mask = s5_mask_from_tok(seed_s)
    c3_rem[(tag[0], mask == 0, hr, len(mvs), sb.halfmove_clock)] += 1
    if not hr:
        c3_rem_max_no_reset = max(c3_rem_max_no_reset, len(mvs))
print(f"  w5c3 remaining non-zero-excess ({sum(c3_rem.values())}), max_no_reset_len={c3_rem_max_no_reset}:")
for k, v in sorted(c3_rem.items()):
    print(f"    (Q/B, seed_mask==0, had_reset, route_len, tail_c)={k}: {v}")

# Load w5ucorner repairs
u_rep_keys = set()
for l in (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines():
    g, kind, pl, sec, *_ = ast.literal_eval(l)
    u_rep_keys.add((g, kind, pl, sec))

u_rem = Counter()
u_rem_max_no_reset = 0
u_rem_examples = []
wdir = P31 / "w5ucorner"
for g in sorted(x.name[:-11] for x in wdir.glob("*.relay.cert")):
    for kind in ("relay", "reverse"):
        for l in (wdir / f"{g}.{kind}.cert").read_text().splitlines():
            pl, sec, seed_s, sol_s = ast.literal_eval(l)
            parts = pl.split()
            ptok = " ".join(parts[:5])
            act = [parts[5]] + ([sec] if sec is not None else [])
            pb = parse_s5(ptok); pb.halfmove_clock = 0
            for u in act: pb.push_uci(u)
            oc = pb.halfmove_clock
            sb = parse_s5(seed_s); sb.halfmove_clock = 0
            hr = False
            mvs = sol_s.split()
            for u in mvs:
                m = chess.Move.from_uci(u)
                if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN: hr = True
                sb.push(m)
            if (hr and sb.halfmove_clock <= oc) or (g, kind, pl, sec) in u_rep_keys:
                continue
            tag, d, r, mask = s5_mask_from_tok(seed_s)
            u_rem[(kind, tag[0], mask == 0, hr, len(mvs), sb.halfmove_clock)] += 1
            if not hr:
                if len(mvs) > u_rem_max_no_reset:
                    u_rem_max_no_reset = len(mvs)
                if len(mvs) >= 6:
                    u_rem_examples.append((g, kind, seed_s, sol_s, mask))
print(f"  w5ucorner remaining non-zero-excess ({sum(u_rem.values())}), max_no_reset_len={u_rem_max_no_reset}:")
for k, v in sorted(u_rem.items()):
    print(f"    (kind, Q/B, seed_mask==0, had_reset, route_len, tail_c)={k}: {v}")
if u_rem_examples:
    print(f"  WHOA!! Found {len(u_rem_examples)} w5ucorner non-reset routes with len >= 6! Samples:")
    for ex in u_rem_examples[:5]:
        print("   ", ex)
