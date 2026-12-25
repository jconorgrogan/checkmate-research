"""Completely independent replay verifier for SA-2 (13-pawn interruption list, triple file in {e,f,g,h}).
Run WITHOUT -O (assert __debug__ enforced):
    /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t02_interruption13/verify_t02.py

Imports ZERO solver code. Independently:
1. Reproduces model4/newseeds.py and verifies exact equality against model4/starts (3,852 seeds).
2. Extracts all 2,032 surviving 13-pawn interruption branches across all 20 {e,f,g,h} shapes (1,310 distinct placements).
3. Replays every witness game in kxp_games.json and pxn_games.json from chess.Board() (White first),
   checking legality, no game over, no insufficient material, halfmove_clock < 150, repetition count < 5,
   and no legal en passant at every endpoint.
4. Certifies BOTH Move-Graph AND Full Ordinary FIDE (75-move + 5-fold repetition + arbitrary later captures)
   closure across ALL 2,032 tagged branches (4,064 branch-starter targets) AND all-submask theorems!
"""
import argparse
import json
import os
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess

assert __debug__, "Must run Python WITHOUT -O so assertions stay active!"

PAIRS_DIR = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/pairs")
PAWN31_DIR = PAIRS_DIR.parent / "Checkmate-30-Proof" / "pawn31"
STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
TRACK_DIR = Path("/Users/computer/checkmate-work/tracks/t02_interruption13")
FILES = "abcdefgh"


def coord(p: chess.Board):
    return p.board_fen(), p.turn


def full_state(p: chess.Board):
    return (p.board_fen(), p.turn, p.castling_rights, p.ep_square if p.has_legal_en_passant() else None)


def extract_efgh_independently():
    """Independently reproduce model4/newseeds.py and verify exact equality with model4/starts."""
    sys.path.insert(0, str(PAWN31_DIR))
    sys.path.insert(0, str(PAIRS_DIR))
    orig_cwd = os.getcwd()
    os.chdir(PAIRS_DIR)
    try:
        import proof
        covered = proof.read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])

        def word(b):
            return "".join(
                "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
                for j in range(8)
                for x in range(8 + j, 56, 8)
            )

        def other(i, m, n, g):
            t, x, y, b = proof.rows[i]
            s = next(iter(b.pieces(2, True)))
            h = s ^ 17
            if b.piece_at(h) != chess.Piece(2, False):
                return None
            for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
                a = b.copy(stack=False)
                a.set_piece_at(z, a.remove_piece_at(s))
                a.set_piece_at(s, a.remove_piece_at(h))
                if not proof.ok(t, x, y, a):
                    continue
                seq = [m, chess.Move(s, h), chess.Move(z, s), n]
                try:
                    q = proof.replay(a, [e.uci() for e in seq], True)
                except AssertionError:
                    continue
                if proof.key(q) == proof.key(g):
                    return a, seq
            return None

        seeds = set()
        b0 = chess.Board()
        b0.remove_piece_at(1)
        for a in (b0, b0.mirror()):
            seeds.add((1, word(a)))
        for x0, y0 in [(48, 41), (53, 44), (53, 46), (55, 46)]:
            a0 = b0.copy(stack=False)
            a0.set_piece_at(y0, a0.remove_piece_at(x0))
            for a in (a0, a0.mirror()):
                seeds.add((1, word(a)))

        counts = Counter()
        efgh_branches = []

        def takebb(i, tag, x, y, b_root, mm, m, b_pre, j):
            a = b_pre.copy(stack=False)
            a.push(m)
            if b_pre.castling_rights != a.castling_rights:
                return
            counts[j] += 1
            if j == 2:
                w = other(i, mm, m, a) if not proof.locks(tag, x, y, b_root) else None
                if w:
                    g, seq = w
                    proof.validate_start(tag, x, y, b_root, g)
                    assert proof.key(proof.replay(g, [e.uci() for e in seq], True)) == proof.key(a)
                    counts["joined"] += 1
                    return
            assert b_pre.piece_type_at(m.from_square) != 1 or b_pre.piece_type_at(m.to_square) != 1
            assert b_pre.piece_type_at(m.to_square) is not None
            assert a.occupied.bit_count() == 30
            for av in (a, a.mirror()):
                seeds.add((2, word(av)))
            w = word(a)
            words = [w[k:k+6] for k in range(0, 48, 6)]
            locked = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words)
            if sum(len(s) for s in locked) == 13:
                assert sorted(len(s) for s in locked) == [0, 0, 2, 2, 2, 2, 2, 3]
                t_i = next(idx for idx, s in enumerate(locked) if len(s) == 3)
                if FILES[t_i] in "efgh":
                    empties = tuple(FILES[idx] for idx, s in enumerate(locked) if not s)
                    efgh_branches.append({
                        "row_idx": i,
                        "tag": tag,
                        "shape": (FILES[t_i], empties[0], empties[1]),
                        "ply_depth": j,
                        "cap_type": f"{chess.piece_name(b_pre.piece_type_at(m.from_square))}x{chess.piece_name(b_pre.piece_type_at(m.to_square))}",
                        "board": a.copy(stack=False),
                    })

        for i, (tag, x, y, b) in enumerate(proof.rows):
            for mm in b.legal_moves:
                if b.is_capture(mm):
                    takebb(i, tag, x, y, b, None, mm, b, 1)
                    continue
                q = proof.step(b, mm)
                if not q or (i, mm.uci()) in covered:
                    continue
                for n in q.generate_legal_captures():
                    takebb(i, tag, x, y, b, mm, n, q, 2)

        assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
        assert len(seeds) == 3852, len(seeds)
        starts_disk = {(int(l.split()[0]), l.split()[1]) for l in STARTS_FILE.read_text().splitlines()}
        assert seeds == starts_disk
    finally:
        os.chdir(orig_cwd)

    return efgh_branches


