#!/usr/bin/env python3
"""
verify_master_csv.py — Exact arbitrary-precision verification of data/Updated-Supply-Bounds-Master.csv.

Run strictly WITHOUT -O so all assertions execute:
    python3 data/verify_master_csv.py

Verifies:
1. Baseline-Supply-Bounds.csv internal sums and 2x color symmetry across men = 2..32 + ALL.
2. Every cold-audited FINAL PASS improvement merged into Updated-Supply-Bounds-Master.csv:
   - Lower bounds:
       * men = 6  : Guard-Proof (16,817,042) + SA-16 (667,446,772; SA-44 PASS)
                    + SA-37 (62,342,340; SA-60 FINAL PASS) = 746,606,154 / winner
       * men = 8  : 2K+6N (3,489,242,634) + SA-15 exact 2K+6P (81,340,116; SA-57 PASS)
                    = 3,570,582,750 / winner (strictly disjoint: 6N vs 6P; baseline had 42,907,514 partial 2K+6P)
       * men = 26 : SA-8 (1,996,976,793,445,546,329,578,573,947,538; SA-52 FINAL PASS)
       * men = 27 : SA-8 (25,665,721,492,124,440,113,066,566,508,610; SA-52 FINAL PASS)
       * men = 28 : SA-8 + disjoint baseline 28p (273,128,683,898,530,475,924,147,297,674,670; SA-52 FINAL PASS)
       * men = 32 : SA-17 Track A (24,051,167,801,644,462,668; SA-42 FINAL PASS)
                    + disjoint Wing baseline (146,167,087,344) = 24,051,167,947,811,550,012 / winner
   - Upper bounds:
       * men = 6..28 : SA-9 Super-Pin / Hybrid-3Table-Pin (t09_upper_bound/New-Supply-Bounds.csv; SA-67 FINAL PASS)
       * men = 32    : SA-17 Track B track_b_v6 (14,320,119,883,886,474,086,356,072,489,380; SA-42 FINAL PASS)
   - STRICT GATE-4 EXCLUSION: Paused in-progress track t49_six_piece_rq (157/164 pawnless K+{R,Q},
     not yet completed or cold-audited) is intentionally NOT merged into this master table.
3. Exact monotonicity (new_lower >= base_lower, new_upper <= base_upper, lower <= upper),
   exact 2x symmetry (both == 2 * each), exact ALL row sums, and exact improvement ratios.
"""

import csv
from decimal import Decimal, getcontext
from pathlib import Path

assert __debug__, "Must run Python WITHOUT -O so all assertions are active!"
getcontext().prec = 80

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"
TRACKS = ROOT / "tracks"


def load_csv_by_men(path: Path) -> dict[str, dict[str, str]]:
    with path.open(newline="") as f:
        rows = list(csv.DictReader(f))
    expected_keys = [str(m) for m in range(2, 33)] + ["ALL"]
    assert [r["men"] for r in rows] == expected_keys, f"{path}: unexpected men sequence"
    return {r["men"]: r for r in rows}


