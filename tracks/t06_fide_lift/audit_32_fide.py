#!/usr/bin/env python3
"""
Exhaustive FIDE clock & repetition audit of Checkmate-32-Proof,
Checkmate-Starting-Order, and Checkmate-Castling.
"""
import csv
import io
import pathlib
import sys
import zipfile
from collections import Counter, defaultdict
from itertools import product
import chess

assert __debug__, "Must run without -O"

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CSO = BASE / "Checkmate-Starting-Order"
CC = BASE / "Checkmate-Castling"


def full_key(b: chess.Board):
    """Exact FIDE repetition identity: placement, turn, castling rights, effective EP square."""
    ep = b.ep_square if b.has_legal_en_passant() else None
    return (b.board_fen(), b.turn, b.castling_rights, ep)


def replay_stats(start_board: chess.Board, moves: list[str], reflect_moves: bool = False):
    """Replay moves and return board + FIDE statistics."""
    b = start_board.copy(stack=False)
    seen = Counter([full_key(b)])
    max_clock = b.halfmove_clock
    max_rep = 1
    had_game_over_before_end = False
    for idx, u in enumerate(moves):
        if b.is_game_over(claim_draw=False):
            had_game_over_before_end = True
        mv = chess.Move.from_uci(u)
        if reflect_moves:
            mv = chess.Move(mv.from_square ^ 56, mv.to_square ^ 56, mv.promotion)
        assert b.is_legal(mv), f"Illegal move {u} at ply {idx} in {b.fen()}"
        b.push(mv)
        if b.halfmove_clock > max_clock:
            max_clock = b.halfmove_clock
        k = full_key(b)
        seen[k] += 1
        if seen[k] > max_rep:
            max_rep = seen[k]
    return {
        "board": b,
        "end_clock": b.halfmove_clock,
        "max_clock": max_clock,
        "max_rep": max_rep,
        "len": len(moves),
        "game_over_before_end": had_game_over_before_end,
        "game_over_end": b.is_game_over(claim_draw=False),
        "has_legal_ep": b.has_legal_en_passant(),
    }


def start_board(turn_is_white: bool) -> chess.Board:
    b = chess.Board()
    b.turn = bool(turn_is_white)
    return b


def flip_uci(m: str) -> str:
    return "".join(str(9 - int(x)) if x.isdigit() else x for x in m)


def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p)
        if q != "0"
    )


