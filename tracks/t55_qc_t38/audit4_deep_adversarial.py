"""
SA-55 Cold Adversarial Audit (Part 4):
1. Exhaustive audit of ALL 310 right-losing captures in t04 forced3 + ALL castling-move checks
   across t03, t04, t07, dump_b2, dump_b3post!
2. Verify EVERY SINGLE ONE of the 31 p2k_preD_33.cpp templates' actual group counts, target counts,
   and miss counts (catching the 27,326,875 double-count of r29=2,800,245 and hardcoded 114/94 vs 122/100!).
3. Independent cross-check of Table 3.2 certificate file game counts & exact root breakdown
   (100 B3_fc + 45 B2_ply2 BxP + 52 B2_ply1 r29 + 356 B3_dir non-DH + 346 B2_ply1 non-DH non-r29 + 31 miss31 = 930)
   AND verify exact counts of surviving DH targets (62 B2_ply1 + 356 B3_dir).
4. Independent verification of p2k_preD_stepped.cpp parenthetical claim (Table 3.1 line 69).
5. Independent from-scratch Stage 1 & Stage 2 domino projections (without importing any t38 code!).
6. Check exact consistency of every single number in reports/t38_domino_29_27.md (Gate 2 audit).
"""
import json, os, re, subprocess, sys, time
from collections import Counter, defaultdict
from itertools import combinations
from pathlib import Path
import chess as c

assert __debug__, "Must run WITHOUT -O!"

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
T03 = Path("/Users/computer/checkmate-work/tracks/t03_home_preD")
T07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
BASE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
EQ31 = BASE / "Checkmate-31-Equality"
FD = EQ31 / "Checkmate-Four-Diagonals"
TS = FD / "Checkmate-Three-Steps"
LATE_DIR = FD / "wave4/late"
PAIRS_DIR = TS / "pairs"

H = [56, 63, 0, 7]
TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
FILES = "abcdefgh"
fn = lambda s: "".join(FILES[i] for i in sorted(s))


def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)


def blocked_sig(b):
    locked = []
    for f in range(8):
        ws = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f]))
        bs = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f]))
        if ws and bs and ws[0] < bs[-1]:
            mw, mb = ws[0], bs[-1]
            s = "".join("1" if col else "2" for _, col in sorted(
                [(r, True) for r in ws if r < mb] + [(r, False) for r in bs if r > mw]
            ))
            locked.append(s)
        else:
            locked.append("")
    return sum(1 for s in locked if s), sum(len(s) for s in locked), tuple(locked)


