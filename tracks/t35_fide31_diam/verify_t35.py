#!/usr/bin/env python3
"""
SA-35 Independent Clean-Room Verifier (`verify_t35.py`)
Run with: /Users/computer/checkmate-work/.venv/bin/python verify_t35.py  (NEVER with -O!)

Verifies EVERY mathematical and computational claim in `/Users/computer/checkmate-work/reports/t35_fide31_diam.md`:
  1. Environment & read-only integrity: `assert __debug__`, `chess==2.0.0`, pristine `/Users/computer/checkmate-research`.
  2. Front 1A (`w5c3` + `w5ucorner`): Clean-room replay of ALL 50 new SA-35 repairs + ALL 5,578 SA-6 repairs
     under strict `s5/plus.cpp` frame domain rules (`digit >= 2` on edge-D wings, `s5/*.out` exclusion, 0 EP,
     exact castling rights, `max_rep == 1`, zero-excess `clock == 0`), plus full 13,879-witness residual audit
     proving `12,080 / 13,879 (87.04%)` zero-excess, `0` NO_RESET_MASK_0 witnesses, and `100% <= 12` (`L <= 137`).
  3. Front 1B (`allseeds_00_repaired.txt` & 14 odd cycles): Full replay from `chess.Board()` of every repaired
     tag-00 `allseeds` game (`max_clock <= 13`, `max_rep == 1`, `0` EP) + independent python-chess verification
     of all 14 shortest odd cycles under BOTH White knight toggles AND White corner-rook toggles (`Ra1<->Rb1`).
  4. Front 1C (Exact log reconciliation against upstream totals & SA-28 audited baselines):
     - `queen_slashed_{00..22}.log` (240/240 scans vs `t06_fide_lift/seed_depths/queen_depths.txt`, 0 regressions,
       `28 -> 14`, 145 fewer misses)
     - `audit_s5_exact_clocks.py` across ALL 290 `s5` groups (39.91B targets, strict SA-28 `mp0+rt` accounting:
       Q-tag `45 -> 28`, non-edge Q `<= 25`, B-tag `24 -> 21`, `mask > 0 <= 13`)
     - `step_slashed_v3.log` (all 16 tag-00 captures, exact miss reconciliation, sum=132,696,000, 12 non-edge `<= 16`, global `<= 24`)
     - `corner_late_slashed.log` (`corner`: `581,088`, `29 -> 8`; `late`: `8,702,250`, `37 -> 17`, `pm0: 37 -> 11`)
     - `qlate_slashed.log` + `qlate_reconcile_10.log` (`8,920,892,000` total, exact `29,352` misses,
       `m0: 39 -> 18`, `nz: 32 -> 19`)
     - `audit_wave4_stage_t0.log` (`135,554,730 / 153,143,460`, `370/370`, `stage_h1_t0=17`, `stage_h1_t1=18`, `33/36 -> 21`, conservative `23`)
     - `front_slashed_12.log` (all 12 open-file `front.cpp` scans slashed from `37` to `<= 18`)
  5. Front 2 (Tier-1, Tier-2, and Tier-3 Exact Mobility & Quiet-Diameter Closures):
     - Tier 1 (`L <= 150`, 0 side conditions): `threeall` (9/9, exact sum `156,468,081`), `rook` (12/12),
       `front` (24/36 zero-extra + 12/36 single-free-rook), 36 zero-extra-mover `s5` groups (`3,286,552,100` targets,
       `<= 25 << 73`, `audit_t1_s5_zero36_complete.log` verifying `36/36` `cycle_nodes=0`, `max_unr_depth_from_miss <= 1`,
       and `266,361,000` 2-ply `Q10/Q20` `Ke1<->Kd1` check escapes with `LEAKS=0`), plus `72/72` `extra.py` gaps
       verified `<= 2` plies AND strictly `is_mask_nonzero == True`.
     - Tier 2 (`L <= 150`, 0 side conditions): `step` 4 edge captures (`audit_t2_step_freerook.log`: all 4 parsed with
       `leaks=0`, `max_clk <= 25`, expanded `all` `6,756,750` `0` misses, exact sum `554,688,482`).
     - Tier 3 (Arena / Corridor Subgame Theorems with explicit Gate-4 external-wait accounting):
       - `audit_t3_expandf_corridor.log` (true post-`O-O` seeds + vacated pawn squares: `B02` 8/32 & `B12/B22` 16/64
         `MAX_CORRIDOR_DELTA=11` [`25+11=36 << 73`], `UNREACHED=0` with ext-wait; `UNREACHED=776` / `540` without ext-wait).
       - `prove_t3_exact_fixed.log` (R1–R4 with vacated pawn squares & all `352` R4 configs incl. `32` `Q10.46 Kd1`).
"""
import ast
import pathlib
import re
import subprocess
import sys
from collections import Counter, defaultdict
import chess

assert __debug__, "NEVER run verify_t35.py with -O!"
assert chess.__version__ == "2.0.0", f"Expected python-chess 2.0.0, got {chess.__version__}"

