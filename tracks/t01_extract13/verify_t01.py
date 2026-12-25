"""Independent, zero-trust replay verifier for SA-1 (13-pawn interruption branches, triple in {a, b, c, d}).

Verification principles:
- NEVER imports any solver module from `tracks/t01_extract13/`.
- Enforces `assert __debug__` (must run Python WITHOUT -O).
- Stage 1: Independently reproduces `model4/newseeds.py` directly from read-only `extracted/`
  (`pairs/`, `pawn31/`, `model4/starts`), asserting exact byte-for-byte agreement (`counts ==
  {1: 4513, 2: 22552, 'joined': 16582}`, `len(seeds) == 3852`, `10,483` surviving 2-capture
  branches) and re-extracting all 13-pawn `[0,0,2,2,2,2,2,3]` branches with triple in {a,b,c,d}.
- Stage 2: Reads ONLY the flat metadata-free raw game table `t01_games.csv` (`starter,white_first_uci`),
  replays EVERY game from standard `chess.Board()`, asserting legality, no insufficient material,
  no premature `is_game_over(claim_draw=False)`, `halfmove_clock < 150`, and no 5-fold repetition.
  Builds the exact replayed lookup table `(starter, board_fen, turn, ep_sq) -> {castling_rights: min_clock}`.
- Stage 3: Runs the exact `unrestricted.py`-style exhaustive continuation tree checker on ALL 2,159
  ABCD branches x BOTH starters (`4,318` pairs), verifying BOTH:
    (a) Move-Graph closure (`d < 999`)
    (b) Ordinary FIDE Chess closure (`d <= p.halfmove_clock`, automatic draws respected, no castling
        or premature checkmate/stalemate at expanded nodes, exact legal ep matching).
- Stage 4: Independently verifies Flagship `(a, b, d)` across ALL 15 distinct placements x ALL 50
  geometrically possible castling subsets x BOTH starters (`100` pairs) at Depth 0 (`clock == 0`).
- Stage 5: Audits unrestricted castling subsets (`r <= req_cr` AND `r <= rooks & BB_CORNERS`) across
  all 2,159 branches / 1,690 placements to report exact tag-exact vs unrestricted-mask scope.
"""
import csv
import json
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O (assertions must stay enabled)"

# Read-only reference paths
BASE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals")
STEPS = BASE / "Checkmate-Three-Steps"
PAIRS = STEPS / "pairs"
PAWN31 = STEPS / "Checkmate-30-Proof" / "pawn31"
MODEL4_STARTS = BASE / "model4" / "starts"
WING13_STARTS = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")

# Track directory
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")
GAMES_CSV = OUT_DIR / "t01_games.csv"

FILES = "abcdefgh"


def coord(p):
    return p.board_fen(), p.turn


def full_state(p):
    return coord(p) + (p.castling_rights, p.ep_square if p.has_legal_en_passant() else None)


def ep_key(p):
    return p.ep_square if p.has_legal_en_passant() else None


def pawn_word(b):
    return "".join(
        "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
        for j in range(8)
        for x in range(8 + j, 56, 8)
    )