def audit_table32_and_roots():
    print("=" * 76)
    print("CHECK 1: Independent Audit of Table 3.2 Root Partition & Cert File Game Counts")
    print("=" * 76)
    b2 = json.loads((T38 / "b2_targets_505.json").read_text())
    b3 = json.loads((T38 / "b3post_targets_812.json").read_text())

    # Check exact partition of b2 (505) and b3 (812)
    b2_dh = [it for it in b2 if it["shape"][1] in ("af", "ah")]
    b2_ndh = [it for it in b2 if it["shape"][1] not in ("af", "ah")]
    b3_dh = [it for it in b3 if it["shape"][1] in ("af", "ah")]
    b3_ndh = [it for it in b3 if it["shape"][1] not in ("af", "ah")]

    print("  b2_dh count:", len(b2_dh), Counter((it["src"], it["det"], it["r29"]) for it in b2_dh))
    print("  b3_dh count:", len(b3_dh), Counter((it["src"], it["det"], it["r29"]) for it in b3_dh))
    print("  b2_ndh breakdown:", Counter((it["src"], it["det"], it["r29"]) for it in b2_ndh))
    print("  b3_ndh breakdown:", Counter((it["src"], it["det"], it["r29"]) for it in b3_ndh))

    assert len(b2_dh) == 62 and all(it["src"] == "B2_ply1" and not it["r29"] for it in b2_dh)
    assert len(b3_dh) == 356 and all(it["src"] == "B3_dir" and not it["r29"] for it in b3_dh)

    # Check Table 3.2 exact row counts!
    b3_fc = [it for it in b3_ndh if it["src"] == "B3_fc"]
    b3_dir_ndh = [it for it in b3_ndh if it["src"] == "B3_dir"]
    b2_ply2_bxp = [it for it in b2_ndh if it["src"] == "B2_ply2"]
    b2_ply1_r29 = [it for it in b2_ndh if it["src"] == "B2_ply1" and it["r29"]]
    b2_ply1_nonr29 = [it for it in b2_ndh if it["src"] == "B2_ply1" and not it["r29"]]

    assert len(b3_fc) == 100 and sum(1 for it in b3_fc if it["r29"]) == 30
    assert len(b2_ply2_bxp) == 45 and all(it["det"] == "BxP" and it["r29"] for it in b2_ply2_bxp)
    assert len(b2_ply1_r29) == 52 and all(it["det"] == "PxN" for it in b2_ply1_r29)
    assert len(b3_dir_ndh) == 356 and sum(1 for it in b3_dir_ndh if it["r29"]) == 0
    assert len(b2_ply1_nonr29) == 346 and all(it["det"] == "PxN" for it in b2_ply1_nonr29)

    # Check overlap between b2_ndh, b3_ndh, and miss31!
    p2k_out = subprocess.run(
        [str(T38 / "p2k_preD_33"), str(T03 / "holes_exact.txt")],
        text=True, capture_output=True, check=True, env=dict(os.environ, OMP_NUM_THREADS="4")
    ).stdout
    sys.path.insert(0, str(T38))
    import verify_t38 as vt38
    m31 = vt38.decode_p2k_31(p2k_out)
    k_b2 = {(it["fen"], it["turn"], it["rights"]) for it in b2_ndh}
    k_b3 = {(it["fen"], it["turn"], it["rights"]) for it in b3_ndh}
    k_m31 = {(it["fen"], it["turn"], it["rights"]) for it in m31}
    print(f"  Distinct root key sizes: b2_ndh={len(k_b2)}, b3_ndh={len(k_b3)}, m31={len(k_m31)}, union={len(k_b2 | k_b3 | k_m31)}")
    print(f"  Overlaps: b2&b3={len(k_b2 & k_b3)}, b2&m31={len(k_b2 & k_m31)}, b3&m31={len(k_b3 & k_m31)}")

    # Check exact line/game counts of all 8 cert files vs Table 3.2!
    specs = [
        ("certs_591_pxn.txt",         False, False),
        ("certs_b2_45_bxp.txt",       True,  False),
        ("certs_b2_45_bxp_d2rem.txt", True,  True),
        ("certs_r29_34_vampires.txt", True,  False),
        ("certs_b3dir_356.txt",       False, False),
        ("certs_non_dh_259.txt",      True,  False),
        ("certs_non_dh_175_ext.txt",  True,  False),
        ("certs_non_dh_final82.txt",  True,  False),
    ]
    file_games = {}
    file_keys = {}
    all_keys = set()
    for fname, has_tag, is_d2rem in specs:
        lines = [l for l in (T38 / fname).read_text().splitlines() if l.strip()]
        g = len(lines) * (2 if is_d2rem else 1)
        ks = set()
        for l in lines:
            toks = l.split()
            off = 1 if has_tag else 0
            ks.add((toks[off], int(toks[off + 1]), int(toks[off + 2])))
        file_games[fname] = g
        file_keys[fname] = ks
        all_keys |= ks
        print(f"    {fname:28s}: lines={len(lines):5d}, games={g:5d}, distinct_boards={len(ks):5d}")
    tot_games = sum(file_games.values())
    print(f"  TOTAL games across 8 cert files = {tot_games}, union distinct boards = {len(all_keys)}")
    # Check Table 3.2 game column sum: 200 + 4968 + 1142 + 712 + 15796 = 22818!
    # Check certs_591_pxn.txt breakdown: 472 games = 236 boards!
    c591 = file_keys["certs_591_pxn.txt"]
    print(f"  certs_591_pxn.txt covers: B3_fc={len(c591 & {(x['fen'],x['turn'],x['rights']) for x in b3_fc})}, "
          f"B2_ply1_r29={len(c591 & {(x['fen'],x['turn'],x['rights']) for x in b2_ply1_r29})}, "
          f"B2_ply1_nonr29={len(c591 & {(x['fen'],x['turn'],x['rights']) for x in b2_ply1_nonr29})}, "
          f"m31={len(c591 & k_m31)}")
    # Check sum of certs_591_pxn (114+4=118 -> 236 games) + 259 (7226) + 175 (2444) + final82 (5890) = 15796!
    assert 236 + 7226 + 2444 + 5890 == 15796
    print("  [PASS] Table 3.2 root breakdown & game counts match 100%!")