def audit_cso():
    print("=" * 72)
    print("1. CHECKMATE-STARTING-ORDER (Tag 00: No Castling)")
    print("=" * 72)
    # 1a. 56 opening starts
    start_clocks = Counter()
    start_by_z = {}
    for z in [*range(32, 40), *range(41, 47)]:
        p = chess.square_name(z % 8 + 48)
        a = chess.square_name(z)
        short = [p + a]
        if z < 40:
            x = chess.square_name(z + 8)
            long_seq = [p + x, x + a]
        elif z == 45:
            long_seq = short + "e8f7 f7e6 e6d6 d6d5 d5e6 e6f7 f7e8".split()
        else:
            h, t = {41: ("c8", "a6"), 42: ("d8", "b6"), 43: ("c8", "e6"), 44: ("f8", "d6"), 46: ("f8", "h6")}[z]
            long_seq = short + [h + p, p + t, t + h]
        z_clocks = {}
        for first, turn in product([0, 1], repeat=2):
            upper = short if first != turn else long_seq
            n = len(upper) + first - turn
            lower = ["b1a3", "a3b1"] * (n // 2)
            line = [(upper if i % 2 == first else lower)[i // 2] for i in range(n + len(upper))]
            # reflect if first == 0 (Upper starts -> reflect to White-first)
            st = replay_stats(start_board(True), line, reflect_moves=(first == 0))
            assert st["max_clock"] < 150 and st["max_rep"] < 5 and not st["game_over_end"]
            start_clocks[st["end_clock"]] += 1
            z_clocks[(first, turn)] = (st["end_clock"], st["len"], st["max_rep"])
        start_by_z[chess.square_name(z)] = z_clocks
    print("56 seed openings end_clock distribution:", dict(sorted(start_clocks.items())))
    for sq, d in start_by_z.items():
        # Note: original boundary move ends with Lower (turn=1) to move.
        # first=0 (Upper), turn=1 -> direct (clock 0); first=1 (Lower), turn=1 -> opposite starter!
        opp_c = d[(1, 1)][0]
        dir_c = d[(0, 1)][0]
        print(f"  dest={sq}: direct(0->1) clock={dir_c}, opp(1->1) clock={opp_c}, all={ {k:v[0] for k,v in d.items()} }")

    # 1b. expected.log depths
    exp_lines = (CSO / "expected.log").read_text().splitlines()
    print("expected.log:", exp_lines[0])
    max_depth = 0
    total_targets = 0
    total_miss = 0
    for row in exp_lines[1:]:
        z, anchors, allstates, depth, targets, miss, _ = map(int, row.split())
        max_depth = max(max_depth, depth)
        total_targets += targets
        total_miss += miss
    print(f"  Total targets={total_targets:,}, BFS misses={total_miss:,}, max BFS quiet depth={max_depth}")

    # 1c. certificates.csv (2385 exceptions x 2 starters)
    cert_end_clocks = Counter()
    cert_max_clocks = 0
    cert_max_rep = 0
    cert_pair_max_clock = Counter()
    cert_pair_min_clock = Counter()
    cert_by_dest = defaultdict(Counter)
    with open(CSO / "certificates.csv") as f:
        rows = list(csv.reader(f))[1:]
    for row in rows:
        z = int(row[0])
        sq = chess.square_name(z)
        clocks = []
        for t in (0, 1):
            line = row[4 + t].split()
            st = replay_stats(start_board(True), line, reflect_moves=(t == 0))
            assert st["max_clock"] < 150 and st["max_rep"] < 5 and not st["game_over_end"]
            assert not st["has_legal_ep"]
            cert_end_clocks[st["end_clock"]] += 1
            cert_max_clocks = max(cert_max_clocks, st["max_clock"])
            cert_max_rep = max(cert_max_rep, st["max_rep"])
            clocks.append(st["end_clock"])
        cert_pair_max_clock[max(clocks)] += 1
        cert_pair_min_clock[min(clocks)] += 1
        cert_by_dest[sq][max(clocks)] += 1
    print(f"certificates.csv: {len(rows)} boards ({2*len(rows)} paths), max_clock_along={cert_max_clocks}, max_rep={cert_max_rep}")
    print("  All path end_clocks:", dict(sorted(cert_end_clocks.items())))
    print("  Per-board max(clock_0, clock_1):", dict(sorted(cert_pair_max_clock.items())))
    print("  Per-board min(clock_0, clock_1):", dict(sorted(cert_pair_min_clock.items())))
    for sq in sorted(cert_by_dest):
        print(f"    dest={sq}: max_clock dist = {dict(sorted(cert_by_dest[sq].items()))}")


def audit_castling_and_32():
    print("\n" + "=" * 72)
    print("2. CHECKMATE-CASTLING & CHECKMATE-32-PROOF")
    print("=" * 72)
    # 2a. Check all results/*/*.log
    max_pre_depth = 0
    max_post_depth = 0
    depth_by_tag_dest = {}
    for tag_dir in sorted((CC / "results").iterdir()):
        if not tag_dir.is_dir():
            continue
        tag = tag_dir.name
        pre = (tag_dir / "0.log").read_text().split()
        max_pre_depth = max(max_pre_depth, int(pre[2]))
        for logf in sorted(tag_dir.glob("*.log")):
            if logf.name == "0.log":
                continue
            vals = list(map(int, logf.read_text().split()))
            if not vals:
                continue
            z, anchors, allst, depth, tot, miss, _ = vals
            if depth > 0:
                max_post_depth = max(max_post_depth, depth)
                depth_by_tag_dest[(tag, z)] = depth
    print(f"Castling BFS logs: max pre depth={max_pre_depth}, max post-boundary depth={max_post_depth}")

    # 2b. Load forced.csv
    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]
    assert len(forced) == 465
    forced_clocks = Counter()
    forced_max_rep = 0
    for i, row in enumerate(forced):
        p, z, conf, uk, lk, s, bfen, moves_str = row
        s = int(s)
        seq = moves_str.split()
        # In forced.csv, moves are White-first!
        st = replay_stats(start_board(True), seq, reflect_moves=False)
        assert st["end_clock"] == 0, f"forced {i} end_clock={st['end_clock']}"
        forced_clocks[st["end_clock"]] += 1
        forced_max_rep = max(forced_max_rep, st["max_rep"])
    print(f"forced.csv (465 roots): ALL end_clock == 0! (dist={dict(forced_clocks)}, max_rep={forced_max_rep})")

    # Helper to get normalized root board (White=Lower to move)
    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    # 2c. continuations.csv (9462 first replies)
    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]
    assert len(cont) == 9462
    cont_stats = Counter()
    for case_s, mv_s, alt_s in cont:
        i = int(case_s)
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        orig_is_pawn = (b.piece_type_at(mv.from_square) == chess.PAWN)
        orig_clock = 0 if orig_is_pawn else 1
        alts = alt_s.split() if alt_s else []
        if not alts:
            cont_stats[("unpaired_by_after", orig_clock)] += 1
        else:
            # Check what the alternative suffix alts does (replayed forward onto a paired boundary a!)
            # Wait: alts[-1] is the last move reaching b+mv! Is it a pawn move?
            a = b.copy(stack=False)
            a.push(mv)
            # Check piece types of the retracted moves in alts
            last_mv = chess.Move.from_uci(alts[-1])
            # In a (after mv), piece at last_mv.to_square is the piece that made alts[-1]
            last_is_pawn = (a.piece_type_at(last_mv.to_square) == chess.PAWN)
            alt_tail_quiet = 0 if last_is_pawn else len(alts)
            if len(alts) == 2 and not last_is_pawn:
                # Check if alts[0] was a pawn move
                prev = a.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                first_mv = chess.Move.from_uci(alts[0])
                if prev.piece_type_at(first_mv.to_square) == chess.PAWN:
                    alt_tail_quiet = 1
            cont_stats[(f"paired_len{len(alts)}", f"orig_c={orig_clock}", f"alt_tail={alt_tail_quiet}")] += 1
    print("continuations.csv (9,462 replies from 465 forced roots):")
    for k, v in sorted(cont_stats.items()):
        print(f"  {k}: {v}")

    # 2d. triangle.csv (198 replies solved by slider circuit)
    with open(CC / "triangle.csv") as f:
        tri_rows = list(csv.reader(f))
    assert len(tri_rows) == 198
    tri_clocks = Counter()
    for case_s, mv_s, seq_s in tri_rows:
        i = int(case_s)
        z = int(forced[i][1])
        b_root = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        orig_clock = 0 if b_root.piece_type_at(mv.from_square) == chess.PAWN else 1
        # Pre-root board (undo Upper's boundary push z+8 -> z)
        pre = b_root.copy(stack=False)
        pre.set_piece_at(z + 8, pre.remove_piece_at(z))
        pre.turn = chess.BLACK  # wait: in triangle.py line 9: b.turn=True (Lower starts seq!)
        pre.turn = chess.WHITE
        seq = seq_s.split()
        st = replay_stats(pre, seq)
        tri_clocks[(orig_clock, st["end_clock"], st["len"], st["max_rep"])] += 1
    print("triangle.csv (198 replies): (orig_clock, new_clock, seq_len, max_rep) -> count:")
    for k, v in sorted(tri_clocks.items()):
        print(f"  {k}: {v}")

    # 2e. next.csv (second replies from the 187 unsettled)
    tri_set = {(int(r[0]), r[1]) for r in tri_rows}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
    assert len(one_set) == 187
    next_stats = Counter()
    with open(CC / "next.csv") as f:
        next_rows = list(csv.reader(f))
    for r in next_rows:
        i, m, n, alt_s = int(r[0]), r[1], r[2], r[3]
        if (i, m) not in one_set:
            continue
        b = root_board(i)
        m_mv = chess.Move.from_uci(m)
        m_is_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
        b.push(m_mv)
        n_mv = chess.Move.from_uci(n)
        n_is_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
        orig_clock = 0 if n_is_pawn else (1 if m_is_pawn else 2)
        b.push(n_mv)
        alts = alt_s.split() if alt_s else []
        if not alts:
            next_stats[("remaining_408", f"orig_c={orig_clock}", f"m_pawn={m_is_pawn}", f"n_pawn={n_is_pawn}")] += 1
        else:
            last_mv = chess.Move.from_uci(alts[-1])
            last_is_pawn = (b.piece_type_at(last_mv.to_square) == chess.PAWN)
            alt_tail_quiet = 0 if last_is_pawn else len(alts)
            if len(alts) == 2 and not last_is_pawn:
                prev = b.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                first_mv = chess.Move.from_uci(alts[0])
                if prev.piece_type_at(first_mv.to_square) == chess.PAWN:
                    alt_tail_quiet = 1
            next_stats[(f"paired_len{len(alts)}", f"orig_c={orig_clock}", f"alt_tail={alt_tail_quiet}")] += 1
    print("next.csv (3,699 second replies from 187 unsettled):")
    for k, v in sorted(next_stats.items()):
        print(f"  {k}: {v}")

    # 2f. Checkmate-32-Proof: twins + bridges (408 rows -> 816 games!)
    twins = {}
    twin_clocks = Counter()
    twin_max_rep = 0
    for line in (BASE / "twins").read_text().splitlines():
        parts = line.split()
        i, t, g = int(parts[0]), parts[1], parts[2:]
        twins[(i, t)] = g
        st = replay_stats(start_board(bool(int(t))), g)
        twin_clocks[(t, st["end_clock"], st["max_rep"])] += 1
        twin_max_rep = max(twin_max_rep, st["max_rep"])
    print(f"twins (110 prefixes): (starter, end_clock, max_rep) -> {dict(sorted(twin_clocks.items()))}")

    bridge_comparison = Counter()
    bridge_max_clock = 0
    bridge_max_rep = 0
    bridge_excess = []
    for line in (BASE / "bridges").read_text().splitlines():
        parts = line.split()
        i = int(parts[0])
        xy, m, n, bar, w, n2, v, yx, m2, zy = parts[1:]
        # Original game (from forced.csv) + [m, n]
        s_orig = int(forced[i][5])
        orig_seq_wf = forced[i][7].split()
        orig_seq_norm = orig_seq_wf if s_orig else [flip_uci(x) for x in orig_seq_wf]
        st_orig = replay_stats(start_board(bool(s_orig)), orig_seq_norm + [m, n])

        for t in ("0", "1"):
            seq = twins[(i, t)] + [w, n, v, yx, m, zy]
            st_new = replay_stats(start_board(bool(int(t))), seq)
            assert st_new["board"].board_fen() == st_orig["board"].board_fen()
            assert st_new["board"].turn == st_orig["board"].turn
            assert (st_new["board"].castling_rights & rights_mask(forced[i][0])) == rights_mask(forced[i][0])
            assert not st_new["has_legal_ep"] and not st_orig["has_legal_ep"]
            assert not st_new["game_over_end"] and not st_new["game_over_before_end"]
            bridge_max_clock = max(bridge_max_clock, st_new["max_clock"])
            bridge_max_rep = max(bridge_max_rep, st_new["max_rep"])
            is_opp = (int(t) != s_orig)
            bridge_comparison[(is_opp, st_orig["end_clock"], st_new["end_clock"], st_new["end_clock"] <= st_orig["end_clock"])] += 1
            if st_new["end_clock"] > st_orig["end_clock"]:
                bridge_excess.append((i, m, n, t, st_orig["end_clock"], st_new["end_clock"]))

    print(f"bridges (408 rows, 816 games): max_clock_along={bridge_max_clock}, max_rep={bridge_max_rep}")
    print("  (is_opposite_starter, orig_clock, new_clock, new<=orig) -> count:")
    for k, v in sorted(bridge_comparison.items()):
        print(f"    {k}: {v}")
    print(f"  Excess count (new_clock > orig_clock): {len(bridge_excess)}")


def audit_32_auxiliary():
    print("\n" + "=" * 72)
    print("3. CHECKMATE-32-PROOF AUXILIARY (remove, capture, last, direct, pseed)")
    print("=" * 72)
    # 3a. remove (56 -> 112)
    rem_clocks = Counter()
    rem_max_rep = 0
    for line in (BASE / "remove").read_text().splitlines():
        piece, s, t, *g = line.split()
        s = int(s)
        st = replay_stats(start_board(bool(1 - s)), g)
        rem_clocks[(piece[0], st["end_clock"], st["max_rep"])] += 1
        rem_max_rep = max(rem_max_rep, st["max_rep"])
    print(f"remove (56 base -> 112 combos): end_clock max={max(k[1] for k in rem_clocks)}, max_rep={rem_max_rep}")
    print("  end_clock dist:", dict(sorted(Counter(k[1] for k in rem_clocks for _ in range(rem_clocks[k])).items())))

    # 3b. capture (2,928 rows)
    cap_stats = Counter()
    cap_max_rep = 0
    cap_max_clock = 0
    for line in (BASE / "capture").read_text().splitlines():
        parts = line.split()
        i, h, m, t, *g = int(parts[0]), parts[1], parts[2], int(parts[3]), *parts[4:]
        q = g.index("/")
        # First part g[:q] reaches paired boundary (ends with pawn move -> clock=0!)
        # Second part g[q+1:] replays from paired boundary to target (ends with capture -> clock=0?!)
        st = replay_stats(start_board(bool(t)), g[:q] + g[q + 1 :])
        cap_stats[(st["end_clock"], len(g[q + 1 :]))] += 1
        cap_max_rep = max(cap_max_rep, st["max_rep"])
        cap_max_clock = max(cap_max_clock, st["max_clock"])
    print(f"capture (2,928 rows): max_clock={cap_max_clock}, max_rep={cap_max_rep}")
    print("  (end_clock, suffix_len_after_boundary) -> count:", dict(sorted(cap_stats.items())))

    # 3c. direct (54 rows -> 27 targets x 2 starters)
    dir_clocks = Counter()
    dir_max_rep = 0
    for line in (BASE / "direct").read_text().splitlines():
        parts = line.split()
        p, idx, s, *g = parts[0], parts[1], int(parts[2]), *parts[3:]
        st = replay_stats(start_board(bool(s)), g)
        dir_clocks[st["end_clock"]] += 1
        dir_max_rep = max(dir_max_rep, st["max_rep"])
    print(f"direct (54 paths for 27 targets): end_clock dist={dict(sorted(dir_clocks.items()))}, max_rep={dir_max_rep}")

    # 3d. pseed (528 rows -> 132 seeds x 4)
    ps_clocks = Counter()
    ps_max_rep = 0
    for line in (BASE / "pseed").read_text().splitlines():
        parts = line.split()
        s = int(parts[7])
        g = parts[9:]
        st = replay_stats(start_board(bool(s)), g)
        ps_clocks[st["end_clock"]] += 1
        ps_max_rep = max(ps_max_rep, st["max_rep"])
    print(f"pseed (528 paths): end_clock dist={dict(sorted(ps_clocks.items()))}, max_rep={ps_max_rep}")


if __name__ == "__main__":
    audit_cso()
    audit_castling_and_32()
    audit_32_auxiliary()
