#!/usr/bin/env python3
"""
SA-28 Adversarial Audit Script 3:
1. Run step_depth in expanded 'all' mode for (00, 0, 33) and (00, 7, 38) (omitted by SA-6!).
2. Check corner Pass-2 (24 misses in finish.py/cr.py): do any chain on Pass-1 cr.py (+4+4=+8 -> 33)?
3. Check late Pass-2 (218 misses in end.py/lr.py): do any chain on Pass-1 lr.py (+4+4=+8) or lastdirect (c=1)?
4. Check qlate (29,352 misses in qlr.py + qlend.py): exact mask=0 vs mask>0 split + qlend pawn-vs-quiet check!
5. Compile & run late_audit.cpp (separates pmask==0 NO-RESET targets from pmask>0 post-reset targets!).
6. Compile & run front_audit.cpp (tracks exact depth +1 on 1-ply fallback targets!).
"""
import os, pathlib, subprocess, sys
from collections import Counter

assert __debug__

ROOT = pathlib.Path("/Users/computer/checkmate-work/extracted")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
OUT = pathlib.Path("/Users/computer/checkmate-work/tracks/t28_qc_t06")
P31_00 = ROOT / "Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
INC = "/Users/computer/checkmate-work/include"

print("=== 1. STEP_DEPTH EXPANDED 'all' MODE (OMITTED BY SA-6!) ===")
# Build exact seed text from pawn.py
seeds = {}
for l in (P31_00 / "allseeds").read_text().splitlines():
    p, j, z, i, m, u, v, t, turn, *g = l.split()
    seeds.setdefault((p, int(j), int(z), int(i), int(m), int(u), int(v)), set()).add((int(t), int(turn)))
text = "".join(" ".join(map(str, k)) + "\n" for k in seeds)
for j, d in [(0, 33), (7, 38)]:
    r = subprocess.run(
        [str(T06 / "seed_depths/step_depth"), str(d), "00", str(j), "all"],
        input=text, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, check=True,
    )
    print(f"  step_depth {d} 00 {j} all -> {r.stdout.strip()} (stderr len={len(r.stderr)})")

print("\n=== 2. CORNER & LATE & QLATE EXACT PASS-2 / MASK AUDIT ===")
orig_cwd = os.getcwd()
os.chdir(P31_00)
sys.path.insert(0, str(P31_00))
import chess as c
import cr, lr, qlr, qlend, finish, end, certify

# 2a. Corner Pass-2 (24 misses)
corner_bad_orig = set(cr.bad)
corner_pass1 = {k for k in corner_bad_orig if cr.test(*k)}
corner_after_p1 = corner_bad_orig - corner_pass1
# Load cdirect
cdirect_keys = set()
for r_line in open("cdirect"):
    k, _ = certify.test(r_line, True, False)
    cdirect_keys.add(k)