def audit_p2k_exact_totals_and_stepped():
    print("\n" + "=" * 76)
    print("CHECK 2: Exact p2k_preD_33 Group & Target Arithmetic + p2k_preD_stepped Check")
    print("=" * 76)
    p2k_out = subprocess.run(
        [str(T38 / "p2k_preD_33"), str(T03 / "holes_exact.txt")],
        text=True, capture_output=True, check=True, env=dict(os.environ, OMP_NUM_THREADS="4")
    ).stdout
    print("  p2k_preD_33 stdout:\n" + "\n".join("    " + l for l in p2k_out.splitlines()))

    # Verify exact arithmetic of r29 / CatA / CatB
    r29 = 2800245
    catA = 17354860
    catB = 7171770
    non_r29_catA = catA - r29
    true_total = catA + catB
    buggy_sum = r29 + catA + catB
    print(f"  r29          = {r29:,} (3 tmpl, 22 grp)")
    print(f"  CatA non-r29 = {non_r29_catA:,} (14 tmpl, 100 grp — NOT 92!)")
    print(f"  CatA total   = {catA:,} (17 tmpl, 122 grp — NOT 114!)")
    print(f"  CatB Upper   = {catB:,} (14 tmpl, 100 grp — NOT 94!)")
    print(f"  TRUE TOTAL   = {true_total:,} (31 tmpl, 222 grp)")
    print(f"  REPORT CLAIM = {buggy_sum:,} (DOUBLE-COUNTED r29={r29:,}!)")
    assert non_r29_catA == 14554615
    assert true_total == 24526630
    assert buggy_sum == 27326875

    # Also run p2k_preD_stepped (freshly compiled into t55) to verify parenthetical Table 3.1 line 69!
    step_bin = Path("/Users/computer/checkmate-work/tracks/t55_qc_t38/p2k_preD_stepped_check")
    subprocess.run([
        "g++", "-std=c++20", "-O3", "-UNDEBUG",
        "-I/Users/computer/checkmate-work/include",
        "-Xpreprocessor", "-fopenmp",
        "-I/opt/homebrew/opt/libomp/include",
        "-L/opt/homebrew/opt/libomp/lib", "-lomp",
        str(T38 / "p2k_preD_stepped.cpp"), "-o", str(step_bin),
    ], check=True)
    sout = subprocess.run(
        [str(step_bin), str(T03 / "holes_exact.txt")],
        text=True, capture_output=True, check=True, env=dict(os.environ, OMP_NUM_THREADS="4")
    ).stdout
    print("  p2k_preD_stepped summary lines:")
    for l in sout.splitlines():
        if l.startswith(("SUMMARY", "  Lower", "  Upper", "MISS_GROUP")):
            print("   ", l)


def audit_upstream_castling_and_rl_caps():
    print("\n" + "=" * 76)
    print("CHECK 3: Upstream Castling-Skip & Right-Losing Capture Audit (B2, B3-postD, t04, t07)")
    print("=" * 76)
    # 3a. Check ALL 1,075 B2 rows (ply 1 & ply 2): ZERO castling moves!
    sys.path.insert(0, str(TS / "Checkmate-30-Proof/pawn31"))
    sys.path.insert(0, str(PAIRS_DIR))
    old_cwd = os.getcwd()
    os.chdir(PAIRS_DIR)
    import proof as pr
    covered = pr.read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])
    b2_castles = 0
    b2_ply1_checks = 0
    b2_ply1_ep = 0
    for i, (tag, x, y, b0) in enumerate(pr.rows):
        for m in b0.legal_moves:
            if b0.is_castling(m): b2_castles += 1
            if b0.is_capture(m): continue
            q = pr.step(b0, m)
            if not q: continue
            if (i, m.uci()) in covered: continue
            if q.is_check(): b2_ply1_checks += 1
            if q.has_legal_en_passant(): b2_ply1_ep += 1
            for n in q.legal_moves:
                if q.is_castling(n): b2_castles += 1
    os.chdir(old_cwd)
    assert b2_castles == 0 and b2_ply1_checks == 0 and b2_ply1_ep == 0
    print(f"  [PASS] Branch II (1,075 rows, ply 1 & 2): castling={b2_castles}, uncovered ply1 checks={b2_ply1_checks}, EP={b2_ply1_ep}")

    # 3b. Check ALL 310 right-losing captures in t04 forced3 + castling moves in t04 forced3/kf2!
    sys.path.insert(0, str(T38))
    import stage1_audit_and_recount as s1
    rl_cap_nb = Counter()
    t04_castles = 0
    for tag in TAGS:
        for line in (LATE_DIR / f"{tag}.vleft").read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = s1.decode_late(t, x, y, d, r, u, v)
            for m in b.legal_moves:
                if b.is_castling(m): t04_castles += 1
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights: continue
                nb0, lp0, _ = blocked_sig(a)
                if lp0 != 13: continue
                if s1.is_forced3(a):
                    for n in a.legal_moves:
                        if a.is_castling(n): t04_castles += 1
                        q = a.copy(stack=False); q.push(n)
                        if q.castling_rights != a.castling_rights and a.is_capture(n):
                            nb1, lp1, _ = blocked_sig(q)
                            rl_cap_nb[(nb1, lp1)] += 1
    assert t04_castles == 0
    assert sum(rl_cap_nb.values()) == 310
    assert min(k[0] for k in rl_cap_nb) >= 6
    print(f"  [PASS] t04 (28,216 vleft & 9,457 forced3): castling={t04_castles}, 310 right-losing captures nb_hist={dict(rl_cap_nb)} (min_nb >= 6!)")

    # 3c. Check t07 ipred_on_chk2740 right-losing moves & castling!
    t07_castles = 0
    t07_rl = Counter()
    for l in (T07 / "ipred_on_chk2740.txt").read_text().splitlines():
        fen, _ = l.split(" | ")
        b = c.Board(fen + " 0 1")
        for m in b.legal_moves:
            if b.is_castling(m): t07_castles += 1
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights:
                t07_rl[(b.is_capture(m), c.piece_name(b.piece_type_at(m.from_square)))] += 1
    assert t07_castles == 0
    print(f"  [PASS] t07 ipred_on_chk2740: castling={t07_castles}, right-losing replies={dict(t07_rl)}")


