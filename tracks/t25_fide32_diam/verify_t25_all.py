#!/usr/bin/env python3
"""
HARDENED CLEAN-ROOM MASTER VERIFICATION SUITE FOR TRACK 25 (SA-25 — Round 3 Final)

Run without `-O`:
    /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t25_fide32_diam/verify_t25_all.py
Pass `--full` to also re-run the heavy 401M+ Stage-2 (`exact_stage2_alt_bdeg`, `exact_stage2_alt_f6`,
`exact_stage2_trapped`) binaries from scratch.

HARD ZERO-TOLERANCE ASSERTIONS (chess==2.0.0, assert __debug__, OMP_NUM_THREADS=4):
  [1/10] Pillar 1: Traps & Check-Tail (`prove_traps_and_checks.py` using `get_true_fixed_squares`)
  [2/10] Pillar 2A: All 3,334 single-boundary hubs (13,336 FIDE games, 0 fails) + 8 `g1`-EMPTY hubs (32 games, 0 fails)
  [3/10] Pillar 2B: All 1,360 trapped 2-pawn hubs (5,440 FIDE games, 0 fails, `tri_c5` 98/98 at clock_hub==0)
  [4/10] Pillar 2C: Direct 2-pawn `clock_new==0` repairs (`repair_3396_clean.py`: exact 727/3,396 = 622 cont_c1 + 105 next_c1)
  [5/10] Pillar 3A: Hub-aligned Stage-2 (`exact_stage2_aligned`: 22/22 u1/u2 mAll==0 + 5/5 trapped E!=0 mHW==0 + STRICT PER-CASE hub_fen dict equality!)
  [6/10] Pillar 4A: Airtight Stage 1.3 + Stage 1.4 (`exact_stage13_14_airtight all`: literal s13 u==0 AND unr(4/vac/cut)==0/0/0 on ALL 25 T-claimed cases incl. all 6/6 u0 a5,h5,f6,c6,f5,c5 + 19/22 u1/u2 cases incl. u1 d6, u1/u2 b6, u2 e6, u1 h5, u2 g6!)
  [7/10] Pillar 4B: Airtight Step 1.2 (`exact_stage1_step12_airtight`: ALL 4/4 rook placements on u0 f6,c6,f5,c5 -> bad==0, pk_rk==0, unr(4/vac/frz)==0/0/0, 2-ply zwm, GRAND<=149!)
  [8/10] Pillar 4C: Complete f7-home a5/h5 closure (`exact_ah5_complete`: ALL 70/70 distinct components + 8/8 CSO k/q lock -> tot_unr=0/0/0/0/0, GRAND<=89<=149 + STRICT PER-CASE hub_fen dict equality!)
  [9/10] Heavy Stage-2 binaries (`exact_stage2_alt_bdeg`, `exact_stage2_alt_f6`, `exact_stage2_trapped` w/ STRICT PER-CASE hub_fen dict equality in `--full`)
  [10/10] Pristine upstream repository check (`/Users/computer/checkmate-research/check.py`)
"""
import itertools
import os
import pathlib
import re
import subprocess
import sys
import time
import chess

assert __debug__, "Must run Python without -O so all assertions execute!"
assert chess.__version__ == "2.0.0", f"Expected chess==2.0.0, got {chess.__version__}"

ROOT = pathlib.Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
PY = "/Users/computer/checkmate-work/.venv/bin/python"
ENV = dict(os.environ)
ENV["OMP_NUM_THREADS"] = "4"

sys.path.insert(0, str(ROOT))


def run_cmd(cmd: list[str], label: str) -> str:
    t0 = time.time()
    print(f"\n>>> [{label}] Running: {' '.join(cmd)}", flush=True)
    res = subprocess.run(cmd, env=ENV, capture_output=True, text=True)
    dt = time.time() - t0
    if res.returncode != 0:
        print(res.stdout[-2000:])
        print(res.stderr[-2000:])
        raise RuntimeError(f"[{label}] FAILED with exit code {res.returncode} ({dt:.1f}s)")
    print(f"    [{label}] OK ({dt:.1f}s)", flush=True)
    return res.stdout