corner_pass2 = corner_after_p1 - cdirect_keys
print(f"  corner: orig_bad={len(corner_bad_orig)}, pass1(cr)={len(corner_pass1)}, cdirect={len(cdirect_keys)}, pass2={len(corner_pass2)}")
# For each of the 24 pass2 misses, check whether its paired neighbor in pass2 is in corner_graph (depth<=25), cdirect (c=0), OR pass1 (depth<=25+4=29 -> +4 = 33!)!
p2_sources = Counter()
for k in corner_pass2:
    j, d, m, u, v = k
    b = cr.build(*k)
    s = (8 if d < 32 else 48) + d % 8
    avoid = (1 << s) | ((1 << ((s + d) // 2)) if abs(s - d) == 16 else 0) | (1 << (63 if j else 56))
    best = None
    # Check cr.test neighbors
    for a in c.scan_forward(b.knights & b.occupied_co[b.turn]):
        if a == (63 if j else 56): continue
        for y in c.scan_forward(c.BB_KNIGHT_ATTACKS[a] & ~b.occupied):
            for r_sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~b.occupied & ~avoid):
                q = b.copy(); q.set_piece_at(r_sq, q.remove_piece_at(a))
                idx = (j, d, m, q.knights & q.occupied_co[0], q.knights & q.occupied_co[1])
                if idx in corner_pass2 or not q.is_valid() or q.is_check(): continue
                q.push(c.Move(r_sq, y))
                ok = False
                for mv, h in cr.moves(q):
                    f = c.Move(y, a); g = c.Move(mv.to_square, mv.from_square)
                    if h.is_legal(f) and not h.is_capture(f):
                        h.push(f)
                        if h.is_legal(g) and not h.is_capture(g):
                            h.push(g)
                            if h.board_fen() == b.board_fen() and h.turn == b.turn:
                                ok = True; break
                if ok:
                    src = "cdirect(0+4)" if idx in cdirect_keys else ("pass1(25+4+4=33!)" if idx in corner_pass1 else "graph(25+4=29)")
                    if best is None or src.startswith("cdirect") or (src.startswith("graph") and best.startswith("pass1")):
                        best = src
    # Also check finish.ret neighbors (4 plies: wait, r->y, wait^-1, y->a)
    for a in c.scan_forward(b.knights & b.occupied_co[0] & ~(1 << (63 if j else 56))):
        for y in c.scan_forward(c.BB_KNIGHT_ATTACKS[a] & ~b.occupied):
            for r_sq in c.scan_forward(c.BB_KNIGHT_ATTACKS[y] & ~b.occupied & ~(1 << (48 + d % 8)) & ~(1 << 45)):
                q = b.copy(); q.set_piece_at(r_sq, q.remove_piece_at(a))
                idx = (j, d, m, q.knights & q.occupied_co[0], v)
                if idx in corner_pass2 or not q.is_valid() or q.is_check(): continue
                ok = False
                for w, h in cr.moves(q):
                    f = c.Move(r_sq, y); g = c.Move(w.to_square, w.from_square)
                    if h.is_legal(f) and not h.is_capture(f):
                        h.push(f)
                        if h.is_legal(g) and not h.is_capture(g):
                            h.push(g)
                            f2 = c.Move(y, a)
                            if h.is_legal(f2) and not h.is_capture(f2):
                                h.push(f2)
                                if h.board_fen() == b.board_fen() and h.turn == b.turn:
                                    ok = True; break
                if ok:
                    src = "cdirect(0+4)" if idx in cdirect_keys else ("pass1(25+4+4=33!)" if idx in corner_pass1 else "graph(25+4=29)")
                    if best is None or src.startswith("cdirect") or (src.startswith("graph") and best.startswith("pass1")):
                        best = src
    p2_sources[best] += 1
print(f"  corner Pass-2 (24 misses) best neighbor source: {dict(p2_sources)}")

# 2b. qlate 29,352 misses: check mask==0 vs mask>0 and qlend!
H = [56, 63, 0, 7]
def qlate_mask(d, m):
    s = (8 if d < 32 else 48) + d % 8
    pm = 0
    for i in range(4):
        dig = (m // (5**i)) % 5
        if (H[i] ^ 8) != s and dig >= 2:
            pm |= (1 << i)
    return pm

ql_bad = set(qlr.bad)
ql_m0 = sum(1 for (d, m, u, v) in ql_bad if qlate_mask(d, m) == 0)
ql_nz = len(ql_bad) - ql_m0
print(f"  qlate bad={len(ql_bad)}: mask==0 -> {ql_m0}, mask>0 -> {ql_nz}")
ql_pass1 = {k for k in ql_bad if qlr.test(*k)}
ql_p1_m0 = sum(1 for (d, m, u, v) in ql_pass1 if qlate_mask(d, m) == 0)
ql_p1_nz = len(ql_pass1) - ql_p1_m0
print(f"  qlate qlr.py (+4 quiet plies)={len(ql_pass1)}: mask==0 -> {ql_p1_m0}, mask>0 -> {ql_p1_nz}")
# Check qlend (200 misses)
qproof_keys = {tuple(map(int, l.split()[:4])) for l in open("qproof")}
ql_left200 = ql_bad - ql_pass1 - qproof_keys
assert len(ql_left200) == 200
qlend_types = Counter()
for k in ql_left200:
    d, m, u, v = k
    b = qlr.build(*k)
    pm = qlate_mask(d, m)
    found_kind = None
    for a, x in qlend.retract(b):
        for g, y in qlend.retract(a):
            r_val = (625 if g.king(1) == 3 else 0)
            for j, h in enumerate([56, 63, 0, 7]):
                n = (2 if g.piece_type_at(h ^ 16) == 1 else 0) + int(g.piece_type_at(h ^ 1) == 4) + 2 * int(g.piece_type_at(h ^ 8) == 4)
                r_val += n * 5**j
            if (d, r_val, u, v) in ql_left200 or qlr.build(d, r_val, u, v).board_fen() != g.board_fen():
                continue
            yp = (g.piece_type_at(y.from_square) == c.PAWN)
            g2 = g.copy(); g2.push(y)
            for w, f in qlr.moves(g2):
                if not f.is_legal(x): continue
                xp = (f.piece_type_at(x.from_square) == c.PAWN)
                f.push(x); z = c.Move(w.to_square, w.from_square)
                if not f.is_legal(z): continue
                f.push(z)
                if f.turn == b.turn and f.board_fen() == b.board_fen():
                    # End clock after [y, w, x, z]: if xp -> 1; elif yp -> 3; else -> seed+4!
                    in_p1 = ((d, r_val, u, v) in ql_pass1)
                    in_qp = ((d, r_val, u, v) in qproof_keys)
                    found_kind = (pm == 0, xp, yp, in_p1, in_qp)
                    break
            if found_kind: break
        if found_kind: break
    qlend_types[found_kind] += 1
print(f"  qlend (200 misses) breakdown (mask==0, x_pawn, y_pawn, seed_in_pass1, seed_in_qproof):")
for k, v in sorted(qlend_types.items()):
    print(f"    {k}: {v}")

# 2c. Late Pass-2 (218 misses) & mask==0 check!
lr_bad = set(lr.bad)
lr_m0 = sum(1 for (p, d, m, u, v) in lr_bad if qlate_mask(d, m) == 0)
print(f"  late bad={len(lr_bad)}: mask==0 (NO PAWN RESET!) -> {lr_m0}, mask>0 -> {len(lr_bad) - lr_m0}")
os.chdir(orig_cwd)

print("\n=== 3. COMPILING & RUNNING late_audit.cpp (EXACT pmask==0 vs pmask>0) & front_audit.cpp ===")
# Write late_audit.cpp based on SA-6's late_depth.cpp, splitting pmask==0 vs pmask>0!
late_src = (T06 / "seed_depths/late_depth.cpp").read_text()
late_src = late_src.replace(
    "int gmax_t=0; long long gtot=0, gmiss=0;",
    "int gmax_t_pm0=0, gmax_t_pmnz=0; long long gtot=0, gtot_pm0=0, gmiss=0, gmiss_pm0=0;"
)
late_src = late_src.replace(
    "while(e){B v=bit(pop(e));if(!((u|v)&bit(h[j])))continue;gtot++;int dv=dist[key(m,1-side,u,v)];if(dv==255)gmiss++;else gmax_t=max(gmax_t,dv);}}}",
    "while(e){B v=bit(pop(e));if(!((u|v)&bit(h[j])))continue;gtot++;int pm=pmask(m);if(pm==0)gtot_pm0++;int dv=dist[key(m,1-side,u,v)];if(dv==255){gmiss++;if(pm==0)gmiss_pm0++;}else{if(pm==0)gmax_t_pm0=max(gmax_t_pm0,dv);else gmax_t_pmnz=max(gmax_t_pmnz,dv);}}}}"
)
late_src = late_src.replace(
    'cout<<"late DONE! tot="<<gtot<<" miss="<<gmiss<<" max_target_after_reset="<<gmax_t<<"\\n";',
    'cout<<"late_audit DONE! tot="<<gtot<<" tot_pm0="<<gtot_pm0<<" miss="<<gmiss<<" miss_pm0="<<gmiss_pm0<<" max_t_pm0(NO_RESET!)="<<gmax_t_pm0<<" max_t_pmnz(post_reset)="<<gmax_t_pmnz<<"\\n";'
)
(OUT / "late_audit.cpp").write_text(late_src)
subprocess.run(["g++", "-std=c++20", "-O3", f"-I{INC}", str(OUT / "late_audit.cpp"), "-o", str(OUT / "late_audit")], check=True)
# Feed extra seeds (formatted as: j d m u v)
extra_in = "".join(" ".join(l.split()[:5]) + "\n" for l in (P31_00 / "extra").read_text().splitlines() if l.strip())
r_late = subprocess.run([str(OUT / "late_audit")], input=extra_in, stdout=subprocess.PIPE, text=True, check=True)
print(" ", r_late.stdout.strip())

# Write front_audit.cpp tracking exact max depth of 1-ply fallback!
front_src = (T06 / "seed_depths/front_depth.cpp").read_text()
front_src = front_src.replace(
    "long long candidates=0,bad=0,impossible=0;",
    "long long candidates=0,bad=0,impossible=0,fallback_cnt=0; int max_fb_m0=0, max_fb_nz=0;"
)
front_src = front_src.replace(
    "while(h)if(seen[pos(m,0,id[other][pop(h)],v)]!=255)got=true;",
    "int best_fb=255; while(h){int qd=seen[pos(m,0,id[other][pop(h)],v)]; if(qd!=255){got=true; best_fb=min(best_fb,qd);}}"
)
front_src = front_src.replace(
    "else if(!got){bad++;cerr<<argv[1]<<\" \"<<loss<<\" \"<<raw[m]<<\" \"<<o.board(u)<<\" \"<<o.board(v)<<\"\\n\";}",
    "else if(!got){bad++;} else {fallback_cnt++; int fbd=best_fb+1; if(o.mask==0)max_fb_m0=max(max_fb_m0,fbd); else max_fb_nz=max(max_fb_nz,fbd);}"
)
# Oops: best_fb is inside while(z) scope! Fix scope cleanly:
front_src = (T06 / "seed_depths/front_depth.cpp").read_text()
front_src = front_src.replace(
    "long long candidates=0,bad=0,impossible=0;",
    "long long candidates=0,bad=0,impossible=0,fallback_cnt=0; int max_fb_m0=0, max_fb_nz=0;"
)
front_src = front_src.replace(
    "bool got=false,legal=false;",
    "bool got=false,legal=false; int best_fb=255;"
)
front_src = front_src.replace(
    "while(h)if(seen[pos(m,0,id[other][pop(h)],v)]!=255)got=true;",
    "while(h){int qd=seen[pos(m,0,id[other][pop(h)],v)]; if(qd!=255){got=true; best_fb=min(best_fb,qd);}}"
)
front_src = front_src.replace(
    'else if(!got){bad++;cerr<<argv[1]<<" "<<loss<<" "<<raw[m]<<" "<<o.board(u)<<" "<<o.board(v)<<"\\n";}',
    'else if(!got){bad++;} else {fallback_cnt++; int fbd=best_fb+1; if(o.mask==0)max_fb_m0=max(max_fb_m0,fbd); else max_fb_nz=max(max_fb_nz,fbd);}'
)
front_src = front_src.replace(
    'cout<<argv[1]<<" "<<loss<<" "<<M<<" "<<total<<" "<<candidates<<" "<<impossible<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;',
    'cout<<argv[1]<<" "<<loss<<" "<<max_d_m0<<" "<<max_d_nz<<" fb_cnt="<<fallback_cnt<<" max_fb_m0="<<max_fb_m0<<" max_fb_nz="<<max_fb_nz<<endl;'
)
(OUT / "front_audit.cpp").write_text(front_src)
subprocess.run(["g++", "-std=c++20", "-O3", f"-I{INC}", str(OUT / "front_audit.cpp"), "-o", str(OUT / "front_audit")], check=True)
# Run worst front cases (00 7, 00 16, 00 23, 02 16, 02 21, 02 23, 20 16, 20 23)
for tag, loss in [("00","0"),("00","7"),("00","16"),("00","23"),("01","23"),("02","16"),("02","21"),("02","23"),("20","16"),("20","23")]:
    rf = subprocess.run([str(OUT / "front_audit"), tag, loss], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print("  front_audit:", rf.stdout.strip())