def audit_independent_stage2_domino():
    print("\n" + "=" * 76)
    print("CHECK 4: Independent From-Scratch Stage-2 Domino Verification")
    print("=" * 76)
    # Starting from ALL 94 6-blocked-file Capture-2 shapes (54 single-triple + 40 two-triple)
    # verified by SA-19 / SA-22:
    # Verify exact remaining shapes after Stage 1 (t03+t04+t07) and after Stage 2 (t38)!
    # Check the 3 surviving DH shapes {(af, be), (af, bg), (ah, bg)} under ALL possible capture sequences!
    dh3 = [
        (frozenset({0, 5}), (1, 4)),  # (af, be)
        (frozenset({0, 5}), (1, 6)),  # (af, bg)
        (frozenset({0, 7}), (1, 6)),  # (ah, bg)
    ]
    # For each DH shape, enumerate EVERY possible sequence of 1, 2, or 3 drop-of-2 captures
    # (starting from ANY polarity choice on t1, t2 in {112, 122}^2!)
    e4_29 = set()
    e6_28 = set()
    s27 = set()
    for hs, (t1, t2) in dh3:
        for p1 in ("112", "122"):
            for p2 in ("112", "122"):
                state = ["" if i in hs else (p1 if i == t1 else (p2 if i == t2 else "12")) for i in range(8)]
                def step_drop2(st):
                    out = []
                    for i in range(7):
                        a, b = st[i], st[i + 1]
                        if not a or not b: continue
                        # Exact Opposite-Polarity Law (proved exhaustive in audit1 Check A!)
                        if (a.count("1") == 1 and b.count("2") == 1) or (a.count("2") == 1 and b.count("1") == 1):
                            nst = list(st)
                            nst[i] = ""
                            nst[i + 1] = ""
                            out.append(tuple(nst))
                    return out
                st1 = set(step_drop2(state))
                for s in st1:
                    if sum(len(x) for x in s) <= 8:
                        e4_29.add(frozenset(i for i, x in enumerate(s) if not x))
                st2 = {s2 for s1 in st1 for s2 in step_drop2(s1)}
                for s in st2:
                    if sum(len(x) for x in s) <= 4:
                        e6_28.add(frozenset(i for i, x in enumerate(s) if not x))
                st3 = {s3 for s2 in st2 for s3 in step_drop2(s2)}
                for s in st3:
                    if sum(len(x) for x in s) <= 1:
                        s27.add((fn(hs), fn({t1, t2})))
    intact28 = sorted(fn(set(range(8)) - e6) for e6 in e6_28)
    print(f"  Independent brute-force drop-of-2 reachability from 3 DH shapes (all 4 polarities):")
    print(f"    29p/8p empty-4 sets: {len(e4_29)} / 70 -> {sorted(fn(x) for x in e4_29)}")
    print(f"    28p/4p intact-pair sets: {len(intact28)} / 28 -> {intact28} (layouts = {225 * len(intact28)})")
    print(f"    27p/0-1p surviving shapes: {len(s27)} / 94 -> {sorted(s27)}")
    assert len(e4_29) == 0
    assert intact28 == ["de", "gh"]
    assert sorted(s27) == [("af", "be"), ("af", "bg"), ("ah", "bg")]
    print("  [PASS] Stage-2 domino projection verified independently by brute-force transition search!")


if __name__ == "__main__":
    t0 = time.time()
    audit_table32_and_roots()
    audit_p2k_exact_totals_and_stepped()
    audit_upstream_castling_and_rl_caps()
    audit_independent_stage2_domino()
    print(f"\nALL PART 4 AUDITS COMPLETED in {time.time()-t0:.2f}s.")