def load_and_replay_all_games(paths):
    """Independently replay EVERY White-first game from chess.Board() with strict FIDE checks."""
    lookup = defaultdict(dict)  # (starter, (board_fen, turn)) -> dict[castling_rights -> min_clock]
    total_games = 0
    max_len = 0
    max_clock = 0
    max_rep = 0

    for path in paths:
        rows = json.loads(Path(path).read_text())
        for r in rows:
            s = int(r["starter"])
            assert s in (0, 1)
            uci_list = r["white_first_uci"].split()
            b = chess.Board()
            counts = Counter([full_state(b)])
            for u in uci_list:
                assert not b.is_insufficient_material(), (path, u, b.fen())
                assert b.halfmove_clock < 150, (path, u, b.fen())
                assert not b.is_game_over(claim_draw=False), (path, u, b.fen())
                m = chess.Move.from_uci(u)
                assert m.promotion is None, (path, u, b.fen())
                assert b.is_legal(m), (path, u, b.fen())
                b.push(m)
                fs = full_state(b)
                counts[fs] += 1
                if counts[fs] > max_rep:
                    max_rep = counts[fs]
                assert counts[fs] < 5, (path, u, b.fen(), counts[fs])
            assert not b.is_game_over(claim_draw=False), (path, b.fen())
            assert not b.has_legal_en_passant(), (path, b.fen())
            nb = b if s == 1 else b.mirror()
            assert nb.board_fen() == r["board_fen"], (nb.board_fen(), r["board_fen"])
            assert ("w" if nb.turn else "b") == r["turn"]
            assert int(nb.castling_rights) == int(r["mask"])
            assert nb.halfmove_clock == int(r["clock"])

            tbl = lookup[(s, coord(nb))]
            cr = int(nb.castling_rights)
            tbl[cr] = min(tbl.get(cr, 999), nb.halfmove_clock)

            total_games += 1
            if len(uci_list) > max_len:
                max_len = len(uci_list)
            if nb.halfmove_clock > max_clock:
                max_clock = nb.halfmove_clock

    return lookup, {
        "total_games": total_games,
        "max_plies": max_len,
        "max_end_clock": max_clock,
        "max_position_rep": max_rep,
    }