def classify_13p_locked(b):
    """Exact 13-pawn locked structure check matching Wing-Checks/Thirteen:
    total 16 pawns? No: 15 or 16 pawns with file counts sorted == [0,0,2,2,2,2,2,3],
    actually 15 pawns total across 8 files with sorted file counts [0,0,2,2,2,2,2,3]
    (WAIT: 2*5 + 3 = 13 pawns? Let's count: 0+0+2+2+2+2+2+3 = 13 pawns? No: 13 LOCKED pawns!).
    Check exact pawn counts per file from the board itself!
    """
    # Exact file pawn counts for the 13-pawn locked structure:
    # A pawn on an otherwise-2-pawn file is locked iff the file has 1 white below 1 black.
    # A file with 3 pawns has 2 of one color and 1 of the other (either 122 or 112).
    # Actually let's compute the exact `n_locked` definition identically to Wing-Checks/Thirteen!
    file_pawns = []
    for f in range(8):
        col = []
        for r in range(1, 7):
            sq = r * 8 + f
            p = b.piece_at(sq)
            if p is not None and p.piece_type == c.PAWN:
                col.append((r, p.color))
        file_pawns.append(col)

    # Check locked pawns per file:
    # On each file, white pawns move UP (+rank) and black pawns move DOWN (-rank).
    # A white pawn is locked iff there is a black pawn above it on the same file.
    # A black pawn is locked iff there is a white pawn below it on the same file.
    n_locked = 0
    locked_counts = []
    for col in file_pawns:
        w_ranks = [r for r, color in col if color == c.WHITE]
        b_ranks = [r for r, color in col if color == c.BLACK]
        max_b = max(b_ranks) if b_ranks else -1
        min_w = min(w_ranks) if w_ranks else 99
        lc = sum(1 for r in w_ranks if r < max_b) + sum(1 for r in b_ranks if r > min_w)
        n_locked += lc
        locked_counts.append(lc)

    if n_locked != 13:
        return None
    assert sorted(locked_counts) == [0, 0, 2, 2, 2, 2, 2, 3], locked_counts
    triple_file = FILES[locked_counts.index(3)]
    empties = tuple(FILES[f] for f in range(8) if locked_counts[f] == 0)
    assert len(empties) == 2
    return (triple_file, empties[0], empties[1])


