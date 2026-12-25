#!/usr/bin/env python3
"""
SA-44 Independent Census Arithmetic, Disjointness, Residual-Chain Closure & python-chess Witness Audit
(READ-ONLY on /Users/computer/checkmate-work/tracks/t16_six_piece/!)
"""
import csv
import glob
from collections import Counter, defaultdict
from pathlib import Path
import chess
import chess.pgn

assert __debug__, "Must run WITHOUT -O!"

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def gen_ms(alph, k):
    res = []
    def rec(start, cur):
        if len(cur) == k:
            res.append("".join(cur))
            return
        for i in range(start, len(alph)):
            cur.append(alph[i])
            rec(i, cur)
            cur.pop()
    rec(0, [])
    return res


def check_disjointness_and_csv():
    print("=== 1. CENSUS ARITHMETIC & DISJOINTNESS AUDIT ===")
    # Generate all 140 Guard-Proof multisets: K+{P,N}^w vs K+(4-w), w=1..4
    guard_invs = set()
    for w in range(1, 5):
        for wm in gen_ms("PN", w):
            for bm in gen_ms("pnbrq", 4 - w):
                guard_invs.add(wm + bm)
    assert len(guard_invs) == 140

    # Expected P1 (105): K+{B,R,Q} vs K+3
    exp_p1 = {w + bm for w in "BRQ" for bm in gen_ms("pnbrq", 3)}
    assert len(exp_p1) == 105
    assert guard_invs.isdisjoint(exp_p1)

    # Expected P2-exact (49): K+{N,B}^w vs K+(4-w), w in {2,3,4}, >=1 B
    exp_p2_exact = set()
    for w in (2, 3, 4):
        for wm in gen_ms("NB", w):
            if "B" in wm:
                for bm in gen_ms("pnbrq", 4 - w):
                    exp_p2_exact.add(wm + bm)
    assert len(exp_p2_exact) == 49
    assert guard_invs.isdisjoint(exp_p2_exact)
    assert exp_p1.isdisjoint(exp_p2_exact)

    # Expected P2-UB (36): K+{P,N,B}^w vs K+(4-w), >=1 P and >=1 B
    exp_p2_ub = set()
    for w in (2, 3, 4):
        for wm in gen_ms("PNB", w):
            if "P" in wm and "B" in wm:
                for bm in gen_ms("pnbrq", 4 - w):
                    exp_p2_ub.add(wm + bm)
    assert len(exp_p2_ub) == 36
    assert guard_invs.isdisjoint(exp_p2_ub)
    assert exp_p1.isdisjoint(exp_p2_ub)
    assert exp_p2_exact.isdisjoint(exp_p2_ub)

    # Load six_piece_exact_census.csv
    rows = list(csv.DictReader(open(ROOT / "six_piece_exact_census.csv")))
    assert len(rows) == 190
    seen_invs = [r["inventory"] for r in rows]
    assert len(seen_invs) == len(set(seen_invs)), "Duplicate inventories in CSV!"

    exact_rows = [r for r in rows if r["status"] == "EXACT_PROVED"]
    ub_rows = [r for r in rows if r["status"] == "UPPER_BOUND_DEPTH6"]
    assert len(exact_rows) == 154
    assert len(ub_rows) == 36

    csv_exact_set = {r["inventory"] for r in exact_rows}
    csv_ub_set = {r["inventory"] for r in ub_rows}
    assert csv_exact_set == exp_p1 | exp_p2_exact
    assert csv_ub_set == exp_p2_ub
    assert csv_exact_set.isdisjoint(guard_invs)

    # Row-by-row arithmetic
    fam_totals = defaultdict(lambda: Counter())
    p1_tot = 0
    p2_tot = 0
    ub_tot = 0
    exact_geom_tot = 0
    exact_cols = Counter()

    for r in exact_rows:
        g = int(r["geom"])
        st = int(r["fail_static"])
        f1, f2, f3, f4, f5, f6 = (int(r[f"fail{k}"]) for k in range(1, 7))
        dl = int(r["deadlocks_inf"])
        ub = int(r["upper_bound"])
        lb = int(r["lower_bound_proved"])
        unr = int(r["unresolved"])
        both = int(r["both_colors_exact"])
        assert unr == 0
        assert ub == lb
        assert both == 2 * lb
        assert g - st - f1 - f2 - f3 - f4 - f5 - f6 - dl == lb
        if r["inventory"] in exp_p1:
            p1_tot += lb
        else:
            p2_tot += lb
        exact_geom_tot += g
        for k, v in [("n", 1), ("geom", g), ("st", st), ("f1", f1), ("f2", f2),
                     ("f3", f3), ("f4", f4), ("f5", f5), ("f6", f6), ("dl", dl), ("exact", lb)]:
            fam_totals[r["family"]][k] += v
            exact_cols[k] += v

    for r in ub_rows:
        g = int(r["geom"])
        st = int(r["fail_static"])
        f1, f2, f3, f4, f5, f6 = (int(r[f"fail{k}"]) for k in range(1, 7))
        ub = int(r["upper_bound"])
        assert g - st - f1 - f2 - f3 - f4 - f5 - f6 == ub
        assert int(r["lower_bound_proved"]) == 0
        assert int(r["unresolved"]) == ub
        ub_tot += ub

    assert p1_tot == 528_171_534, f"P1 mismatch: {p1_tot}"
    assert p2_tot == 139_275_238, f"P2 mismatch: {p2_tot}"
    assert p1_tot + p2_tot == 667_446_772
    assert p1_tot + p2_tot + 16_817_042 == 684_263_814
    assert exact_geom_tot == 675_982_626
    assert ub_tot == 62_342_340
    assert sum(int(r["fail5"]) for r in ub_rows) == 48
    assert sum(int(r["fail6"]) for r in ub_rows) == 0

    print(f"  OK: 154 exact invs 100% disjoint from 140 Guard-Proof invs and 36 UB invs!")
    print(f"  OK: P1 (105) = {p1_tot:,}, P2 (49) = {p2_tot:,}, Total = {p1_tot+p2_tot:,}")
    print(f"  OK: + Guard (16,817,042) = {p1_tot+p2_tot+16_817_042:,}, geom = {exact_geom_tot:,}")
    print(f"  OK: 36 UB invs = {ub_tot:,}, fail5 = 48, fail6 = 0")

    # Cross-check against p1_upper.csv, bishop_all_depth6.csv, indep_*.txt, and s1_*.csv
    p1_up = {r["inventory"]: r for r in csv.DictReader(open(ROOT / "p1_upper.csv"))}
    b_d6 = {r["inventory"]: r for r in csv.DictReader(open(ROOT / "bishop_all_depth6.csv"))}
    csv_by_inv = {r["inventory"]: r for r in rows}

    for inv, r in p1_up.items():
        cr = csv_by_inv[inv]
        for col in ("geom", "fail_static", "fail1", "fail2", "fail3", "fail4"):
            assert int(r[col]) == int(cr[col]), f"p1_upper mismatch {inv}.{col}"
        dead = 2 if inv == "Rppp" else 0
        assert int(r["pass4"]) - dead == int(cr["lower_bound_proved"])

    for inv, r in b_d6.items():
        cr = csv_by_inv[inv]
        for col in ("geom", "fail_static", "fail1", "fail2", "fail3", "fail4", "fail5", "fail6"):
            assert int(r[col]) == int(cr[col]), f"bishop_all_depth6 mismatch {inv}.{col}"
        assert int(r["pass6"]) == int(cr["upper_bound"])

    # Cross-check independent enumerator outputs indep_KB.txt, indep_KR_KQ.txt, indep_P2_49.txt
    indep_map = {}
    for fn in ("indep_KB.txt", "indep_KR_KQ.txt"):
        for ln in open(ROOT / fn):
            if "indep_geom=" in ln:
                parts = ln.split()
                inv = parts[0]
                g = int(parts[1].split("=")[1])
                indep_map[inv] = g
    for ln in open(ROOT / "indep_P2_49.txt"):
        if ln.startswith("OK "):
            parts = ln.split()
            inv = parts[1].rstrip(":")
            g = int(parts[2].split("=")[1])
            indep_map[inv] = g
    assert len(indep_map) == 154, f"Expected 154 indep entries, got {len(indep_map)}"
    for inv, g in indep_map.items():
        assert g == int(csv_by_inv[inv]["geom"]), f"Indep mismatch on {inv}"
    print("  OK: All 154 indep_enum6/indep_enum6_gen logs match six_piece_exact_census.csv geom counts!")
    return csv_by_inv