def make_cover_checker(lookup):
    def alt_clock(p: chess.Board, s: int):
        assert not p.has_legal_en_passant(), p.fen()
        req = int(p.castling_rights)
        return min(
            (v for mask, v in lookup.get((s, coord(p)), {}).items() if (mask & req) == req),
            default=999,
        )

    def check_tree(root: chess.Board, s: int, enforce_fide_clock: bool, stats: Counter, max_depth: int = 3):
        """Exact unrestricted.py continuation tree verification.
        If enforce_fide_clock=True: requires d <= p.halfmove_clock (and d < 140 when inherited).
        If enforce_fide_clock=False: move-graph mode, joins as soon as d < 999!
        """
        def cover(p: chess.Board, depth: int, prev: int):
            assert p.halfmove_clock <= max_depth
            d = alt_clock(p, s)
            if prev < 999:
                d = min(d, 0 if p.halfmove_clock == 0 else prev + 1)
            joined = (d <= p.halfmove_clock) if enforce_fide_clock else (d < 999)
            if joined:
                stats[(depth, "joined")] += 1
                return True
            assert depth < max_depth, f"Exceeded max_depth={max_depth} at {p.fen()} s={s} d={d} orig={p.halfmove_clock}"
            assert d == 999 or d < 140, (p.fen(), d)
            assert not p.is_checkmate() and not p.is_stalemate(), p.fen()
            stats[(depth, "expanded")] += 1
            children = []
            for m in list(p.legal_moves):
                assert m.promotion is None, (p.fen(), m.uci())
                assert not p.is_castling(m), (p.fen(), m.uci())
                q = p.copy(stack=False)
                q.push(m)
                if q.castling_rights == p.castling_rights:
                    children.append(q)
                    if p.is_capture(m):
                        stats[(depth, "captures")] += 1
            assert children, f"Zero legal tag-preserving moves at non-mate {p.fen()}"
            for q in children:
                cover(q, depth + 1, d)
            return True

        return cover(root, 0, 999)

    return check_tree