def verify() -> None:
    base = load_csv_by_men(DATA / "Baseline-Supply-Bounds.csv")
    master = load_csv_by_men(DATA / "Updated-Supply-Bounds-Master.csv")
    t08 = load_csv_by_men(TRACKS / "t08_lower_bound" / "Updated-Supply-Bounds.csv")
    t09 = load_csv_by_men(TRACKS / "t09_upper_bound" / "New-Supply-Bounds.csv")

    # Cross-check SA-16 & SA-37 exact 6-piece CSVs directly from tracks/
    with (TRACKS / "t16_six_piece" / "six_piece_exact_census.csv").open(newline="") as f:
        t16_rows = [r for r in csv.DictReader(f) if r["status"] == "EXACT_PROVED"]
    assert all(int(r["unresolved"]) == 0 and int(r["upper_bound"]) == int(r["lower_bound_proved"]) for r in t16_rows)
    t16_sum = sum(int(r["lower_bound_proved"]) for r in t16_rows)
    assert len(t16_rows) == 154 and t16_sum == 667_446_772, f"t16 mismatch: {len(t16_rows)}, {t16_sum}"

    with (TRACKS / "t37_six_piece_kb2" / "census_kpb36_and_kbb_kbn_exact.csv").open(newline="") as f:
        t37_rows = list(csv.DictReader(f))
    t37_kpb = [r for r in t37_rows if "(NEW EXACT)" in r["group"]]
    assert len(t37_kpb) == 36, f"Expected 36 K+P+B+... rows, got {len(t37_kpb)}"
    assert all(int(r["unresolved"]) == 0 for r in t37_kpb)
    t37_sum = sum(int(r["exact_boards_per_winner"]) for r in t37_kpb)
    assert t37_sum == 62_342_340, f"t37 mismatch: {t37_sum}"

    # Verify baseline internal consistency
    for col in ("lower_each", "upper_each", "lower_both", "upper_both"):
        s = sum(int(base[str(m)][col]) for m in range(2, 33))
        assert s == int(base["ALL"][col]), f"Baseline sum mismatch on {col}"
    for m in [str(x) for x in range(2, 33)] + ["ALL"]:
        le, ue, lb, ub = (int(base[m][c]) for c in ("lower_each", "upper_each", "lower_both", "upper_both"))
        assert lb == 2 * le and ub == 2 * ue and le <= ue

    # Verify baseline men = 8 exact decomposition (Six-Pawn-Proof.md:102)
    knights_6 = 3_489_242_634
    old_pawns_6 = 42_907_514
    assert knights_6 + old_pawns_6 == int(base["8"]["lower_each"]) == 3_532_150_148

    # Cold-audited FINAL PASS replacements
    sa15_6p = 700_752 + 6_422_912 + 19_535_198 + 28_446_026 + 20_453_670 + 5_781_558
    assert sa15_6p == 81_340_116

    sa17_track_a_new = 24_051_167_801_644_462_668
    sa17_32p_lower = sa17_track_a_new + int(base["32"]["lower_each"])
    assert sa17_32p_lower == 24_051_167_947_811_550_012
    sa17_32p_upper = 14_320_119_883_886_474_086_356_072_489_380

    expected_lower = {
        6: int(base["6"]["lower_each"]) + t16_sum + t37_sum,
        8: knights_6 + sa15_6p,
        26: int(t08["26"]["lower_each"]),
        27: int(t08["27"]["lower_each"]),
        28: int(t08["28"]["lower_each"]),
        32: sa17_32p_lower,
    }
    assert expected_lower[6] == 746_606_154
    assert expected_lower[8] == 3_570_582_750
    assert expected_lower[26] == 1_996_976_793_445_546_329_578_573_947_538
    assert expected_lower[27] == 25_665_721_492_124_440_113_066_566_508_610
    assert expected_lower[28] == 273_128_683_898_530_475_924_147_297_674_670
    assert expected_lower[32] == 24_051_167_947_811_550_012

    expected_upper = {m: int(t09[str(m)]["new_upper_each"]) for m in range(6, 29)}
    expected_upper[32] = sa17_32p_upper

    # Verify every row men = 2..32
    sum_le = sum_ue = sum_lb = sum_ub = 0
    for m in range(2, 33):
        ms = str(m)
        b_le = int(base[ms]["lower_each"])
        b_ue = int(base[ms]["upper_each"])
        m_le = int(master[ms]["lower_each"])
        m_ue = int(master[ms]["upper_each"])
        m_lb = int(master[ms]["lower_both"])
        m_ub = int(master[ms]["upper_both"])

        exp_le = expected_lower.get(m, b_le)
        exp_ue = expected_upper.get(m, b_ue)
        assert m_le == exp_le, f"men={m} lower_each mismatch: {m_le} != {exp_le}"
        assert m_ue == exp_ue, f"men={m} upper_each mismatch: {m_ue} != {exp_ue}"
        assert m_lb == 2 * m_le and m_ub == 2 * m_ue
        assert m_le >= b_le, f"men={m} lower regressed!"
        assert m_ue <= b_ue, f"men={m} upper regressed!"
        assert m_le <= m_ue, f"men={m} lower > upper!"
        if m in expected_lower:
            assert m_le > b_le, f"men={m} lower not strictly better!"
        if m in expected_upper:
            assert m_ue < b_ue, f"men={m} upper not strictly better!"

        sum_le += m_le
        sum_ue += m_ue
        sum_lb += m_lb
        sum_ub += m_ub

    # Verify ALL row
    all_le = int(master["ALL"]["lower_each"])
    all_ue = int(master["ALL"]["upper_each"])
    all_lb = int(master["ALL"]["lower_both"])
    all_ub = int(master["ALL"]["upper_both"])
    assert (all_le, all_ue, all_lb, all_ub) == (sum_le, sum_ue, sum_lb, sum_ub)
    assert all_lb == 2 * all_le and all_ub == 2 * all_ue and all_le < all_ue

    # Verify exact delta against standalone t08 & t09 ALL rows
    t08_all_le = int(t08["ALL"]["lower_each"])
    t09_all_ue = int(t09["ALL"]["new_upper_each"])
    assert all_le == t08_all_le + (746_606_154 - 16_817_042) + (3_570_582_750 - 3_532_150_148) + sa17_track_a_new
    assert all_ue == t09_all_ue - (int(base["32"]["upper_each"]) - sa17_32p_upper)

    base_all_le = int(base["ALL"]["lower_each"])
    base_all_ue = int(base["ALL"]["upper_each"])

    lb_mult = Decimal(all_le) / Decimal(base_all_le)
    ub_cut_pct = (Decimal(1) - Decimal(all_ue) / Decimal(base_all_ue)) * Decimal(100)
    ub_factor = Decimal(base_all_ue) / Decimal(all_ue)
    old_gap = Decimal(base_all_ue) / Decimal(base_all_le)
    new_gap = Decimal(all_ue) / Decimal(all_le)
    gap_collapse = old_gap / new_gap

    print("=== MASTER SUPPLY BOUNDS VERIFICATION PASSED (ALL ASSERTIONS OK) ===")
    print(f"Baseline ALL lower_each : {base_all_le:,}")
    print(f"Master   ALL lower_each : {all_le:,}  ({lb_mult:.6f}x)")
    print(f"Master   ALL lower_both : {all_lb:,}")
    print(f"Baseline ALL upper_each : {base_all_ue:,}")
    print(f"Master   ALL upper_each : {all_ue:,}  (-{ub_cut_pct:.4f}%, {ub_factor:.4f}x tighter)")
    print(f"Master   ALL upper_both : {all_ub:,}")
    print(f"Baseline Upper/Lower gap: {old_gap:.4e}")
    print(f"Master   Upper/Lower gap: {new_gap:.4e}  ({gap_collapse:.4f}x total gap collapse)")
    print(f"men=6  lower_each       : {expected_lower[6]:,} ({Decimal(expected_lower[6])/Decimal(base['6']['lower_each']):.4f}x)")
    print(f"men=8  lower_each       : {expected_lower[8]:,} (+{expected_lower[8]-int(base['8']['lower_each']):,})")
    print(f"men=32 lower_each       : {expected_lower[32]:,} ({Decimal(expected_lower[32])/Decimal(base['32']['lower_each']):.2f}x)")
    print(f"men=32 upper_each       : {expected_upper[32]:,} ({Decimal(base['32']['upper_each'])/Decimal(expected_upper[32]):.4f}x tighter)")
    print(f"men=32 Upper/Lower gap  : {Decimal(expected_upper[32])/Decimal(expected_lower[32]):.4e} ({(Decimal(base['32']['upper_each'])/Decimal(base['32']['lower_each']))/(Decimal(expected_upper[32])/Decimal(expected_lower[32])):.4e}x collapse)")


if __name__ == "__main__":
    verify()