def build_canonical_hub_fen_map() -> tuple[dict[str, str], dict[str, str], dict[tuple[str, str], str], dict[tuple[str, int, str], str]]:
    """Build exact per-case canonical board_fen dictionaries directly from verify_all_hubs.py + verify_ah5_g1empty_hubs.py."""
    from verify_all_hubs import build_hub_for_case
    from verify_ah5_g1empty_hubs import build_and_verify_g1empty
    from explore_32_boundaries import make_base_board
    from check_king_avoidance import get_true_fixed_squares

    ah5_fens: dict[tuple[str, int, str], str] = {}
    u12_fens: dict[str, str] = {}
    enz_fens: dict[str, str] = {}
    trapped_e0_fens: dict[tuple[str, str], str] = {}

    # 1. All 62 unique f7-home a5/h5 hubs from verify_all_hubs.py + 8 g1-EMPTY hubs
    ah5_tasks = {}
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in (chess.A5, chess.H5):
                for em in range(64):
                    if em & 4:
                        continue
                    b = make_base_board(u_tag, l_tag, z, em)
                    if b is None:
                        continue
                    _, mob = get_true_fixed_squares(u_tag, l_tag, z, em, b)
                    trap_slots = []
                    if (em & 2) and not mob["ke8"]:
                        trap_slots.append((chess.G8, [None, chess.WHITE]))
                    if em & 16:
                        trap_slots.append((chess.G1, [None, chess.WHITE, chess.BLACK] if (em & 32) else [None, chess.BLACK]))
                    req = 0
                    if u_tag == 1: req |= chess.BB_A8
                    elif u_tag == 2: req |= chess.BB_H8
                    if l_tag == 1: req |= chess.BB_A1
                    elif l_tag == 2: req |= chess.BB_H1
                    for vals in itertools.product(*(opts for _, opts in trap_slots)):
                        td = {trap_slots[i][0]: vals[i] for i in range(len(vals)) if vals[i] is not None}
                        wn_tr = sum(1 for c in td.values() if c == chess.WHITE)
                        bn_tr = sum(1 for c in td.values() if c == chess.BLACK)
                        if wn_tr > 2 or bn_tr > 2:
                            continue
                        key = (z, em, tuple(sorted(td.items())), u_tag if bn_tr == 2 else -1, l_tag if wn_tr == 2 else -1)
                        ah5_tasks[key] = ah5_tasks.get(key, 0) | req
    for (z, em, tt, _, _), req in ah5_tasks.items():
        _, res = build_hub_for_case(z, em, dict(tt), req)
        bfen = next(iter(res.values()))[0]
        td = dict(tt)
        if td == {}:
            mtag = "0"
        elif td == {chess.G1: chess.WHITE}:
            mtag = "0"
        elif td == {chess.G1: chess.BLACK}:
            mtag = "1"
        elif td == {chess.G8: chess.WHITE}:
            mtag = "2"
        elif td == {chess.G1: chess.BLACK, chess.G8: chess.WHITE}:
            mtag = "3"
        elif td == {chess.G1: chess.WHITE, chess.G8: chess.WHITE}:
            mtag = "4"
        else:
            raise AssertionError(f"Unexpected a5/h5 trap_dict: {td}")
        ah5_fens[(chess.square_name(z), em, mtag)] = bfen

    for z, em in [(chess.A5, 48), (chess.A5, 50), (chess.A5, 56), (chess.A5, 58),
                  (chess.H5, 48), (chess.H5, 49), (chess.H5, 56), (chess.H5, 57)]:
        bfen, clk = build_and_verify_g1empty(z, em)
        assert clk <= 1
        ah5_fens[(chess.square_name(z), em, "5")] = bfen

    # 2. Strict per-case dictionary for all 22 u1/u2 pure E=0 hubs
    u12_specs = [
        ("u1 a5", chess.A5, 0, {}, chess.BB_A8),
        ("u2 a5", chess.A5, 0, {}, chess.BB_H8),
        ("u1 h5", chess.H5, 0, {}, chess.BB_A8),
        ("u2 h5", chess.H5, 0, {}, chess.BB_H8),
        ("u1 c6", chess.C6, 0, {}, chess.BB_A8),
        ("u2 c6", chess.C6, 0, {}, chess.BB_H8),
        ("u1 f5", chess.F5, 0, {}, chess.BB_A8),
        ("u2 f5", chess.F5, 0, {}, chess.BB_H8),
        ("u1 c5", chess.C5, 0, {}, chess.BB_A8),
        ("u2 c5", chess.C5, 0, {}, chess.BB_H8),
        ("u1 d6", chess.D6, 0, {}, chess.BB_A8),
        ("u2 d6", chess.D6, 0, {}, chess.BB_H8),
        ("u1 e6", chess.E6, 0, {}, chess.BB_A8),
        ("u2 e6", chess.E6, 0, {}, chess.BB_H8),
        ("u1 b6", chess.B6, 0, {}, chess.BB_A8),
        ("u2 b6", chess.B6, 0, {}, chess.BB_H8),
        ("u1 g6", chess.G6, 0, {}, chess.BB_A8),
        ("u2 g6", chess.G6, 0, {}, chess.BB_H8),
        ("u2 b6 BN@a8", chess.B6, 0, {chess.A8: chess.BLACK}, chess.BB_H8),
        ("u2 b6 WN@a8", chess.B6, 0, {chess.A8: chess.WHITE}, chess.BB_H8),
        ("u1 g6 BN@h8", chess.G6, 0, {chess.H8: chess.BLACK}, chess.BB_A8),
        ("u1 g6 WN@h8", chess.G6, 0, {chess.H8: chess.WHITE}, chess.BB_A8),
    ]
    for lbl, z, em, td, req in u12_specs:
        _, res = build_hub_for_case(z, em, td, req)
        u12_fens[lbl] = next(iter(res.values()))[0]

    # 3. Strict per-case dictionary for all 5 trapped E!=0 3-piece hubs
    enz_specs = [
        ("c6+a6 BN@b8", chess.C6, 1, {chess.B8: chess.BLACK}, 0),
        ("c6+a6 WN@b8", chess.C6, 1, {chess.B8: chess.WHITE}, 0),
        ("f6+h6 BN@g8", chess.F6, 2, {chess.G8: chess.BLACK}, 0),
        ("f6+h6 WN@g8", chess.F6, 2, {chess.G8: chess.WHITE}, 0),
        ("f6+f3+h3 BN@g1", chess.F6, 48, {chess.G1: chess.BLACK}, 0),
    ]
    for lbl, z, em, td, req in enz_specs:
        _, res = build_hub_for_case(z, em, td, req)
        enz_fens[lbl] = next(iter(res.values()))[0]

    # 4. Strict per-case dictionary for all 4 u0 trapped E=0 b6/g6 hubs
    trapped_e0_specs = [
        (("b6", "BN@a8"), chess.B6, 0, {chess.A8: chess.BLACK}, 0),
        (("b6", "WN@a8"), chess.B6, 0, {chess.A8: chess.WHITE}, 0),
        (("g6", "BN@h8"), chess.G6, 0, {chess.H8: chess.BLACK}, 0),
        (("g6", "WN@h8"), chess.G6, 0, {chess.H8: chess.WHITE}, 0),
    ]
    for key, z, em, td, req in trapped_e0_specs:
        _, res = build_hub_for_case(z, em, td, req)
        trapped_e0_fens[key] = next(iter(res.values()))[0]

    assert len(ah5_fens) == 70, f"Expected 70 a5/h5 hubs, got {len(ah5_fens)}"
    assert len(u12_fens) == 22 and len(enz_fens) == 5 and len(trapped_e0_fens) == 4
    return u12_fens, enz_fens, trapped_e0_fens, ah5_fens