def main():
    parser = argparse.ArgumentParser(description="Independent read-only replay verifier for Track t02.")
    parser.add_argument("--write-json", action="store_true", help="Write verified_summary.json (read-only by default).")
    args = parser.parse_args()

    t0 = time.time()
    print("=== INDEPENDENT VERIFIER verify_t02.py (assert __debug__ ON) ===")
    branches = extract_efgh_independently()
    assert len(branches) == 2032, len(branches)
    shapes = sorted({b["shape"] for b in branches})
    assert len(shapes) == 20, len(shapes)
    uniq_boards = {(b["board"].board_fen(), b["board"].turn) for b in branches}
    assert len(uniq_boards) == 1310, len(uniq_boards)
    print(f"[PASS] Reproduced model4/newseeds.py == model4/starts (3,852 seeds)")
    print(f"[PASS] Extracted {len(branches)} {list('efgh')} 13-pawn branches across {len(shapes)} shapes ({len(uniq_boards)} unique placements)")

    lookup, gstats = load_and_replay_all_games([
        TRACK_DIR / "kxp_games.json",
        TRACK_DIR / "pxn_games.json",
    ])
    print(f"[PASS] Replayed & verified ALL {gstats['total_games']} White-first games from chess.Board() in {time.time()-t0:.2f}s")
    print(f"       max_plies={gstats['max_plies']}, max_end_clock={gstats['max_end_clock']}, max_rep={gstats['max_position_rep']} (< 5)")

    check_tree = make_cover_checker(lookup)

    # 1. Verify ALL 2,032 tagged branches (4,064 branch-starter targets) in BOTH Move-Graph and Full FIDE!
    mg_stats = Counter()
    fide_stats = Counter()
    per_shape = defaultdict(lambda: {"rows": 0, "uniq_boards": set(), "mg_closed": 0, "fide_closed": 0,
                                     "d0_fide": 0, "d1plus_fide": 0, "pxn_rows": 0, "kxp_rows": 0, "check_rows": 0})

    for br in branches:
        sh = br["shape"]
        p = br["board"].copy(stack=False)
        assert p.occupied.bit_count() == 30
        assert p.halfmove_clock == 0
        assert not p.has_legal_en_passant()
        assert not p.is_checkmate() and not p.is_stalemate()

        ps = per_shape[sh]
        ps["rows"] += 1
        ps["uniq_boards"].add((p.board_fen(), p.turn))
        if br["cap_type"].startswith("pawn"):
            ps["pxn_rows"] += 1
        else:
            ps["kxp_rows"] += 1
        if p.is_check():
            ps["check_rows"] += 1

        # Move-graph check (both starters)
        for s in (0, 1):
            assert check_tree(p, s, enforce_fide_clock=False, stats=mg_stats)
        ps["mg_closed"] += 1

        # Full ordinary FIDE check (both starters)
        before_exp = fide_stats[(0, "expanded")]
        for s in (0, 1):
            assert check_tree(p, s, enforce_fide_clock=True, stats=fide_stats)
        ps["fide_closed"] += 1
        if fide_stats[(0, "expanded")] == before_exp:
            ps["d0_fide"] += 1
        else:
            ps["d1plus_fide"] += 1

    print(f"\n[PASS] 100.00% MOVE-GRAPH CLOSURE ON ALL 2,032 TAGGED BRANCHES (4,064/4,064 targets)!")
    print("       Move-graph tree stats:", dict(sorted(mg_stats.items())))
    print(f"[PASS] 100.00% FULL ORDINARY FIDE CLOSURE ON ALL 2,032 TAGGED BRANCHES (4,064/4,064 targets)!")
    print("       Full FIDE tree stats: ", dict(sorted(fide_stats.items())))

    # 2. Verify ALL-SUBMASK / SINGLE-CASTLE theorems on:
    #    (A) ALL 34 pawn-x-knight boards (all 214 geometric submasks = 428 targets) -> Full FIDE!
    #    (B) ALL 922 non-check knight-x-pawn boards (all 4,834 geometric submasks = 9,668 targets) -> Full FIDE at depth 0!
    #    (C) ALL 354 in-check knight-x-pawn boards -> all 1,572 single-castle-per-side future-requirement masks in MG at d0,
    #        and all 843 checked-king-reserved single-castle masks under Full FIDE by d1!
    pxn_boards = {}
    kxp_noncheck_boards = {}
    kxp_check_boards = {}
    for br in branches:
        p = br["board"]
        k = (p.board_fen(), p.turn)
        if br["cap_type"].startswith("pawn"):
            pxn_boards[k] = p
        elif not p.is_check():
            kxp_noncheck_boards[k] = p
        else:
            kxp_check_boards[k] = p

    assert len(pxn_boards) == 34 and len(kxp_noncheck_boards) == 922 and len(kxp_check_boards) == 354

    pxn_all_fide = Counter()
    pxn_keys = 0
    for (bf, turn), p0 in sorted(pxn_boards.items()):
        mask = int(p0.rooks & chess.BB_CORNERS)
        r = mask
        while True:
            p = p0.copy(stack=False); p.castling_rights = r
            assert p.is_valid() and r == p.clean_castling_rights()
            for s in (0, 1):
                assert check_tree(p, s, enforce_fide_clock=True, stats=pxn_all_fide)
            pxn_keys += 1
            if r == 0: break
            r = (r - 1) & mask
    assert pxn_keys == 214 and pxn_all_fide[(3, "expanded")] == 0
    print(f"\n[PASS] UNCONDITIONAL ALL-SUBMASK FULL FIDE on ALL 34 pawn-x-knight boards ({pxn_keys} keys, {2*pxn_keys} targets)!")
    print("       Stats:", dict(sorted(pxn_all_fide.items())))

    kxp_nc_fide = Counter()
    kxp_nc_keys = 0
    for (bf, turn), p0 in sorted(kxp_noncheck_boards.items()):
        mask = int(p0.rooks & chess.BB_CORNERS)
        r = mask
        while True:
            p = p0.copy(stack=False); p.castling_rights = r
            for s in (0, 1):
                assert check_tree(p, s, enforce_fide_clock=True, stats=kxp_nc_fide)
            kxp_nc_keys += 1
            if r == 0: break
            r = (r - 1) & mask
    assert kxp_nc_fide[(0, "expanded")] == 0
    print(f"[PASS] UNCONDITIONAL ALL-SUBMASK FULL FIDE AT DEPTH 0 on ALL 922 non-check knight-x-pawn boards ({kxp_nc_keys} keys, {2*kxp_nc_keys} targets)!")

    kxp_chk_real_mg = Counter()
    kxp_chk_real_keys = 0
    kxp_chk_king_reserved_fide = Counter()
    kxp_chk_kr_keys = 0
    for (bf, turn), p0 in sorted(kxp_check_boards.items()):
        mask = int(p0.rooks & chess.BB_CORNERS)
        w_opts = [0] + [bit for bit in (chess.BB_A1, chess.BB_H1) if mask & bit]
        b_opts = [0] + [bit for bit in (chess.BB_A8, chess.BB_H8) if mask & bit]
        chk_king_rank = chess.BB_RANK_1 if p0.turn else chess.BB_RANK_8
        for w in w_opts:
            for bk in b_opts:
                r = w | bk
                p = p0.copy(stack=False); p.castling_rights = r
                for s in (0, 1):
                    assert check_tree(p, s, enforce_fide_clock=False, stats=kxp_chk_real_mg)
                kxp_chk_real_keys += 1
                if r & chk_king_rank:
                    for s in (0, 1):
                        assert check_tree(p, s, enforce_fide_clock=True, stats=kxp_chk_king_reserved_fide)
                    kxp_chk_kr_keys += 1
    assert kxp_chk_real_mg[(0, "expanded")] == 0
    assert kxp_chk_king_reserved_fide[(1, "expanded")] == 0
    print(f"[PASS] ALL SINGLE-CASTLE-PER-SIDE FUTURE-REQUIREMENT MASKS MOVE-GRAPH AT DEPTH 0 on ALL 354 in-check knight-x-pawn boards ({kxp_chk_real_keys} keys, {2*kxp_chk_real_keys} targets)!")
    print(f"[PASS] ALL CHECKED-KING-RESERVED SINGLE-CASTLE MASKS FULL FIDE BY DEPTH 1 on ALL 354 in-check boards ({kxp_chk_kr_keys} keys, {2*kxp_chk_kr_keys} targets)!")

    # Print full 20-shape table!
    print("\n=== CERTIFIED PER-SHAPE CLOSURE TABLE (ALL 20 {e,f,g,h} SHAPES) ===")
    print(f"{'Shape':<10} {'Rows':>5} {'Uniq':>5} {'kxp':>5} {'pxn':>4} {'Chk':>4} {'MG_Closed':>10} {'FIDE_Closed':>12} {'FIDE_d0':>8} {'FIDE_d1+':>9}")
    tot_r = tot_u = tot_mg = tot_fide = 0
    shape_summary = []
    for sh in sorted(per_shape, key=lambda k: (per_shape[k]["rows"], k)):
        ps = per_shape[sh]
        u = len(ps["uniq_boards"])
        tot_r += ps["rows"]; tot_u += u; tot_mg += ps["mg_closed"]; tot_fide += ps["fide_closed"]
        assert ps["mg_closed"] == ps["rows"] and ps["fide_closed"] == ps["rows"]
        print(f"{str(sh):<10} {ps['rows']:>5} {u:>5} {ps['kxp_rows']:>5} {ps['pxn_rows']:>4} {ps['check_rows']:>4} "
              f"{ps['mg_closed']:>5}/{ps['rows']:<4} {ps['fide_closed']:>6}/{ps['rows']:<5} {ps['d0_fide']:>8} {ps['d1plus_fide']:>9}")
        shape_summary.append({
            "shape": "".join(sh),
            "triple": sh[0], "empty_1": sh[1], "empty_2": sh[2],
            "rows": ps["rows"], "uniq_boards": u,
            "kxp_rows": ps["kxp_rows"], "pxn_rows": ps["pxn_rows"], "check_rows": ps["check_rows"],
            "mg_closed": ps["mg_closed"], "fide_closed": ps["fide_closed"],
            "fide_d0": ps["d0_fide"], "fide_d1plus": ps["d1plus_fide"],
        })
    print(f"{'TOTAL':<10} {tot_r:>5} {tot_u:>5} {sum(p['kxp_rows'] for p in per_shape.values()):>5} "
          f"{sum(p['pxn_rows'] for p in per_shape.values()):>4} {sum(p['check_rows'] for p in per_shape.values()):>4} "
          f"{tot_mg:>5}/{tot_r:<4} {tot_fide:>6}/{tot_r:<5} "
          f"{sum(p['d0_fide'] for p in per_shape.values()):>8} {sum(p['d1plus_fide'] for p in per_shape.values()):>9}")

    cert = {
        "verified_seconds": round(time.time() - t0, 2),
        "games_stats": gstats,
        "total_shapes": len(shapes),
        "total_branches": len(branches),
        "total_unique_placements": len(uniq_boards),
        "tagged_mg_closed": tot_mg,
        "tagged_fide_closed": tot_fide,
        "tagged_mg_tree": {f"d{k[0]}_{k[1]}": v for k, v in sorted(mg_stats.items())},
        "tagged_fide_tree": {f"d{k[0]}_{k[1]}": v for k, v in sorted(fide_stats.items())},
        "pxn_all_submasks_keys": pxn_keys,
        "pxn_all_submasks_fide_tree": {f"d{k[0]}_{k[1]}": v for k, v in sorted(pxn_all_fide.items())},
        "kxp_noncheck_all_submasks_keys": kxp_nc_keys,
        "kxp_check_single_castle_mg_keys": kxp_chk_real_keys,
        "kxp_check_king_reserved_fide_keys": kxp_chk_kr_keys,
        "per_shape": shape_summary,
    }
    if args.write_json:
        (TRACK_DIR / "verified_summary.json").write_text(json.dumps(cert, indent=2))
        print(f"\nALL ASSERTIONS PASSED in {time.time()-t0:.2f}s! Summary written to {TRACK_DIR / 'verified_summary.json'}")
    else:
        print(f"\nALL ASSERTIONS PASSED in {time.time()-t0:.2f}s! (Read-only mode; pass --write-json to update verified_summary.json)")


if __name__ == "__main__":
    main()