def check_residual_chains(csv_by_inv):
    print("\n=== 2. FULL RESIDUAL CLOSURE CHAIN AUDIT (Stage 1 -> Stage 2 -> Final Witnesses + Deadlocks) ===")
    chains = [
        ("KB", "s1_KB.csv",
         ["unres_KB_s1.tsv", "unres_KB_s2.tsv", "unres_KB_s3.tsv"],
         ["wit_KB_last8.tsv"], None),
        ("KR", "s1_KR_v2.csv",
         ["unres_KR_v2_s1.tsv", "unres_KR_v2_s2a.tsv", "unres_KR_v2_s2c.tsv",
          "unres_KR_v2_s2e.tsv", "unres_KR_v2_s2f.tsv", "unres_KR_v2_s2g.tsv",
          "unres_KR_v2_s2h.tsv", "unres_KR_v2_s2i.tsv", "unres_KR_v2_s2j.tsv",
          "unres_KR_v2_s2k.tsv", "unres_KR_v2_s2l.tsv", "unres_KR_v2_s2m.tsv"],
         ["wit_KR_final19.tsv"], "kr_deadlocks_2.tsv"),
        ("KQ", "s1_KQ.csv",
         ["unres_KQ_s1.tsv", "unres_KQ_s2a.tsv", "unres_KQ_s2b.tsv",
          "unres_KQ_s2c.tsv", "unres_KQ_s2d.tsv"],
         ["wit_KQ_final18.tsv"], None),
        ("P2_w2", "s1_P2_w2.csv",
         ["unres_P2_w2_s1.tsv", "unres_P2_w2_s2a.tsv", "unres_P2_w2_s2b.tsv",
          "unres_P2_w2_s2c.tsv", "unres_P2_w2_s2d.tsv", "unres_P2_w2_s2e.tsv",
          "unres_P2_w2_s2f.tsv"],
         ["wit_P2_w2_final29.tsv"], None),
        ("P2_w3", "s1_P2_w3.csv",
         ["unres_P2_w3_s1.tsv", "unres_P2_w3_s2a.tsv", "unres_P2_w3_s2b.tsv",
          "unres_P2_w3_s2c.tsv", "unres_P2_w3_s2d.tsv", "unres_P2_w3_s2f.tsv"],
         ["wit_P2_w3_final5.tsv"], None),
        ("P2_w4", "s1_P2_w4.csv",
         ["unres_P2_w4_s1.tsv", "unres_P2_w4_s2a.tsv", "unres_P2_w4_s2b.tsv",
          "unres_P2_w4_s2c.tsv", "unres_P2_w4_s2d.tsv", "unres_P2_w4_s2e.tsv",
          "unres_P2_w4_s2f.tsv"],
         ["wit_P2_w4_final20.tsv"], None),
    ]

    total_s1_edges = 0
    max_s1_clk = 0
    covered_s1_invs = set()

    for fam, s1_csv, unres_files, final_wits, dead_file in chains:
        s1_rows = list(csv.DictReader(open(ROOT / s1_csv)))
        sum_unres = 0
        sum_pass4 = 0
        sum_proved = 0
        for r in s1_rows:
            inv = r["inventory"]
            covered_s1_invs.add(inv)
            g, st = int(r["geom"]), int(r["fail_static"])
            f1, f2, f3, f4 = int(r["fail1"]), int(r["fail2"]), int(r["fail3"]), int(r["fail4"])
            p4, pr, un = int(r["pass4"]), int(r["proved_s1"]), int(r["unres_s1"])
            ed, mc = int(r["edges_s1"]), int(r["max_clk_s1"])
            assert g - st - f1 - f2 - f3 - f4 == p4
            assert pr + un == p4
            assert mc < 150, f"s1 clock >= 150 on {inv}: {mc}"
            # Cross-check against master CSV
            cr = csv_by_inv[inv]
            assert g == int(cr["geom"]) and st == int(cr["fail_static"])
            assert f1 == int(cr["fail1"]) and f2 == int(cr["fail2"]) and f3 == int(cr["fail3"]) and f4 == int(cr["fail4"])
            sum_unres += un
            sum_pass4 += p4
            sum_proved += pr
            total_s1_edges += ed
            max_s1_clk = max(max_s1_clk, mc)

        # Verify first unres file line count EXACTLY equals sum_unres!
        # And verify every smaller step is an exact subset of its predecessor!
        first_path = ROOT / unres_files[0]
        if fam == "KQ":
            # Streaming check for 51M-line unres_KQ_s1.tsv: count lines & confirm all 390 lines of s2a are inside!
            s2a_set = set(ln.strip() for ln in open(ROOT / unres_files[1]) if ln.strip())
            found_s2a = 0
            n_lines = 0
            with open(first_path, "rb") as f:
                for raw in f:
                    n_lines += 1
                    s = raw.strip().decode("ascii")
                    if s in s2a_set:
                        found_s2a += 1
            assert n_lines == sum_unres, f"KQ s1 line count {n_lines} != sum_unres {sum_unres}"
            assert found_s2a == len(s2a_set), f"KQ s2a subset fail: {found_s2a}/{len(s2a_set)}"
            prev_set = s2a_set
            start_idx = 2
        else:
            prev_lines = [ln.strip() for ln in open(first_path) if ln.strip()]
            assert len(prev_lines) == sum_unres, f"{fam} s1 count {len(prev_lines)} != sum_unres {sum_unres}"
            prev_set = set(prev_lines)
            assert len(prev_set) == len(prev_lines), f"Duplicate lines in {unres_files[0]}!"
            start_idx = 1

        for ufn in unres_files[start_idx:]:
            cur_lines = [ln.strip() for ln in open(ROOT / ufn) if ln.strip()]
            cur_set = set(cur_lines)
            assert len(cur_set) == len(cur_lines), f"Duplicate lines in {ufn}!"
            assert cur_set.issubset(prev_set), f"Subset violation: {ufn} not subset of prev!"
            prev_set = cur_set

        # Verify final residual set == final_wits union dead_file (EXACT 1-to-1 bijection!)
        accounted = set()
        for wfn in final_wits:
            for ln in open(ROOT / wfn):
                if not ln.strip(): continue
                p = ln.strip().split("\t")
                key = f"{p[0]}\t{p[1]}"
                assert key not in accounted, f"Duplicate final witness {key}"
                accounted.add(key)
        if dead_file:
            for ln in open(ROOT / dead_file):
                if not ln.strip(): continue
                key = ln.strip()
                assert key not in accounted
                accounted.add(key)

        assert prev_set == accounted, (
            f"CLOSURE GAP in {fam}! missing={prev_set - accounted}, extra={accounted - prev_set}"
        )
        print(f"  OK [{fam:5s}]: pass4={sum_pass4:11,d} s1_unres={sum_unres:10,d} -> final_rem={len(prev_set):2d} "
              f"== accounted({len(accounted):2d}) -> 0 UNRESOLVED!")

    assert len(covered_s1_invs) == 154
    print(f"  OK: All 154 exact inventories covered by Stage-1 CSVs; total_s1_edges={total_s1_edges:,}, max_s1_clk={max_s1_clk}!")