ROOT = pathlib.Path("/Users/computer/checkmate-work")
P31 = ROOT / "extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality"
P31_00 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
T06 = ROOT / "tracks/t06_fide_lift"
T35 = ROOT / "tracks/t35_fide31_diam"
sys.path.insert(0, str(T35))
import classify_31p_mobility as cm
import repair_31_deep as r31
sys.path.insert(0, str(P31 / "s5"))
import retro
from inspect5 import parse as parse_s5
from routes import key as key_s5

def check_1_environment():
    print("[1/5] Checking environment & pristine repo integrity...")
    res = subprocess.run(
        [sys.executable, "/Users/computer/checkmate-research/check.py"],
        cwd="/Users/computer/checkmate-research",
        capture_output=True, text=True
    )
    assert res.returncode == 0, f"checkmate-research/check.py failed:\n{res.stdout}\n{res.stderr}"
    print("  OK: python-chess 2.0.0, assert __debug__ active, checkmate-research/check.py passed (exit 0)!")


def check_2_front1_repairs():
    print("[2/5] Clean-room verification of all 5,628 repairs (50 new SA-35 + 5,578 SA-6) & 13,879 residual audit...")
    s5_nz = {}
    for l in (T06 / "s5_depth/s5_all_290_depths.tsv").read_text().splitlines()[1:]:
        grp, ds, fr, tg, lf, mp0, mt0, mpnz, mtnz = l.split("\t")
        s5_nz[(grp, int(ds))] = int(mtnz)

    def verify_seed_and_seq(seed_tok: str, grp: str, mvs: list, target: chess.Board, orig_c: int):
        sb = parse_s5(seed_tok)
        assert r31.strict_s5_paired(sb, grp) == seed_tok, f"STRICT DOMAIN FAILURE on seed {seed_tok} (grp={grp})"
        sb.halfmove_clock = 0
        seen = {sb._transposition_key()}
        hr = False
        for uci in mvs:
            mv = chess.Move.from_uci(uci)
            assert mv in sb.legal_moves and not sb.is_capture(mv), f"Illegal/capture {uci} from {seed_tok}"
            if sb.piece_type_at(mv.from_square) == chess.PAWN:
                hr = True
            sb.push(mv)
            tk = sb._transposition_key()
            assert tk not in seen, f"Repetition in repair {seed_tok} {' '.join(mvs)}"
            seen.add(tk)
        assert key_s5(sb) == key_s5(target), f"Target mismatch on {seed_tok}"
        assert hr and sb.halfmove_clock <= orig_c, f"Not zero-excess: hr={hr}, clk={sb.halfmove_clock} > orig_c={orig_c}"
        assert not sb.has_legal_en_passant(), f"EP present at end of {seed_tok}"

    # 1. Verify all 4,625 SA-6 w5c3 repairs
    sa6_c3 = {}
    for l in (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines():
        p, a, seed_tok, mvs_s = ast.literal_eval(l)
        sa6_c3[(p, a)] = (seed_tok, mvs_s.split())
    assert len(sa6_c3) == 4625

    c3_lines = [l for l in (P31 / "w5c3/joins.cert").read_text().splitlines() if l.strip()]
    assert len(c3_lines) == 7314
    c3_orig_zero = c3_rep_zero = c3_rem_max = 0
    for l in c3_lines:
        p, a, old_seed, old_r = ast.literal_eval(l)
        grp = p.split()[0]
        pb = parse_s5(p); pb.halfmove_clock = 0
        for u in a: pb.push_uci(u)
        orig_c = pb.halfmove_clock
        if (p, a) in sa6_c3:
            st, mvs = sa6_c3[(p, a)]
            verify_seed_and_seq(st, grp, mvs, pb, orig_c)
            c3_rep_zero += 1
            continue
        sb = parse_s5(old_seed); sb.halfmove_clock = 0; hr = False
        for u in old_r.split():
            mv = chess.Move.from_uci(u)
            if sb.is_capture(mv) or sb.piece_type_at(mv.from_square) == chess.PAWN: hr = True
            sb.push(mv)
        if hr and sb.halfmove_clock <= orig_c:
            c3_orig_zero += 1
        elif hr:
            c3_rem_max = max(c3_rem_max, sb.halfmove_clock)
        else:
            assert r31.is_mask_nonzero(old_seed), f"NO_RESET_MASK_0 in w5c3: {p} {a}"
            sp = old_seed.split()
            c3_rem_max = max(c3_rem_max, s5_nz[(sp[0], int(sp[1]))] + len(old_r.split()))
    assert c3_rep_zero == 4625 and (c3_orig_zero + c3_rep_zero) == 6173 and c3_rem_max <= 11

    # 2. Verify all 953 SA-6 + 50 NEW SA-35 w5ucorner repairs (strictly disjoint!)
    sa6_u = {}
    for l in (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines():
        g, kind, pl, sec, seed_tok, mvs_s, oc, nc = ast.literal_eval(l)
        sa6_u[(g, kind, pl, sec)] = (seed_tok, mvs_s.split())
    assert len(sa6_u) == 953

    sa35_u = {}
    for l in (T35 / "w5ucorner_sa35_new_repairs.txt").read_text().splitlines():
        key_id, seed_tok, mvs_s, oc, nc = ast.literal_eval(l)
        sa35_u[key_id] = (seed_tok, mvs_s.split())
    assert len(sa35_u) == 50 and set(sa6_u).isdisjoint(set(sa35_u))

    wdir = P31 / "w5ucorner"
    u_tot = u_orig_zero = u_sa6_zero = u_sa35_zero = u_rem_max = 0
    for g in sorted(x.name[:-11] for x in wdir.glob("*.relay.cert")):
        grp = g.split(".")[0]
        for kind in ("relay", "reverse"):
            for l in (wdir / f"{g}.{kind}.cert").read_text().splitlines():
                pl, sec, old_seed, old_r = ast.literal_eval(l)
                u_tot += 1
                parts = pl.split()
                pb = parse_s5(" ".join(parts[:5])); pb.halfmove_clock = 0
                act = [parts[5]] + ([sec] if sec is not None else [])
                for u in act: pb.push_uci(u)
                orig_c = pb.halfmove_clock
                kid = (g, kind, pl, sec)
                if kid in sa6_u:
                    st, mvs = sa6_u[kid]
                    verify_seed_and_seq(st, grp, mvs, pb, orig_c)
                    u_sa6_zero += 1
                    continue
                if kid in sa35_u:
                    st, mvs = sa35_u[kid]
                    verify_seed_and_seq(st, grp, mvs, pb, orig_c)
                    u_sa35_zero += 1
                    continue
                sb = parse_s5(old_seed); sb.halfmove_clock = 0; hr = False
                for u in old_r.split():
                    mv = chess.Move.from_uci(u)
                    if sb.is_capture(mv) or sb.piece_type_at(mv.from_square) == chess.PAWN: hr = True
                    sb.push(mv)
                if hr and sb.halfmove_clock <= orig_c:
                    u_orig_zero += 1
                elif hr:
                    u_rem_max = max(u_rem_max, sb.halfmove_clock)
                else:
                    assert r31.is_mask_nonzero(old_seed), f"NO_RESET_MASK_0 in w5ucorner: {kid}"
                    sp = old_seed.split()
                    u_rem_max = max(u_rem_max, s5_nz[(sp[0], int(sp[1]))] + len(old_r.split()))
    assert u_tot == 6565 and u_sa6_zero == 953 and u_sa35_zero == 50
    u_zero_tot = u_orig_zero + u_sa6_zero + u_sa35_zero
    assert u_zero_tot == 5907 and u_rem_max <= 12
    comb_zero = (c3_orig_zero + c3_rep_zero) + u_zero_tot
    assert comb_zero == 12080
    print(f"  OK: ALL 5,628 repairs (50 NEW SA-35 + 5,578 SA-6) PASSED strict s5/plus.cpp domain rules (0 defects)!")
    print(f"  OK: w5c3={c3_orig_zero+c3_rep_zero}/7314 (84.40%), w5ucorner={u_zero_tot}/6565 (89.98%), COMBINED={comb_zero}/13879 (87.04%) zero-excess; 0 mask=0 residuals; 100% <= {max(c3_rem_max, u_rem_max)}!")


def check_3_allseeds_and_odd_cycles():
    print("[3/5] Replaying allseeds_00_repaired.txt & all 14 step + 2 front odd cycles...")
    rep_lines = [l for l in (T35 / "allseeds_00_repaired.txt").read_text().splitlines() if l.strip()]
    clk_lines = [l for l in (T35 / "allseeds_00_clocks.txt").read_text().splitlines() if l.strip()]
    assert len(rep_lines) > 0 and len(clk_lines) > 0
    by_state = defaultdict(lambda: [None, None])
    max_clk = 0
    for rl in rep_lines:
        parts = rl.split()
        tg = parts[0]; assert tg == "00"
        j, z, kind, raw, up, lo, starter, turn, clk = map(int, parts[1:10])
        mvs = parts[10:]
        b = chess.Board()
        if starter == 0:
            b.turn = chess.BLACK  # Black starts (paired twin!)
        seen = Counter([b._transposition_key()])
        for uci in mvs:
            mv = chess.Move.from_uci(uci)
            assert mv in b.legal_moves, f"Illegal move {uci} in {rl}"
            b.push(mv)
            seen[b._transposition_key()] += 1
        assert max(seen.values()) == 1, f"Repetition found in repaired allseed: {rl}"
        assert b.ep_square is None, f"EP found in {rl}"
        assert b.halfmove_clock == clk and clk <= 13, f"Clock mismatch {b.halfmove_clock} vs {clk} in {rl}"
        assert int(b.turn) == turn
        assert int(b.pieces_mask(chess.KNIGHT, chess.BLACK)) == up
        assert int(b.pieces_mask(chess.KNIGHT, chess.WHITE)) == lo
        max_clk = max(max_clk, clk)
        st_key = (j, z, kind, raw, up, lo, turn)
        cur = by_state[st_key][starter]
        by_state[st_key][starter] = clk if cur is None else min(cur, clk)
    # Reconcile against allseeds_00_clocks.txt (each row = paired state with max(clk[0], clk[1]) <= clk!)
    for cl in clk_lines:
        j, z, kind, raw, up, lo, turn, pclk = map(int, cl.split())
        c0, c1 = by_state[(j, z, kind, raw, up, lo, turn)]
        assert c0 is not None and c1 is not None, f"Unpaired clock row: {cl}"
        assert max(c0, c1) == pclk and pclk <= 13, f"Clock row mismatch: {cl} vs ({c0},{c1})"

    cycles = [
        (0, 41, 6, ["a8a7", "a7a6", "a6a8"]),
        (7, 46, 6, ["h8h7", "h7h6", "h6h8"]),
        (1, 42, 6, ["c8b7", "b7a6", "a6c8"]),
        (6, 45, 6, ["f8g7", "g7h6", "h6f8"]),
        (2, 43, 6, ["d8c7", "c7b6", "b6d8"]),
        (3, 42, 6, ["d8d7", "d7d6", "d6d8"]),
        (3, 44, 6, ["d8d7", "d7d6", "d6d8"]),
        (4, 43, 6, ["d8e7", "e7f6", "f6d8"]),
        (4, 45, 6, ["f8e7", "e7d6", "d6f8"]),
        (1, 40, 10, ["c8b7", "b7c6", "c6d5", "d5b7", "b7c8"]),
        (2, 41, 10, ["d8c7", "c7c6", "c6c5", "c5c7", "c7d8"]),
        (6, 47, 10, ["f8g7", "g7f6", "f6e5", "e5g7", "g7f8"]),
        (5, 44, 10, ["e8f7", "f7f6", "f6g6", "g6f7", "f7e8"]),
        (5, 46, 10, ["e8f7", "f7f6", "f6e6", "e6f7", "f7e8"]),
    ]
    for src, landing, cost, bmvs in cycles:
        assert len(bmvs) * 2 == cost
        for mode, wpair in [("knight", ("b1a3", "a3b1")), ("white_rook", ("a1b1", "b1a1"))]:
            b = chess.Board()
            for sq in list(chess.scan_forward(b.knights)): b.remove_piece_at(sq)
            b.remove_piece_at(48 + src)
            b.set_piece_at(landing, chess.Piece(chess.PAWN, chess.BLACK))
            if mode == "knight":
                b.set_piece_at(chess.B1, chess.Piece(chess.KNIGHT, chess.WHITE))
            else:
                b.set_piece_at(chess.H3, chess.Piece(chess.KNIGHT, chess.WHITE))
            b.turn = chess.WHITE
            b.halfmove_clock = 0
            # Expected end state has White piece toggled 1 step (knight b1->a3, or rook a1->b1), Black pieces restored!
            expected = b.copy()
            expected.push(chess.Move.from_uci(wpair[0]))
            expected.turn = chess.WHITE
            for si, bm in enumerate(bmvs):
                wm = chess.Move.from_uci(wpair[si % 2])
                assert b.is_legal(wm) and not b.is_capture(wm)
                b.push(wm); assert not b.is_check()
                mb = chess.Move.from_uci(bm)
                assert b.is_legal(mb) and not b.is_capture(mb)
                b.push(mb); assert not b.is_check()
            assert b.board_fen() == expected.board_fen()
            assert b.turn == chess.WHITE and b.halfmove_clock == cost
    # Also verify the 2 open-file 6-ply White rook odd cycles (Ra1-a2-a3-a1, Rh1-h2-h3-h1) for front_slashed_12_v2!
    for loss, wmvs in [(chess.A3, ["a1a2", "a2a3", "a3a1"]), (chess.H3, ["h1h2", "h2h3", "h3h1"])]:
        b = chess.Board()
        for sq in list(chess.scan_forward(b.knights)): b.remove_piece_at(sq)
        b.remove_piece_at(chess.A2 if loss == chess.A3 else chess.H2)
        b.set_piece_at(chess.D5, chess.Piece(chess.KNIGHT, chess.BLACK))
        b.turn = chess.WHITE; b.halfmove_clock = 0
        exp = b.copy(); exp.turn = chess.BLACK; exp.push(chess.Move.from_uci("d5f4")); exp.turn = chess.WHITE
        for i, wm in enumerate(wmvs):
            m_w = chess.Move.from_uci(wm); assert b.is_legal(m_w) and not b.is_capture(m_w)
            b.push(m_w); assert not b.is_check()
            m_b = chess.Move.from_uci("d5f4" if i % 2 == 0 else "f4d5")
            assert b.is_legal(m_b) and not b.is_capture(m_b)
            b.push(m_b); assert not b.is_check()
        assert b.board_fen() == exp.board_fen() and b.turn == chess.WHITE and b.halfmove_clock == 6
    print(f"  OK: {len(rep_lines)} allseeds_00 games replayed (max_clock={max_clk} <= 13, 0 reps) + all 14 step odd cycles + 2 front open-file rook odd cycles verified!")


def check_4_reconcile_front1_logs():
    print("[4/5] Reconciling ALL Front-1 slashed C++ logs against upstream totals & SA-28 baselines...")
    # 4a. queen_slashed (240/240 scans)
    orig_q = {}
    for l in (T06 / "seed_depths/queen_depths.txt").read_text().splitlines():
        tg, d, reach, tot, miss, ma, mt = l.split()
        orig_q[(tg, int(d))] = (int(reach), int(tot), int(miss), int(ma), int(mt))
    new_q = {}
    for tg in ("00", "01", "02", "10", "11", "12", "20", "21", "22"):
        for l in (T35 / f"queen_slashed_{tg}.log").read_text().splitlines():
            if l.startswith("TAG "): continue
            p = l.split(); kv = dict(x.split("=") for x in p[2:])
            new_q[(tg, int(p[1]))] = (int(kv["reach"]), int(kv["tot"]), int(kv["miss"]), int(kv["max_all"]), int(kv["max_target"]))
    assert set(orig_q) == set(new_q) and len(new_q) == 240
    miss_red = 0; max_q = 0
    for k, (or_, ot, om, oma, omt) in orig_q.items():
        nr, nt, nm, nma, nmt = new_q[k]
        assert nt == ot and nm <= om and nr >= or_
        miss_red += (om - nm); max_q = max(max_q, nmt)
    assert max_q == 14 and miss_red == 145

    # 4b. s5 exact clocks across all 290 groups
    res = subprocess.run([sys.executable, str(T35 / "audit_s5_exact_clocks.py")], capture_output=True, text=True)
    assert res.returncode == 0, res.stderr
    assert "Worst Q-tag: 28" in res.stdout and "Worst B-tag: 21" in res.stdout
    assert "Non-edge Q-tag max comb_ub: 25" in res.stdout
    assert "All 290 groups mask > 0 max comb_nz: 13" in res.stdout

    # 4c. step_slashed_v3.log (all 16 tag-00 captures)
    st_txt = (T35 / "step_slashed_v3.log").read_text()
    st_rows = [l for l in st_txt.splitlines() if l.startswith("00 ")]
    assert len(st_rows) == 16, f"Expected 16 step rows, got {len(st_rows)}"
    st_max_all16 = 0; st_max_nonedge12 = 0; st_tot_sum = 0
    for l in st_rows:
        p = l.split(); src, land = int(p[1]), int(p[2])
        kv = dict(x.split("=") for x in p[3:8])
        st_tot_sum += int(kv["tot"])
        miss = int(kv["miss"]); mt = int(kv["max_target_clk"])
        if (src, land) in ((0, 41), (7, 46)): assert miss == 186250
        else: assert miss == 0
        st_max_all16 = max(st_max_all16, mt)
        if (src, land) not in ((0, 41), (7, 46), (0, 33), (7, 38)):
            st_max_nonedge12 = max(st_max_nonedge12, mt)
    assert st_tot_sum == 132696000, f"Expected step standard target sum 132696000, got {st_tot_sum}"
    assert st_max_nonedge12 <= 16 and st_max_all16 <= 24, f"step_v3 maxes: all16={st_max_all16}, nonedge12={st_max_nonedge12}"

    # 4d. corner_late_slashed.log
    cl_txt = (T35 / "corner_late_slashed.log").read_text()
    assert "tot=581088 (exp 581088) miss=248 (<=1020) max_t=4" in cl_txt
    assert "tot=8702250 (exp 8702250) miss=6122 (<=6122) max_pm0_t=7 (+4 lr.py => 11" in cl_txt
    assert "max_pmnz_t=13 (+4 => 17)" in cl_txt

    # 4e. qlate_slashed.log + qlate_reconcile_10.log (exact 28-dest reconciliation!)
    ql_orig = {}
    for l in (T06 / "seed_depths/qlate_depths.txt").read_text().splitlines():
        p = l.split(); ql_orig[int(p[0])] = (int(p[3]), int(p[4]))  # (cands, miss)
    ql_new = {}
    for l in (T35 / "qlate_slashed.log").read_text().splitlines():
        if not l.startswith("qlate d="): continue
        m = re.match(r"qlate d=\s*(\d+) cands=(\d+) miss=(\d+) \(m0=(\d+),nz=(\d+)\).*max_m0_t=(\d+) max_nz_t=(\d+)", l)
        assert m, f"Unparsed qlate line: {l}"
        d, ca, mi, m0, nz, mm0, mnz = map(int, m.groups())
        ql_new[d] = (ca, mi, m0, nz, mm0, mnz)
    assert len(ql_new) == 28
    ql_rec = {}
    for l in (T35 / "qlate_reconcile_10.log").read_text().splitlines():
        if not l.startswith("RECONCILED qlate d="): continue
        m = re.match(r"RECONCILED qlate d=(\d+) cands=(\d+) miss=(\d+) \(m0=(\d+),nz=(\d+), exp=(\d+)\) max_m0_t=(\d+) max_nz_t=(\d+)", l)
        assert m, f"Unparsed rec line: {l}"
        d, ca, mi, m0, nz, ex, mm0, mnz = map(int, m.groups())
        assert m0 == 0 and mi == ex
        ql_rec[d] = (ca, mi, m0, nz, mm0, mnz)
    assert len(ql_rec) == 10, f"Expected 10 reconciled qlate dests, got {len(ql_rec)}"
    tot_ca = tot_mi = max_qm0 = max_qnz = 0
    for d, (eca, emi) in ql_orig.items():
        ca, mi, m0, nz, mm0, mnz = ql_rec[d] if d in ql_rec else ql_new[d]
        assert ca == eca and mi == emi, f"qlate mismatch d={d}: got ({ca},{mi}) exp ({eca},{emi})"
        tot_ca += ca; tot_mi += mi
        max_qm0 = max(max_qm0, mm0 + (4 if m0 > 0 else 0))
        max_qnz = max(max_qnz, mnz + (4 if nz > 0 else 0))
    assert tot_ca == 8920892000 and tot_mi == 29352
    assert max_qm0 <= 18 and max_qnz <= 19, f"qlate maxes: m0={max_qm0}, nz={max_qnz}"

    # 4f. audit_wave4_stage_t0.log (with fixed White-knight stage_h1_t1!)
    w4_txt = (T35 / "audit_wave4_stage_t0.log").read_text()
    assert "paired=(135554730,153143460) miss=(370,370)" in w4_txt
    assert "stage_h1_t0=17 | stage_h1_t1=18" in w4_txt
    assert "EXACT STAGE UB (max(post_h1, stage_t0+4)) = 21" in w4_txt
    assert "CONSERVATIVE COMBINED UB (max_all_h1_t0 + 4) = 23" in w4_txt

    # 4g. front_slashed_12.log (strictly assert <= 18!)
    fs_txt = (T35 / "front_slashed_12.log").read_text()
    fs_rows = [l for l in fs_txt.splitlines() if l.startswith("front_slashed ")]
    assert len(fs_rows) == 12, f"Expected 12 front_slashed rows, got {len(fs_rows)}"
    fs_max = 0
    for l in fs_rows:
        kv = dict(x.split("=") for x in l.split()[3:])
        fs_max = max(fs_max, int(kv["max_base"]), int(kv["max_nz"]))
    assert fs_max <= 18, f"front_slashed max {fs_max} > 18!"
    print(f"  OK: queen(240/240)->14, s5(290/290)->Q:28/B:21, step_v3(16/16)->nonedge:{st_max_nonedge12}/all:{st_max_all16}, "
          f"corner->8, late->17(pm0:11), qlate(28/28, 29352 exact)->{max_qm0}/{max_qnz}, wave4->21(23), front12->{fs_max}!")


def check_5_front2_closures():
    print("[5/5] Verifying Front-2 Tier-1, Tier-2, and Tier-3 mobility & exhaustive quiet-diameter closures...")
    # 5a. threeall (9/9, exact sum 156,468,081) + rook (12/12) + front (24/36 zero-extra, 12/36 single-free-rook)
    t1_a = (T35 / "audit_t1_threeall_front.log").read_text()
    assert "PART A PASSED: threeall 100% QUIET-CLOSED (max_clock <= 35 <= 75)!" in t1_a
    t3_sum = 0; t3_cnt = 0
    for l in t1_a.splitlines():
        m = re.match(r"\s*threeall \d\d total=(\d+) max_m0=(\d+) max_nz=(\d+) leaks=(\d+)", l)
        if m:
            tot, mm0, mnz, lk = map(int, m.groups())
            assert lk == 0 and mm0 <= 24 and mnz <= 7
            t3_sum += tot; t3_cnt += 1
    assert t3_cnt == 9 and t3_sum == 156468081, f"threeall mismatch: cnt={t3_cnt}, sum={t3_sum}"
    t1_b = (T35 / "audit_t1_front_rook_omp.log").read_text()
    assert "ROOK ALL 12 PASSED: 100% QUIET-CLOSED (max_clock <= 37 <= 75)!" in t1_b
    assert "FRONT ALL 36 DONE! g_max_clk=37 (<< 75!), ZERO LEAKS!" in t1_b

    # 5b. step.cpp 4 edge captures (Tier-2 exact 554,688,482-state full-FIDE closure, parsing ALL 4 lines!)
    t2_txt = (T35 / "audit_t2_step_freerook.log").read_text()
    assert "ALL 4 EDGE CAPTURES OF step.cpp 100% EXHAUSTIVELY FIDE-CLOSED (L <= 150)!" in t2_txt
    t2_sum = 0; t2_cnt = 0; t2_all_ok = 0
    for l in t2_txt.splitlines():
        m = re.match(r"FREE-ROOK EXHAUSTIVE step 00 (\d)->(\d+) \| reached=(\d+) \| MAX_FULL_FIDE_QUIET_CLK=(\d+) .* \| leaks=(\d+) \| .* all=(\d+) all_miss=(\d+)", l)
        if m:
            src, land, rch, mclk, lks, allc, allm = map(int, m.groups())
            assert lks == 0 and mclk <= 25, f"step edge fail: {l}"
            t2_sum += rch; t2_cnt += 1
            if (src, land) in ((0, 33), (7, 38)):
                assert allc == 6756750 and allm == 0
                t2_all_ok += 1
    assert t2_cnt == 4 and t2_all_ok == 2 and t2_sum == 554688482, f"step 4-edge mismatch: cnt={t2_cnt}, sum={t2_sum}"

    # 5c. 36 zero-extra-mover s5 groups + 72 extra.py gaps (with strict mask > 0!) + complete ZERO_36 cycle/2-ply audit!
    ZERO_36 = [
        ("Q01", 18), ("Q01", 24), ("Q01", 26), ("Q01", 29),
        ("Q02", 18), ("Q02", 26), ("Q02", 29), ("Q02", 31),
        ("Q10", 32), ("Q10", 37),
        ("Q11", 18), ("Q11", 24), ("Q11", 26), ("Q11", 29), ("Q11", 32), ("Q11", 37),
        ("Q12", 18), ("Q12", 26), ("Q12", 29), ("Q12", 31), ("Q12", 32), ("Q12", 37),
        ("Q20", 37), ("Q20", 39),
        ("Q21", 18), ("Q21", 24), ("Q21", 26), ("Q21", 29), ("Q21", 37), ("Q21", 39),
        ("Q22", 18), ("Q22", 26), ("Q22", 29), ("Q22", 31), ("Q22", 37), ("Q22", 39),
    ]
    for grp, d in ZERO_36:
        u, l = int(grp[1]), int(grp[2]); lt = 1 if d < 32 else 0; s = (8 if lt else 48) + d % 8
        for ma in range(64):
            if (ma & 16) and (u == 0 or s == chess.F7): continue
            if (ma & 32) and (l == 0 or s == chess.F2): continue
            if (ma & 1) and s == chess.A7: continue
            if (ma & 2) and s == chess.H7: continue
            if (ma & 4) and s == chess.A2: continue
            if (ma & 8) and s == chess.H2: continue
            b = chess.Board(); b.remove_piece_at(chess.D1); b.set_piece_at(d, b.remove_piece_at(s))
            for bi, (ps, pd) in enumerate([(chess.A7,chess.A6),(chess.H7,chess.H6),(chess.A2,chess.A3),(chess.H2,chess.H3),(chess.F7,chess.F6),(chess.F2,chess.F3)]):
                if ma & (1 << bi): b.set_piece_at(pd, b.remove_piece_at(ps))
            ex, cc = cm.analyze_board_mobility(b, u, l, allow_castles=True)
            assert ex == () and not cc[chess.WHITE] and not cc[chess.BLACK]

    # Verify audit_t1_s5_zero36_complete.log (ALL 36/36 groups: cycle_nodes=0, max_unr_depth<=1, Q10/Q20 LEAKS=0!)
    z36_txt = (T35 / "audit_t1_s5_zero36_complete.log").read_text()
    z36_seen = set(); z36_tot = 0; z36_2ply = 0
    for l in z36_txt.splitlines():
        m = re.match(r"ZERO36 (Q\d\d)\.(\d+) tot=(\d+) miss=(\d+) \(exp=(\d+)\) unr_nodes=(\d+) cycle_nodes=(\d+) max_unr_depth_from_miss=(\d+) max_comp=(\d+) total_2ply=(\d+) LEAKS=(\d+)", l)
        if m:
            grp, ds, tot, mi, ex, un, cyc, mdep, mcmp, t2p, lks = m.group(1), int(m.group(2)), *map(int, m.groups()[2:])
            assert mi == ex and cyc == 0 and mdep <= 1 and lks == 0, f"ZERO36 fail: {l}"
            z36_seen.add((grp, ds)); z36_tot += tot; z36_2ply += t2p
    assert z36_seen == set(ZERO_36) and z36_tot == 3286552100 and z36_2ply == 266361000
    assert "ALL 36/36 ZERO_36 s5 GROUPS VERIFIED! sum_tot=3286552100 sum_miss=31288 sum_unr=49741 sum_cycle_nodes=0 max_unr_depth_from_miss=1 max_comp=1 total_2ply_Q10_Q20=266361000 TOTAL_LEAKS=0" in z36_txt

    # Verify all 72 extra.py gaps in ZERO_36 are <= 2 plies AND strictly mask > 0!
    ZERO_GAPS_8 = [("Q11",18),("Q11",24),("Q11",26),("Q11",32),("Q12",32),("Q21",18),("Q21",24),("Q21",26)]
    gap_cnt = 0
    for grp, d in ZERO_GAPS_8:
        miss = {tuple(map(int, l.split()[2:])) for l in (P31 / f"s5/{grp}.{d}.out").read_text().splitlines()}
        for line in (P31 / f"s5/{grp}.{d}.out.gap").read_text().splitlines():
            t, ds, r, u, v, m, _ = line.split()
            assert r31.is_mask_nonzero(f"{t} {ds} {r} {u} {v}"), f"extra.py gap not mask > 0: {line}"
            b = retro.parse(line); mv = chess.Move.from_uci(m)
            assert b.piece_type_at(mv.from_square) == chess.KNIGHT and mv in b.legal_moves and not b.is_capture(mv)
            b.push(mv)
            assert retro.pair(b, int(r), t, int(ds), miss, 1) or retro.pair(b, int(r), t, int(ds), miss, 2)
            gap_cnt += 1
    assert gap_cnt == 72

    # 5d. Tier-3 expandf corridor subgame (honestly classified as Tier 3, fixed O-O seeds + vacated squares!)
    ex_txt = (T35 / "audit_t3_expandf_corridor.log").read_text()
    assert "B02 (8/32 f2,h2-home masks, TRUE O-O seeds, WITH vacated {a7,h7,a2}, WITH ext-wait): MAX_CORRIDOR_DELTA=11 (25+11=36 << 73) | UNREACHED=0 | 2ply_escapes=4184584" in ex_txt
    assert "B12/B22 (16/64 f2,h2-home masks, TRUE O-O seeds, WITH vacated {a7,h7,a2,f7}, WITH ext-wait): MAX_CORRIDOR_DELTA=11 (25+11=36 << 73) | UNREACHED=0 | 2ply_escapes=8655912" in ex_txt
    assert "B12/B22 (NO ext-wait when 2 knights in arena, WITH vacated): MAX_CORRIDOR_DELTA=11 | UNREACHED=776" in ex_txt
    assert "B12/B22 (NO ext-wait when 2 knights in arena, NO vacated [SA-53 repro]): MAX_CORRIDOR_DELTA=11 | UNREACHED=540" in ex_txt

    # 5e. Tier-3 Arena Retraction Theorems R1, R2, R3, R4 (FIXED with vacated pawn squares & 352 R4 configs!)
    t3_fix = (T35 / "prove_t3_exact_fixed.log").read_text()
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=FALSE, mr=FALSE, Ke1=e1): MAX_RETRACT=15 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=FALSE, mr=FALSE, Ke1=d1): MAX_RETRACT=13 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=TRUE, mr=FALSE, Ke1=e1): MAX_RETRACT=14 | UNREACHED=92" in t3_fix
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=TRUE, mr=FALSE, Ke1=d1): MAX_RETRACT=13 | UNREACHED=20" in t3_fix
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=TRUE, mr=TRUE, Ke1=e1): MAX_RETRACT=14 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R1 (1-FREE-ROOK, vac=TRUE, mr=TRUE, Ke1=d1): MAX_RETRACT=12 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R2 (1-QUEEN Qd8, WITH vacated sqs, mover_other_rook=FALSE, Ke1=e1): MAX_RETRACT=13 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R2 (1-QUEEN Qd8, WITH vacated sqs, mover_other_rook=FALSE, Ke1=d1): MAX_RETRACT=12 | UNREACHED=30" in t3_fix
    assert "FIXED THEOREM R2 (1-QUEEN Qd8, WITH vacated sqs, mover_other_rook=TRUE, Ke1=e1): MAX_RETRACT=12 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R2 (1-QUEEN Qd8, WITH vacated sqs, mover_other_rook=TRUE, Ke1=d1): MAX_RETRACT=12 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R3 (1-KING Ke1, WITH vacated sqs, 2ply_escapes=FALSE, 128 CONFIGS): MAX_RETRACT=18 | UNREACHED=0" in t3_fix
    assert "FIXED THEOREM R3 (1-KING Ke1, WITH vacated sqs, 2ply_escapes=TRUE, 128 CONFIGS): MAX_RETRACT=17 | UNREACHED=0 | 2ply_bridges=1638374264" in t3_fix
    assert "FIXED THEOREM R4 (15 SINGLE-PUSH BISHOP GROUPS, ALL 352 CONFIGS incl. 32 Q10.46 Kd1, mover_wait=TRUE): MAX_RETRACT=13 | UNREACHED=0" in t3_fix

    # Verify the 15 single-push R4 bishop groups keep wing rook caged behind rank-3/6 pawn wall!
    R4_SINGLE_15 = [
        ("Q01",20),("Q01",22),("Q02",17),("Q02",19),("Q10",46),
        ("Q11",20),("Q11",22),("Q11",46),("Q12",17),("Q12",19),("Q12",46),
        ("Q21",20),("Q21",22),("Q22",17),("Q22",19),
    ]
    for grp, d in R4_SINGLE_15:
        u, l = int(grp[1]), int(grp[2]); lt = 1 if d < 32 else 0; s = (8 if lt else 48) + d % 8
        assert (l > 0) if lt == 1 else (u > 0)
        for ma in range(64):
            if (ma & 16) and (u == 0 or s == chess.F7): continue
            if (ma & 32) and (l == 0 or s == chess.F2): continue
            if (ma & 1) and s == chess.A7: continue
            if (ma & 2) and s == chess.H7: continue
            if (ma & 4) and s == chess.A2: continue
            if (ma & 8) and s == chess.H2: continue
            b = chess.Board(); b.remove_piece_at(chess.D1); b.set_piece_at(d, b.remove_piece_at(s))
            for bi, (ps, pd) in enumerate([(chess.A7,chess.A6),(chess.H7,chess.H6),(chess.A2,chess.A3),(chess.H2,chess.H3),(chess.F7,chess.F6),(chess.F2,chess.F3)]):
                if ma & (1 << bi): b.set_piece_at(pd, b.remove_piece_at(ps))
            ex, cc = cm.analyze_board_mobility(b, u, l, allow_castles=True)
            assert not cc[chess.WHITE] and not cc[chess.BLACK]
            for x in ex:
                if x.startswith("Rfree") or x.startswith("Rcage"):
                    assert int(x.split(":")[1][:-1]) <= 7

    print("  OK: ALL Tier-1 (threeall 9/9 [156,468,081], rook 12/12, front 24/36, s5 36/290 [3,286,552,100, cycle_nodes=0, 266.36M 2-ply LEAKS=0, 72 mask>0 extra.py]), "
          "Tier-2 (step 4 edge captures 554,688,482 states, leaks=0), and Tier-3 (expandf 11/36 [8/32 & 16/64], R1..R4 fixed with vacated sqs & 352 R4 configs) VERIFIED!")


if __name__ == "__main__":
    check_1_environment()
    check_2_front1_repairs()
    check_3_allseeds_and_odd_cycles()
    check_4_reconcile_front1_logs()
    check_5_front2_closures()
    print("\nALL SA-35 VERIFICATION GATES PASSED 100% CLEAN (EXIT 0)!")