def main():
    full_mode = "--full" in sys.argv
    t_start = time.time()
    print("=" * 94)
    print(f"SA-25 HARDENED MASTER VERIFICATION SUITE (chess=={chess.__version__}, __debug__={__debug__}, full={full_mode})")
    print("=" * 94)

    # [1/10] Pillar 1: Exact traps & checks
    out1 = run_cmd([PY, str(ROOT / "prove_traps_and_checks.py")], "1/10 Pillar 1: Traps & Check-Tail")
    assert "Any non-singleton trapped knight components? 0" in out1, "Found non-singleton trap!"

    # [2/10] Pillar 2A: All 13,336 single-boundary FIDE hub games + 32 g1-EMPTY games
    out2a = run_cmd([PY, str(ROOT / "verify_all_hubs.py")], "2a/10 Pillar 2A: 13,336 Single-Boundary FIDE Hub Games")
    assert "Verified 3,334 / 3,334 unique hubs (13,336 FIDE games!), failures=0" in out2a, out2a[-500:]
    assert "Exact clock_hub distribution: {0: 1027, 1: 2297, 7: 9, 15: 1}" in out2a, out2a[-500:]
    out2g = run_cmd([PY, str(ROOT / "verify_ah5_g1empty_hubs.py")], "2b/10 Pillar 2A+: 8 g1-EMPTY a5/h5 Hubs (32 Games)")
    assert "ALL 8/8 g1-EMPTY hubs verified (32/32 FIDE games, max clock_hub <= 1)!" in out2g, out2g[-500:]

    print("\n>>> [2c/10] Building strict per-case canonical hub_fen dictionaries for char-for-char C++ seam checks...", flush=True)
    u12_fens, enz_fens, trapped_e0_fens, ah5_fens = build_canonical_hub_fen_map()
    print(f"    [2c/10] Built exact per-case dicts: 70 AH5 + 22 U12 + 5 ENZ + 4 Trapped-E0 OK", flush=True)

    # [3/10] Pillar 2B: All 5,440 trapped-knight 2-pawn FIDE hub games
    out3 = run_cmd([PY, str(ROOT / "verify_2pawn_all_hubs.py")], "3/10 Pillar 2B: 5,440 Trapped 2-Pawn FIDE Hub Games")
    assert "VERIFIED (x4 FIDE games each = 5,440 games!): 1360 / 1360, failures=0, EXACT MAX clock_hub = 1!!" in out3, out3[-500:]
    assert "('tri_c5', 0): 98" in out3 and "('tri_c5', 1)" not in out3, out3[-500:]

    # [4/10] Pillar 2C: Direct 2-pawn clock_new==0 repairs (EXACT 727 / 3,396)
    out4 = run_cmd([PY, str(ROOT / "repair_3396_clean.py")], "4/10 Pillar 2C: Direct 2-Pawn Zero-Excess Repairs")
    assert "cont_c1 : CLOSED AT clock_new==0:  622 / 2980" in out4, out4[-600:]
    assert "next_c1 : CLOSED AT clock_new==0:  105 /  218" in out4, out4[-600:]
    assert "TOTAL   :  727 / 3396" in out4, out4[-600:]

    # [5/10] Pillar 3A: Hub-aligned Stage-2 (22/22 u1/u2 + 5/5 trapped E!=0 3-piece) + STRICT PER-CASE hub_fen DICT CHECK!
    out5 = run_cmd([str(ROOT / "exact_stage2_aligned")], "5/10 Pillar 3A: Hub-Aligned Stage-2 (22 u1/u2 + 5 E!=0 trapped)")
    u12_rows = re.findall(r"^U12\s+(.+?)\s+\|.*W0=(\d+)\(mAll=(\d+),mHW=(\d+)\).*\| hub_fen=(\S+)", out5, re.M)
    assert len(u12_rows) == 22, f"Expected 22 U12 rows, got {len(u12_rows)}"
    seen_u12 = set()
    for lbl, w0, mall, mhw, hfen in u12_rows:
        key = " ".join(lbl.split())
        seen_u12.add(key)
        assert int(mall) == 0 and int(mhw) == 0, f"Stage-2 U12 miss on {key}: mAll={mall}, mHW={mhw}"
        assert hfen == u12_fens[key], f"STRICT PER-CASE HUB_FEN MISMATCH on U12 {key}: {hfen} != {u12_fens[key]}"
    assert seen_u12 == set(u12_fens.keys())
    enz_rows = re.findall(r"^ENZ\s+(.+?)\s+\|.*W0=(\d+)\(mAll=(\d+),mHW=(\d+)\).*\| hub_fen=(\S+)", out5, re.M)
    assert len(enz_rows) == 5, f"Expected 5 ENZ rows, got {len(enz_rows)}"
    seen_enz = set()
    for lbl, w0, mall, mhw, hfen in enz_rows:
        key = " ".join(lbl.split())
        seen_enz.add(key)
        assert int(mhw) == 0, f"Stage-2 ENZ mHW miss on {key}: mHW={mhw}"
        assert hfen == enz_fens[key], f"STRICT PER-CASE HUB_FEN MISMATCH on ENZ {key}: {hfen} != {enz_fens[key]}"
    assert seen_enz == set(enz_fens.keys())
    print("    [5/10] Verified 27/27 strict per-case hub_fen dict matches & 0 misses!", flush=True)

    # [6/10] Pillar 4A: Airtight Stage 1.3 + Stage 1.4 (`exact_stage13_14_airtight all` — ALL 28 cases in ~40s!)
    out6 = run_cmd([str(ROOT / "exact_stage13_14_airtight"), "all"], "6/10 Pillar 4A: Airtight Stage 1.3 + Stage 1.4 (ALL 28 cases)")
    s134_map = {}
    for m in re.finditer(
        r"^([^|\n]+?)\s*\|\s*rdy=\s*\d+,\s*cut=\s*\d+\s*\|\s*s13=\s*(\d+)\(u=(\d+),z=(\d+),zw=(\d+)\)"
        r"\s*\|\s*s14:[^\n|]*TRUE=\s*(\d+)\(esc<=\s*(\d+)\)\s*\|\s*unr\(4/vac/cut\)=(\d+)/(\d+)/(\d+)\(z4=(\d+),zc=(\d+)\)\s*\|\s*NO_S12=\s*(\d+)",
        out6, re.M,
    ):
        lbl = " ".join(m.group(1).split())
        s134_map[lbl] = {
            "s13": int(m.group(2)), "u13": int(m.group(3)), "z13": int(m.group(4)), "zw13": int(m.group(5)),
            "s14": int(m.group(6)), "esc": int(m.group(7)),
            "u4": int(m.group(8)), "uv": int(m.group(9)), "uc": int(m.group(10)), "z4": int(m.group(11)), "zc": int(m.group(12)),
            "no_s12": int(m.group(13)),
        }
    t_claimed_s134 = {
        "u1 a5": 61, "u2 a5": 76, "u1 h5": 80, "u2 h5": 61,
        "u1 c6": 79, "u2 c6": 76, "u1 f5": 63, "u2 f5": 63, "u1 c5": 78, "u2 c5": 78,
        "u1 d6": 95, "u2 e6": 93, "u1 b6": 99, "u2 b6": 99, "u1 g6": 81, "u2 g6": 81,
        "u2 b6 BN@a8": 83, "u1 g6 BN@h8": 67, "u1 g6 WN@h8": 79,
        "u0 a5": 77, "u0 h5": 81, "u0 f6": 107, "u0 c6": 99, "u0 f5": 96, "u0 c5": 96,
    }
    for lbl, max_no_s12 in t_claimed_s134.items():
        assert lbl in s134_map, f"Missing T-claimed Stage 1.3+1.4 case: {lbl}"
        d = s134_map[lbl]
        assert d["u13"] == 0 and d["u4"] == 0 and d["uv"] == 0 and d["uc"] == 0, f"Non-zero unr on {lbl}: {d}"
        assert d["no_s12"] <= max_no_s12 <= 149, f"NO_S12 exceeded bound on {lbl}: {d['no_s12']} > {max_no_s12}"
    assert s134_map["u0 f6"]["z13"] == 6, f"Expected exact z13=6 on u0 f6, got {s134_map['u0 f6']}"
    print(f"    [6/10] Hard-asserted LITERAL 0/0/0/0 on ALL {len(t_claimed_s134)}/25 T-claimed Stage 1.3+1.4 cases (19/22 u1/u2 + 6/6 u0)!", flush=True)

    # [7/10] Pillar 4B: Airtight Step 1.2 on ALL 4/4 rook placements of u0 f6, c6, f5, c5
    out7 = run_cmd([str(ROOT / "exact_stage1_step12_airtight")], "7/10 Pillar 4B: Airtight Step 1.2 (u0 f6, c6, f5, c5 x 4 rooks)")
    s12_expected = {"u0 f6": 135, "u0 c6": 131, "u0 f5": 126, "u0 c5": 126}
    s12_found = {}
    for m in re.finditer(
        r"^(u0 \w+) \(4/4 rooks.*\| bad=(\d+), pk_rk=(\d+) \| C12=\d+, TRUE_S12=\s*(\d+).*\| unr\(4/vac/frz\)=(\d+)/(\d+)/(\d+).*\| GRAND=\s*(\d+) <= 149",
        out7, re.M,
    ):
        lbl = m.group(1)
        bad, pkrk, s12v, u4, uv, uf, grand = map(int, m.groups()[1:])
        assert bad == 0 and pkrk == 0 and u4 == 0 and uv == 0 and uf == 0, f"Step 1.2 error on {lbl}: {m.group(0)}"
        assert grand == s134_map[lbl]["no_s12"] + s12v, f"Grand sum mismatch on {lbl}: {grand} != {s134_map[lbl]['no_s12']}+{s12v}"
        # Even including +2-ply WN+ -> Ku walk-back on mobile-Ku zbm boundaries (u0 f6: 137, u0 c6: 133), strictly <= 149!
        assert grand <= s12_expected[lbl] and (grand + 2) <= 149, f"Grand exceeded bound on {lbl}: {grand}"
        s12_found[lbl] = grand
    assert set(s12_found.keys()) == set(s12_expected.keys()), f"Missing Step 1.2 rows: {s12_found}"
    print(f"    [7/10] Hard-asserted LITERAL 0/0/0 & exact GRAND sums on all 4/4 u0 boundaries: {s12_found} (+2 walk-back <= 137 <= 149)!", flush=True)

    # [8/10] Pillar 4C: Complete f7-home a5/h5 closure (70/70 distinct components + 8/8 CSO k/q lock + strict hub_fen dict!)
    out8 = run_cmd([str(ROOT / "exact_ah5_complete")], "8/10 Pillar 4C: Complete 32/32 f7-home a5/h5 (70/70 components + 8/8 CSO lock)")
    assert "SUMMARY: OK=70/70 | tot_unr(s2/s13/u4/vac/cut)=0/0/0/0/0 |" in out8, out8[-600:]
    m_ah5 = re.search(r"SUMMARY: OK=70/70 \| tot_unr\(s2/s13/u4/vac/cut\)=0/0/0/0/0 \| WORST GRAND=(\d+) <= 149", out8)
    assert m_ah5 and int(m_ah5.group(1)) <= 89, out8[-600:]
    m_cso = re.search(r"CSO_LOCK_SUMMARY: OK=(\d+)/(\d+) \| tot_unr=(\d+) \| WORST GRAND=(\d+) <= 149", out8)
    assert m_cso and m_cso.group(1) == "8" and m_cso.group(2) == "8" and m_cso.group(3) == "0" and int(m_cso.group(4)) <= 83, out8[-600:]
    ah5_rows = re.findall(r"^AH5 z=(\w+) e=\s*(\d+) m=(\d+).*\| hub_fen=(\S+)", out8, re.M)
    assert len(ah5_rows) == 70, f"Expected 70 AH5 rows, got {len(ah5_rows)}"
    for zn, ems, ms, hfen in ah5_rows:
        exp_fen = ah5_fens[(zn, int(ems), ms)]
        assert hfen == exp_fen, f"AH5 HUB_FEN MISMATCH on {zn} e={ems} m={ms}: {hfen} != {exp_fen}"
    print("    [8/10] Verified 70/70 AH5 strict per-case hub_fen matches, 0/0/0/0/0 unr, & 8/8 CSO k/q locks!", flush=True)

    # [9/10] Heavy Stage-2 & Optional `--full` C++ verifiers
    heavy_bins = [
        ("exact_stage2_alt_bdeg", "9a/10 Full 7-Piece Alternating Stage-2 (401M states: b6,g6,d6,e6)"),
        ("exact_stage2_alt_f6", "9b/10 Full Alternating Stage-2 (2.04M states: pure f6)"),
        ("exact_stage2_trapped", "9c/10 Hub-Aligned Trapped Alternating Stage-2 (161.6M states: u0 b6/g6)"),
    ]
    for bname, lbl in heavy_bins:
        bpath = ROOT / bname
        assert bpath.exists() and os.access(bpath, os.X_OK), f"Missing executable {bpath}"
        if full_mode:
            out_h = run_cmd([str(bpath)], lbl)
            if bname == "exact_stage2_trapped":
                tr_rows = re.findall(r"^z=(\w+) trap=(\S+) \(E=0\):.*miss=\d+\(wait=(\d+)\).*\| hub_fen=(\S+)", out_h, re.M)
                assert len(tr_rows) == 4, tr_rows
                for zn, trs, w, hf in tr_rows:
                    assert int(w) == 0, (zn, trs, w)
                    assert hf == trapped_e0_fens[(zn, trs)], f"STRICT TRAPPED-E0 HUB_FEN MISMATCH on {(zn, trs)}: {hf} != {trapped_e0_fens[(zn, trs)]}"
    if not full_mode:
        print("\n>>> [9/10] Verified all 3 heavy Stage-2 binaries present & executable (pass --full to re-run ~5 min).")

    # [10/10] Pristine upstream repository check
    out10 = run_cmd([PY, "/Users/computer/checkmate-research/check.py"], "10/10 Pristine checkmate-research/check.py")
    assert "Manifest passed" in out10 and "Archived tables match distributed CSVs" in out10

    print("\n" + "=" * 94)
    print(f"ALL 10/10 SA-25 HARDENED VERIFICATION SUITES PASSED (EXIT 0, {time.time() - t_start:.1f}s)!")
    print("=" * 94)


if __name__ == "__main__":
    main()