def check_python_chess_witnesses_and_pgn(csv_by_inv):
    print("\n=== 3. INDEPENDENT PYTHON-CHESS 2.0.0 FULL WITNESS & PGN REPLAY (W+B) ===")
    wit_files = sorted(glob.glob(str(ROOT / "wit_*.tsv")))
    by_inv = defaultdict(set)
    n_games = 0
    max_clk = 0
    max_rep = 0

    def reflect_sq(sq):
        return chess.square(chess.square_file(sq), 7 - chess.square_rank(sq))

    def reflect_uci(u):
        m = chess.Move.from_uci(u.lower())
        return chess.Move(reflect_sq(m.from_square), reflect_sq(m.to_square), promotion=m.promotion).uci()

    def replay_one(moves, expect_bfen, expect_turn):
        nonlocal max_clk, max_rep
        b = chess.Board()
        for i, u in enumerate(moves):
            m = chess.Move.from_uci(u.lower())
            assert b.is_legal(m), f"Illegal move {i} {u} at {b.fen()}"
            b.push(m)
            if b.halfmove_clock > max_clk:
                max_clk = b.halfmove_clock
            if i < len(moves) - 1:
                assert not b.is_game_over(claim_draw=False), f"Premature game over at ply {i}: {b.outcome(claim_draw=False)}"
            else:
                assert b.is_checkmate() and b.turn == expect_turn
                assert b.halfmove_clock <= 150
                assert not b.is_fivefold_repetition()
                assert b.board_fen() == expect_bfen

    for wf in wit_files:
        for ln in open(wf):
            if not ln.strip(): continue
            parts = ln.strip().split("\t")
            if len(parts) < 3: continue
            inv, fen, uci_str = parts[0], parts[1], parts[2]
            moves = uci_str.split()
            tb = chess.Board(fen)
            replay_one(moves, tb.board_fen(), chess.BLACK)
            # Build Black-winning twin
            first = chess.Move.from_uci(moves[0].lower())
            assert chess.square_rank(first.from_square) == 1 and chess.square_rank(first.to_square) == 3
            f0 = chess.square_file(first.from_square)
            w1, w2 = ("g1f3", "f3g1") if f0 != 5 else ("b1c3", "c3b1")
            bmoves = [
                w1,
                chess.Move(chess.square(f0, 6), chess.square(f0, 5)).uci(),
                w2,
                chess.Move(chess.square(f0, 5), chess.square(f0, 4)).uci(),
            ] + [reflect_uci(u) for u in moves[1:]]
            replay_one(bmoves, tb.mirror().board_fen(), chess.WHITE)
            by_inv[inv].add(fen)
            n_games += 1

    # Check 100% coverage of all 150 non-zero exact inventories
    nonzero_exact = {inv for inv, r in csv_by_inv.items()
                     if r["status"] == "EXACT_PROVED" and int(r["lower_bound_proved"]) > 0}
    assert len(nonzero_exact) == 150
    missing = nonzero_exact - set(by_inv.keys())
    assert not missing, f"Missing witnesses for: {missing}"
    print(f"  OK: Replayed {n_games} witness entries ({n_games*2} W+B FIDE games) in chess==2.0.0; "
          f"coverage={len(nonzero_exact)}/150 nonzero exact invs, max_clk={max_clk}!")

    # Replay witnesses_sample.pgn
    n_pgn = 0
    with open(ROOT / "witnesses_sample.pgn") as pf:
        while True:
            game = chess.pgn.read_game(pf)
            if game is None:
                break
            b = game.board()
            mvs = list(game.mainline_moves())
            for i, m in enumerate(mvs):
                assert b.is_legal(m)
                b.push(m)
                if i < len(mvs) - 1:
                    assert not b.is_game_over(claim_draw=False)
            assert b.is_checkmate() and b.turn == chess.BLACK
            assert b.board_fen() == chess.Board(game.headers["TargetFEN"]).board_fen()
            n_pgn += 1
    assert n_pgn == 169
    print(f"  OK: Replayed all {n_pgn}/169 PGN games in witnesses_sample.pgn via chess==2.0.0!")


if __name__ == "__main__":
    csv_by_inv = check_disjointness_and_csv()
    check_residual_chains(csv_by_inv)
    check_python_chess_witnesses_and_pgn(csv_by_inv)
    print("\nALL PYTHON ARITHMETIC, DISJOINTNESS, RESIDUAL-CHAIN, AND WITNESS AUDITS PASSED!")