def stage1_reproduce_extraction():
    t0 = time.time()
    print("=" * 72)
    print("STAGE 1: Independent zero-trust reproduction of model4/newseeds.py")
    print("=" * 72)
    sys.path.insert(0, str(PAWN31))
    from replay import reservation
    from filter import key, step

    rows = []
    for line in (PAWN31 / "filter.log").read_text().splitlines()[2:]:
        t, x, y, fen = line.split()
        b = c.Board(fen + " w - - 0 1")
        b.castling_rights = reservation(t)
        rows.append((t, c.parse_square(x), c.parse_square(y), b))
    bad = {(t, x, y, key(b)) for t, x, y, b in rows}
    families = {tuple(l.split()[:3]) for l in (PAWN31 / "full.log").read_text().splitlines()}
    assert len(rows) == len(bad) == 1075
    assert len(families) == 138

    def ok(t, x, y, a):
        if a.piece_at(x) or not a.is_valid() or a.is_check():
            return False
        if x in (48, 55) and a.piece_type_at(x + 8) == 2:
            return False
        return (t, x, y, key(a)) not in bad

    def replay_seq(a, path, cap=False):
        p = a.copy(stack=False)
        for j, m in enumerate(path):
            n = c.Move.from_uci(m)
            assert p.is_legal(n) and p.is_capture(n) == (cap and j == len(path) - 1) and not p.is_castling(n)
            p.push(n)
        assert p.castling_rights == a.castling_rights and not p.has_legal_en_passant()
        return p

    def same_officers(b, a):
        assert a.turn and a.castling_rights == b.castling_rights
        for side in (False, True):
            for kind in range(1, 7):
                if kind == 2:
                    assert len(a.pieces(kind, side)) == len(b.pieces(kind, side))
                else:
                    assert a.pieces(kind, side) == b.pieces(kind, side)

    def validate_start(t, x, y, b, a):
        same_officers(b, a)
        assert (t, str(x % 8), str(y)) in families
        assert ok(t, x, y, a)
        assert not a.has_legal_en_passant()

    def locks(t, x, y, b):
        return any(b.piece_at(s) == c.Piece(2, False) for s in (0, 7, 23))

    covered = {}
    for name in ["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"]:
        for line in (PAIRS / name).read_text().splitlines():
            i, m, *z = line.split()
            i = int(i)
            if not z:
                continue
            assert (i, m) not in covered
            covered[i, m] = z

    seeds = set()

    def add_seed(s, b):
        assert b.occupied.bit_count() == 32 - s
        for a in (b, b.mirror()):
            seeds.add((s, pawn_word(a)))

    b0 = c.Board()
    b0.remove_piece_at(1)
    add_seed(1, b0)
    for x, y in [(48, 41), (53, 44), (53, 46), (55, 46)]:
        a = b0.copy(stack=False)
        a.set_piece_at(y, a.remove_piece_at(x))
        add_seed(1, a)

    def other(i, m, n, g):
        t, x, y, b = rows[i]
        s = next(iter(b.pieces(2, True)))
        h = s ^ 17
        if b.piece_at(h) != c.Piece(2, False):
            return None
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
            a = b.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(s))
            a.set_piece_at(s, a.remove_piece_at(h))
            if not ok(t, x, y, a):
                continue
            seq = [m, c.Move(s, h), c.Move(z, s), n]
            try:
                q = replay_seq(a, [e.uci() for e in seq], True)
            except AssertionError:
                continue
            if key(q) == key(g):
                return a, seq
        return None

    counts = Counter()
    surviving = []
    abcd_branches = []

    def takebb(i, tag, x, y, b, mm, m, j):
        a = b.copy(stack=False)
        a.push(m)
        if b.castling_rights != a.castling_rights:
            return
        counts[j] += 1
        if j == 2:
            p = rows[i][-1]
            w = other(i, mm, m, a) if not locks(tag, x, y, p) else None
            if w:
                g, seq = w
                validate_start(tag, x, y, p, g)
                assert key(replay_seq(g, [e.uci() for e in seq], True)) == key(a)
                counts["joined"] += 1
                return
        assert not (b.piece_type_at(m.from_square) == 1 and b.piece_type_at(m.to_square) == 1)
        assert b.piece_type_at(m.to_square) is not None
        add_seed(2, a)
        sh = classify_13p_locked(a)
        rec = {
            "row_idx": i,
            "tag": tag,
            "first_from": c.square_name(x),
            "first_to": c.square_name(y),
            "ply": j,
            "ply1_move": mm.uci() if mm is not None else m.uci(),
            "ply2_move": m.uci() if mm is not None else None,
            "board_fen": a.board_fen(),
            "turn": "w" if a.turn == c.WHITE else "b",
            "castling_rights": a.castling_rights,
            "has_ep": a.has_legal_en_passant(),
            "ep_sq": ep_key(a),
            "shape": sh,
        }
        surviving.append(rec)
        if sh is not None and sh[0] in "abcd":
            assert not a.has_legal_en_passant(), f"Root EP at {rec}"
            abcd_branches.append(rec)

    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                takebb(i, tag, x, y, b, None, mm, 1)
                continue
            q = step(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                takebb(i, tag, x, y, q, mm, n, 2)

    assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
    assert len(seeds) == 3852, len(seeds)
    assert len(surviving) == 10483, len(surviving)

    # Byte-for-byte check against BOTH model4/starts copies if present
    actual_lines = [f"{s} {w}" for s, w in sorted(seeds)]
    expected_lines = MODEL4_STARTS.read_text().splitlines()
    assert actual_lines == expected_lines, "Mismatch with Checkmate-Four-Diagonals/model4/starts!"
    if WING13_STARTS.exists():
        assert actual_lines == WING13_STARTS.read_text().splitlines(), "Mismatch with Wing-Checks/Thirteen/model4/starts!"

    # Also cross-check exact identity against saved branches_13p_abcd.json
    saved_abcd = json.load(open(OUT_DIR / "branches_13p_abcd.json"))
    assert len(abcd_branches) == len(saved_abcd) == 2159, (len(abcd_branches), len(saved_abcd))
    for k, (r1, r2) in enumerate(zip(abcd_branches, saved_abcd)):
        assert r1["row_idx"] == r2["row_idx"]
        assert r1["tag"] == r2["tag"]
        assert r1["board_fen"] == r2["board_fen"]
        assert r1["turn"] == r2["turn"]
        assert r1["castling_rights"] == r2["castling_rights"]
        assert r1["ep_sq"] == r2["ep_sq"]
        assert list(r1["shape"]) == r2["shape"]

    shapes = sorted({r["shape"] for r in abcd_branches})
    uniq_bt = len({(r["board_fen"], r["turn"]) for r in abcd_branches})
    uniq_full = len({(r["board_fen"], r["turn"], r["castling_rights"], r["ep_sq"]) for r in abcd_branches})
    print(f"  PASS: model4/starts byte-for-byte match ({len(seeds)} seeds)")
    print(f"  PASS: counts = {dict(counts)}, surviving = {len(surviving):,}")
    print(f"  PASS: 13-pawn ABCD branches = {len(abcd_branches):,} across {len(shapes)} shapes")
    print(f"        unique (board_fen, turn) = {uniq_bt:,}; unique (fen, turn, req_cr, ep) = {uniq_full:,}")
    print(f"  Stage 1 time: {time.time() - t0:.2f}s")
    return abcd_branches


def stage2_replay_games():
    t0 = time.time()
    print("\n" + "=" * 72)
    print(f"STAGE 2: Zero-trust replay of ALL raw games in {GAMES_CSV.name}")
    print("=" * 72)
    lookup = defaultdict(dict)
    n_games = 0
    max_plies = 0
    max_clock_seen = 0
    max_end_clock = 0
    max_rep_seen = 1
    n_rep_ge3 = 0
    n_clk_ge100 = 0
    n_end_ep = 0

    with open(GAMES_CSV) as f:
        for row in csv.DictReader(f):
            n_games += 1
            s = int(row["starter"])
            assert s in (0, 1)
            moves = row["white_first_uci"].split()
            assert moves, f"Empty game row {n_games}"
            b = c.Board()
            counts = Counter([full_state(b)])
            game_max_rep = 1
            for u in moves:
                assert not b.is_insufficient_material(), f"Insufficient material in game {n_games}"
                assert b.halfmove_clock < 150, f"75-move draw exceeded in game {n_games}: {b.halfmove_clock}"
                assert not b.is_game_over(claim_draw=False), f"Premature game over in game {n_games}"
                m = c.Move.from_uci(u)
                assert b.is_legal(m), f"Illegal move {u} in game {n_games}"
                b.push(m)
                if b.halfmove_clock > max_clock_seen:
                    max_clock_seen = b.halfmove_clock
                if b.halfmove_clock >= 100:
                    n_clk_ge100 += 1
                st = full_state(b)
                counts[st] += 1
                if counts[st] > game_max_rep:
                    game_max_rep = counts[st]
                assert counts[st] < 5, f"5-fold repetition in game {n_games}"
            assert not b.is_insufficient_material() and b.halfmove_clock < 150
            assert not b.is_game_over(claim_draw=False), f"Game {n_games} ended in game_over"

            if len(moves) > max_plies:
                max_plies = len(moves)
            if b.halfmove_clock > max_end_clock:
                max_end_clock = b.halfmove_clock
            if game_max_rep > max_rep_seen:
                max_rep_seen = game_max_rep
            if game_max_rep >= 3:
                n_rep_ge3 += 1

            norm = b if s == 1 else b.mirror()
            ek = ep_key(norm)
            if ek is not None:
                n_end_ep += 1
            table = lookup[(s, norm.board_fen(), norm.turn, ek)]
            table[norm.castling_rights] = min(table.get(norm.castling_rights, 999), norm.halfmove_clock)

    print(f"  PASS: Replayed and verified ALL {n_games:,} raw White-first games from chess.Board()")
    print(f"        Distinct normalized endpoints: {len(lookup):,}")
    print(f"        Max plies = {max_plies}, max halfmove_clock during play = {max_clock_seen}, max end clock = {max_end_clock}")
    print(f"        Max repetition = {max_rep_seen} (games with >=3-fold = {n_rep_ge3}, states with clk>=100 = {n_clk_ge100})")
    print(f"        Endpoints with legal en passant = {n_end_ep}")
    print(f"  Stage 2 time: {time.time() - t0:.2f}s")
    return lookup, {
        "n_games": n_games,
        "max_plies": max_plies,
        "max_clock_seen": max_clock_seen,
        "max_end_clock": max_end_clock,
        "max_rep_seen": max_rep_seen,
        "n_rep_ge3": n_rep_ge3,
        "n_clk_ge100": n_clk_ge100,
    }


def make_alt(lookup):
    def alt(p, s):
        ek = ep_key(p)
        table = lookup.get((s, p.board_fen(), p.turn, ek))
        if not table:
            return 999
        req = p.castling_rights
        best = 999
        for mask, clk in table.items():
            if (mask & req) == req and clk < best:
                best = clk
        return best
    return alt


def check_cover(alt, root_board, s, max_depth=3, require_fide=True, stop_on_open=False):
    """Exact unrestricted.py-style exhaustive continuation tree check.
    Returns (ok, max_depth_used, stats_counter, open_leaves_list).
    """
    S = Counter()
    max_d_used = 0
    open_leaves = []

    def cover(p, depth, prev, path):
        nonlocal max_d_used
        if stop_on_open and open_leaves:
            return
        assert p.halfmove_clock <= max_depth
        d = alt(p, s)
        if prev < 999:
            d = min(d, 0 if p.halfmove_clock == 0 else prev + 1)
        joined = (d <= p.halfmove_clock) if require_fide else (d < 999)
        if joined:
            S[(depth, "joined")] += 1
            if depth > max_d_used:
                max_d_used = depth
            return
        if depth >= max_depth or (d < 999 and d >= 140) or p.is_checkmate() or p.is_stalemate():
            S[(depth, "open")] += 1
            open_leaves.append((path, d, p.halfmove_clock))
            return
        S[(depth, "expanded")] += 1
        children = []
        for m in list(p.legal_moves):
            assert not p.is_castling(m), f"Castling legal at expanded node {p.fen()}: {m}"
            q = p.copy(stack=False)
            q.push(m)
            if q.castling_rights == p.castling_rights:
                children.append((m, q))
                if p.is_capture(m):
                    S[(depth, "captures")] += 1
        assert children, f"Dead-end node with no tag-preserving legal move: {p.fen()}"
        for m, q in children:
            cover(q, depth + 1, d, path + (m.uci(),))
            if stop_on_open and open_leaves:
                return

    cover(root_board, 0, 999, ())
    return (len(open_leaves) == 0, max_d_used, S, open_leaves)


def stage3_verify_all_2159(abcd_branches, lookup):
    t0 = time.time()
    print("\n" + "=" * 72)
    print("STAGE 3: Exhaustive verification of ALL 2,159 ABCD branches (x2 starters = 4,318 pairs)")
    print("=" * 72)
    alt = make_alt(lookup)

    shape_stats = defaultdict(lambda: {
        "branches": 0,
        "mg_closed": 0,
        "fide_closed": 0,
        "d0_fide0": 0,
        "d1_fide": 0,
        "d2_fide": 0,
        "d3_fide": 0,
        "max_depth_fide": 0,
        "max_depth_mg": 0,
    })

    total_S_fide = Counter()
    total_S_mg = Counter()
    tot_mg = 0
    tot_fide = 0
    depth_hist_fide = Counter()
    depth_hist_mg = Counter()
    failures = []

    for idx, br in enumerate(abcd_branches):
        sh = br["shape"]
        st = shape_stats[sh]
        st["branches"] += 1

        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p.castling_rights = br["castling_rights"]
        assert p.is_valid() and p.castling_rights == p.clean_castling_rights()
        assert not p.has_legal_en_passant()
        assert p.occupied.bit_count() == 30

        ok_mg_both = True
        ok_fide_both = True
        max_dm = 0
        max_df = 0
        for s in (0, 1):
            ok_m, dm, Sm, om = check_cover(alt, p, s, max_depth=3, require_fide=False)
            ok_f, df, Sf, of = check_cover(alt, p, s, max_depth=3, require_fide=True)
            total_S_mg += Sm
            total_S_fide += Sf
            if not ok_m:
                ok_mg_both = False
                failures.append(("MG", idx, s, br["row_idx"], br["tag"], sh, om[:3]))
            if not ok_f:
                ok_fide_both = False
                failures.append(("FIDE", idx, s, br["row_idx"], br["tag"], sh, of[:3]))
            if dm > max_dm:
                max_dm = dm
            if df > max_df:
                max_df = df

        if ok_mg_both:
            tot_mg += 1
            st["mg_closed"] += 1
            depth_hist_mg[max_dm] += 1
            st["max_depth_mg"] = max(st["max_depth_mg"], max_dm)
        if ok_fide_both:
            tot_fide += 1
            st["fide_closed"] += 1
            depth_hist_fide[max_df] += 1
            st["max_depth_fide"] = max(st["max_depth_fide"], max_df)
            st[f"d{max_df}_fide0" if max_df == 0 else f"d{max_df}_fide"] += 1

    print(f"\n  {'Shape':<14} {'Branches':>8} {'MG Closed':>10} {'FIDE Closed':>12} {'D0':>5} {'D1':>5} {'D2':>5} {'D3':>5} {'MaxD':>5}")
    print("  " + "-" * 73)
    for sh in sorted(shape_stats):
        st = shape_stats[sh]
        sh_str = f"({sh[0]}, {sh[1]}, {sh[2]})"
        print(
            f"  {sh_str:<14} {st['branches']:>8} {st['mg_closed']:>10} {st['fide_closed']:>12} "
            f"{st['d0_fide0']:>5} {st['d1_fide']:>5} {st['d2_fide']:>5} {st['d3_fide']:>5} {st['max_depth_fide']:>5}"
        )
    print("  " + "-" * 73)
    print(
        f"  {'TOTAL (25)':<14} {len(abcd_branches):>8} {tot_mg:>10} {tot_fide:>12} "
        f"{depth_hist_fide[0]:>5} {depth_hist_fide[1]:>5} {depth_hist_fide[2]:>5} {depth_hist_fide[3]:>5} {max(depth_hist_fide):>5}"
    )

    print("\n  FIDE continuation tree aggregate visits across all 4,318 (branch, starter) pairs:")
    for d in range(4):
        print(
            f"    depth {d}: joined={total_S_fide[(d, 'joined')]:>6,}, "
            f"expanded={total_S_fide[(d, 'expanded')]:>5,}, "
            f"captures={total_S_fide[(d, 'captures')]:>5,}, "
            f"open={total_S_fide[(d, 'open')]:>3}"
        )

    assert not failures, f"VERIFICATION FAILED on {len(failures)} cases: {failures[:5]}"
    assert tot_mg == len(abcd_branches) == 2159
    assert tot_fide == len(abcd_branches) == 2159
    assert total_S_fide[(3, "expanded")] == 0 and total_S_fide[(3, "open")] == 0
    print(f"\n  PASS: 2,159 / 2,159 (100.000%) closed in BOTH Move-Graph AND Ordinary FIDE Chess!")
    print(f"  Stage 3 time: {time.time() - t0:.2f}s")
    return shape_stats, depth_hist_mg, depth_hist_fide, total_S_fide


def stage4_verify_flagship_abd(abcd_branches, lookup):
    t0 = time.time()
    print("\n" + "=" * 72)
    print("STAGE 4: Flagship (a, b, d) — ALL 15 placements x ALL 50 geometric masks x 2 starters")
    print("=" * 72)
    alt = make_alt(lookup)
    abd_placements = sorted({(br["board_fen"], br["turn"]) for br in abcd_branches if br["shape"] == ("a", "b", "d")})
    assert len(abd_placements) == 15

    n_masks = 0
    n_pairs = 0
    n_d0_fide0 = 0
    for fen, turn in abd_placements:
        p = c.Board(fen + " " + turn + " - - 0 1")
        assert p.kings == (c.BB_E1 | c.BB_E8)
        mask = p.rooks & c.BB_CORNERS
        r = mask
        while True:
            n_masks += 1
            p.castling_rights = r
            assert p.is_valid() and r == p.clean_castling_rights()
            for s in (0, 1):
                n_pairs += 1
                clk = alt(p, s)
                assert clk == 0, f"Flagship (a,b,d) non-zero clock at {fen} {turn} r={r} s={s}: {clk}"
                n_d0_fide0 += 1
            if not r:
                break
            r = (r - 1) & mask

    assert n_masks == 50 and n_pairs == 100 and n_d0_fide0 == 100
    print(f"  PASS: Flagship (a, b, d): {len(abd_placements)}/15 placements, {n_masks}/50 geometric castling masks,")
    print(f"        {n_d0_fide0}/100 (mask, starter) pairs ALL closed at Depth 0 with halfmove_clock == 0!")
    print(f"  Stage 4 time: {time.time() - t0:.2f}s")


def stage5_audit_unrestricted_subsets(abcd_branches, lookup):
    t0 = time.time()
    print("\n" + "=" * 72)
    print("STAGE 5: Bonus audit — Unrestricted castling subsets (r <= req_cr and r <= rooks & corners)")
    print("=" * 72)
    alt = make_alt(lookup)

    # 5a: All subsets r <= req_cr for each of the 2,159 tagged branches
    sub_total = 0
    sub_fide = 0
    sub_mg = 0
    sub_open_branches = set()
    for idx, br in enumerate(abcd_branches):
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        mask = br["castling_rights"]
        r = mask
        while True:
            p.castling_rights = r
            sub_total += 1
            ok_m = all(check_cover(alt, p, s, max_depth=3, require_fide=False, stop_on_open=True)[0] for s in (0, 1))
            ok_f = all(check_cover(alt, p, s, max_depth=3, require_fide=True, stop_on_open=True)[0] for s in (0, 1))
            if ok_m:
                sub_mg += 1
            if ok_f:
                sub_fide += 1
            else:
                sub_open_branches.add((idx, br["row_idx"], br["tag"], br["shape"], r))
            if not r:
                break
            r = (r - 1) & mask

    # 5b: All geometrically possible masks r <= (rooks & corners) across all 1,690 distinct placements
    placements = sorted({(br["board_fen"], br["turn"]) for br in abcd_branches})
    geom_total = 0
    geom_d0_fide0 = 0
    geom_fide = 0
    geom_mg = 0
    for fen, turn in placements:
        p = c.Board(fen + " " + turn + " - - 0 1")
        mask = 0
        if p.piece_at(c.E1) == c.Piece(c.KING, c.WHITE):
            mask |= (p.rooks & p.occupied_co[c.WHITE] & (c.BB_A1 | c.BB_H1))
        if p.piece_at(c.E8) == c.Piece(c.KING, c.BLACK):
            mask |= (p.rooks & p.occupied_co[c.BLACK] & (c.BB_A8 | c.BB_H8))
        r = mask
        while True:
            p.castling_rights = r
            geom_total += 1
            if alt(p, 0) == 0 and alt(p, 1) == 0:
                geom_d0_fide0 += 1
                geom_fide += 1
                geom_mg += 1
            else:
                if all(check_cover(alt, p, s, max_depth=3, require_fide=False, stop_on_open=True)[0] for s in (0, 1)):
                    geom_mg += 1
                if all(check_cover(alt, p, s, max_depth=3, require_fide=True, stop_on_open=True)[0] for s in (0, 1)):
                    geom_fide += 1
            if not r:
                break
            r = (r - 1) & mask

    print(f"  Subsets r <= req_cr across 2,159 branches: MG={sub_mg:,}/{sub_total:,}, FIDE={sub_fide:,}/{sub_total:,} (open={len(sub_open_branches)})")
    if sub_open_branches:
        by_sh = Counter((sh, tag, r) for _, _, tag, sh, r in sub_open_branches)
        print(f"    Strict-subset open cases (non-tag-required): {dict(by_sh)}")
    print(f"  Full geometric masks r <= (rooks & corners) across {len(placements):,} placements:")
    print(f"    Depth-0 FIDE0 = {geom_d0_fide0:,}/{geom_total:,}, MG = {geom_mg:,}/{geom_total:,}, FIDE = {geom_fide:,}/{geom_total:,}")
    print(f"  Stage 5 time: {time.time() - t0:.2f}s")


def main():
    t_all = time.time()
    abcd_branches = stage1_reproduce_extraction()
    lookup, game_stats = stage2_replay_games()
    stage3_verify_all_2159(abcd_branches, lookup)
    stage4_verify_flagship_abd(abcd_branches, lookup)
    stage5_audit_unrestricted_subsets(abcd_branches, lookup)
    print("\n" + "=" * 72)
    print(f"ALL STAGES PASSED IN {time.time() - t_all:.2f}s! ZERO FAILURES.")
    print("=" * 72)


if __name__ == "__main__":
    main()
