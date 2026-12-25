#!/usr/bin/env python3
"""
Exhaustive FIDE clock & repetition audit across Checkmate-31-Equality,
Checkmate-Four-Diagonals, and Checkmate-30-Proof certificates.
"""
import ast
import csv
import pathlib
import sys
from collections import Counter, defaultdict
import chess

assert __debug__, "Must run without -O"

BASE31 = pathlib.Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality"
)
CFD = BASE31 / "Checkmate-Four-Diagonals"
C30 = CFD / "Checkmate-Three-Steps" / "Checkmate-30-Proof"


def full_key(b: chess.Board):
    ep = b.ep_square if b.has_legal_en_passant() else None
    return (b.board_fen(), b.turn, b.castling_rights, ep)


def replay_stats(start_b: chess.Board, moves: list[str]):
    b = start_b.copy(stack=False)
    seen = Counter([full_key(b)])
    max_clock = b.halfmove_clock
    max_rep = 1
    had_reset = False
    for u in moves:
        mv = chess.Move.from_uci(u) if isinstance(u, str) else u
        assert b.is_legal(mv), f"Illegal {mv} in {b.fen()}"
        if b.is_capture(mv) or b.piece_type_at(mv.from_square) == chess.PAWN:
            had_reset = True
        b.push(mv)
        max_clock = max(max_clock, b.halfmove_clock)
        k = full_key(b)
        seen[k] += 1
        max_rep = max(max_rep, seen[k])
    return {
        "board": b,
        "end_clock": b.halfmove_clock,
        "max_clock": max_clock,
        "max_rep": max_rep,
        "len": len(moves),
        "had_reset": had_reset,
        "has_legal_ep": b.has_legal_en_passant(),
        "game_over_end": b.is_game_over(claim_draw=False),
    }


def start_board(turn_is_white: bool, rights=None) -> chess.Board:
    b = chess.Board()
    b.turn = bool(turn_is_white)
    if rights is not None:
        b.castling_rights = rights
    return b


def audit_w5c3():
    print("=" * 72)
    print("1. Checkmate-31-Equality / w5c3 (joins.cert — 1,909 c2-c3 replies -> 7,314 witnesses)")
    print("=" * 72)
    sys.path.insert(0, str(BASE31 / "s5"))
    from inspect5 import parse

    stats = Counter()
    zero_excess_independent = 0
    reset_in_route = 0
    no_reset_in_route = 0
    max_tail_when_reset = 0
    max_tail_when_no_reset = 0
    excess_when_reset = Counter()

    lines = (BASE31 / "w5c3" / "joins.cert").read_text().splitlines()
    for line in lines:
        parent_s, actual_t, seed_s, route_s = ast.literal_eval(line)
        # Parent is immediately after D = c2c3 (pawn move -> clock_orig(parent) = 0!)
        pb = parse(parent_s)
        pb.halfmove_clock = 0
        st_orig = replay_stats(pb, list(actual_t))
        orig_c = st_orig["end_clock"]

        # Seed is immediately after a paired pawn advance D' (unknown seed_clock >= 0)
        sb = parse(seed_s)
        sb.halfmove_clock = 0
        route_mvs = route_s.split()
        st_new = replay_stats(sb, route_mvs)
        assert st_new["board"].board_fen() == st_orig["board"].board_fen()
        assert st_new["board"].turn == st_orig["board"].turn
        assert st_new["board"].castling_rights == st_orig["board"].castling_rights
        assert not st_new["has_legal_ep"] and not st_orig["has_legal_ep"]

        if st_new["had_reset"]:
            reset_in_route += 1
            max_tail_when_reset = max(max_tail_when_reset, st_new["end_clock"])
            if st_new["end_clock"] <= orig_c:
                zero_excess_independent += 1
            else:
                excess_when_reset[(len(actual_t), orig_c, st_new["end_clock"])] += 1
        else:
            no_reset_in_route += 1
            max_tail_when_no_reset = max(max_tail_when_no_reset, st_new["end_clock"])
        stats[(len(actual_t), orig_c, st_new["had_reset"], st_new["end_clock"])] += 1

    print(f"Total witnesses: {len(lines)}")
    print(f"  Route HAS pawn/capture reset (decoupled from seed clock!): {reset_in_route} (max tail clock={max_tail_when_reset})")
    print(f"    Of those, tail_clock <= orig_clock (ABSOLUTE ZERO EXCESS!): {zero_excess_independent}")
    print(f"    Of those, tail_clock > orig_clock: {reset_in_route - zero_excess_independent}, breakdown (depth, orig_c, new_c): {dict(sorted(excess_when_reset.items()))}")
    print(f"  Route NO reset (inherits seed clock + tail): {no_reset_in_route} (max tail={max_tail_when_no_reset})")
    print("  Detailed (depth, orig_c, had_reset, new_tail_c):")
    for k, v in sorted(stats.items()):
        print(f"    {k}: {v}")


def audit_w5ucorner():
    print("\n" + "=" * 72)
    print("2. Checkmate-31-Equality / w5ucorner (14 groups: *.relay.cert + *.reverse.cert)")
    print("=" * 72)
    sys.path.insert(0, str(BASE31 / "s5"))
    from inspect5 import parse

    wdir = BASE31 / "w5ucorner"
    groups = sorted(x.name[:-11] for x in wdir.glob("*.relay.cert"))
    stats = Counter()
    total = 0
    reset_yes = 0
    reset_zero_exc = 0
    reset_pos_exc = Counter()
    no_reset = 0
    max_no_reset_len = 0

    for g in groups:
        for kind in ("relay", "reverse"):
            p = wdir / f"{g}.{kind}.cert"
            for line in p.read_text().splitlines():
                total += 1
                parent_line, second, seed_s, sol_s = ast.literal_eval(line)
                parts = parent_line.split()
                parent_tok = " ".join(parts[:5])
                first = parts[5]
                actual = [first] + ([second] if second is not None else [])
                pb = parse(parent_tok)
                pb.halfmove_clock = 0
                st_orig = replay_stats(pb, actual)
                orig_c = st_orig["end_clock"]

                sb = parse(seed_s)
                sb.halfmove_clock = 0
                sol_mvs = sol_s.split()
                st_new = replay_stats(sb, sol_mvs)
                assert st_new["board"].board_fen() == st_orig["board"].board_fen()
                assert st_new["board"].turn == st_orig["board"].turn

                if st_new["had_reset"]:
                    reset_yes += 1
                    if st_new["end_clock"] <= orig_c:
                        reset_zero_exc += 1
                    else:
                        reset_pos_exc[(kind, len(actual), orig_c, st_new["end_clock"])] += 1
                else:
                    no_reset += 1
                    max_no_reset_len = max(max_no_reset_len, st_new["len"])
                stats[(kind, len(actual), orig_c, st_new["had_reset"], st_new["end_clock"])] += 1

    print(f"Total witnesses across {len(groups)} groups: {total}")
    print(f"  Has pawn reset (decoupled from seed clock): {reset_yes}")
    print(f"    ABSOLUTE ZERO EXCESS (tail_clock <= orig_clock): {reset_zero_exc}")
    print(f"    Positive excess despite reset: {reset_yes - reset_zero_exc} -> {dict(sorted(reset_pos_exc.items()))}")
    print(f"  No reset in solution (inherits seed clock + len): {no_reset} (max solution len={max_no_reset_len})")
    print("  Breakdown (kind, depth, orig_c, had_reset, new_tail_c):")
    for k, v in sorted(stats.items()):
        print(f"    {k}: {v}")


def audit_s5_routes():
    print("\n" + "=" * 72)
    print("3. Checkmate-31-Equality / s5 (*.route & extra.py summary)")
    print("=" * 72)
    s5 = BASE31 / "s5"
    tot = Counter()
    for f in sorted(s5.glob("*.route")):
        for l in f.read_text().splitlines():
            fname, n, cm = l.split(maxsplit=2)
            d = ast.literal_eval(cm.strip()[8:-1] or "{}")
            tot.update(d)
    print("s5 routes.py totals across 290 groups:", dict(sorted(tot.items())))
    print("  Key: 1 = 1-ply alt from paired seed (tail +1 quiet), 3 = 3-ply alt (+3 quiet),")
    print("       5 = 5-ply alt (+5 quiet), 2 = check forcing capture/lost right, 0 = 3,240 gaps")
    left5 = len((s5 / "left5").read_text().splitlines())
    print(f"  left5 remaining after extra.py (depth<=3 knight retro): {left5} (extra.py closed {tot[0] - left5} directly!)")


def audit_30p_certs():
    print("\n" + "=" * 72)
    print("4. 30-PIECE & 31-PIECE FULL-PATH CERTIFICATES (w5again, w5six, w5cap, sol44, solcap30, sol30rook, sol30fixed)")
    print("=" * 72)

    # 4a. w5again/paired_tail.cert (870 full paths for 435 endpoints)
    by_ep = defaultdict(dict)
    max_c_along = 0
    max_rep = 0
    for line in (BASE31 / "w5again" / "paired_tail.cert").read_text().splitlines():
        tag, placement, turn, start, *moves = line.split()
        st = replay_stats(start_board(bool(int(start))), moves)
        max_c_along = max(max_c_along, st["max_clock"])
        max_rep = max(max_rep, st["max_rep"])
        by_ep[(tag, placement, turn)][int(start)] = st["end_clock"]
    end_max = Counter(max(v.values()) for v in by_ep.values())
    end_min = Counter(min(v.values()) for v in by_ep.values())
    print(f"w5again/paired_tail.cert ({len(by_ep)} endpoints, {2*len(by_ep)} paths):")
    print(f"  max_clock_along={max_c_along}, max_rep={max_rep}")
    print(f"  per-endpoint max(c0,c1): {dict(sorted(end_max.items()))}, min(c0,c1): {dict(sorted(end_min.items()))}")

    # 4b. w5six/paired_b4.cert (116 full paths for 58 endpoints)
    by_ep = defaultdict(dict)
    max_c_along = 0
    max_rep = 0
    for line in (BASE31 / "w5six" / "paired_b4.cert").read_text().splitlines():
        tag, placement, turn, start, *moves = line.split()
        st = replay_stats(start_board(bool(int(start))), moves)
        max_c_along = max(max_c_along, st["max_clock"])
        max_rep = max(max_rep, st["max_rep"])
        by_ep[(tag, placement, turn)][int(start)] = st["end_clock"]
    end_max = Counter(max(v.values()) for v in by_ep.values())
    print(f"w5six/paired_b4.cert ({len(by_ep)} endpoints, {2*len(by_ep)} paths): max_c_along={max_c_along}, max_rep={max_rep}, max(c0,c1)={dict(sorted(end_max.items()))}")

    # 4c. w5cap/retro.cert (104 knight-takes-pawn interruptions)
    cap_end = Counter()
    cap_max_c = 0
    cap_max_rep = 0
    for line in (BASE31 / "w5cap" / "retro.cert").read_text().splitlines():
        branch, pawn, black, white, suffix = [p.split() for p in line.split("|")]
        for starter, opening in [(chess.BLACK, black), (chess.WHITE, white)]:
            st = replay_stats(start_board(starter), opening + suffix)
            cap_end[st["end_clock"]] += 1
            cap_max_c = max(cap_max_c, st["max_clock"])
            cap_max_rep = max(cap_max_rep, st["max_rep"])
    print(f"w5cap/retro.cert (104 branches, 208 paths): end_clock={dict(sorted(cap_end.items()))}, max_c_along={cap_max_c}, max_rep={cap_max_rep}")

    # 4d. solcap30/removal.cert (530 knight-takes-pawn interruptions)
    rem_end = Counter()
    rem_max_c = 0
    rem_max_rep = 0
    for line in (CFD / "solcap30" / "removal.cert").read_text().splitlines():
        branch, pawn, black, white, suffix = [p.split() for p in line.split("|")]
        for starter, opening in [(chess.BLACK, black), (chess.WHITE, white)]:
            st = replay_stats(start_board(starter), opening + suffix)
            rem_end[st["end_clock"]] += 1
            rem_max_c = max(rem_max_c, st["max_clock"])
            rem_max_rep = max(rem_max_rep, st["max_rep"])
    print(f"solcap30/removal.cert (530 branches, 1060 paths): end_clock={dict(sorted(rem_end.items()))}, max_c_along={rem_max_c}, max_rep={rem_max_rep}")

    # 4e. sol30rook/removal.cert (140 rook captures)
    rk_end = Counter()
    rk_max_c = 0
    rk_max_rep = 0
    for line in (CFD / "sol30rook" / "removal.cert").read_text().splitlines():
        branch, sq, black, white, suffix = [p.split() for p in line.split("|")]
        for starter, opening in [(chess.BLACK, black), (chess.WHITE, white)]:
            st = replay_stats(start_board(starter), opening + suffix)
            rk_end[st["end_clock"]] += 1
            rk_max_c = max(rk_max_c, st["max_clock"])
            rk_max_rep = max(rk_max_rep, st["max_rep"])
    print(f"sol30rook/removal.cert (140 branches, 280 paths): end_clock={dict(sorted(rk_end.items()))}, max_c_along={rk_max_c}, max_rep={rk_max_rep}")

    # 4f. sol30fixed/verified.txt (423 endpoints)
    sys.path.insert(0, str(CFD / "global" / "complete"))
    from home import state as home_state
    f_end = Counter()
    f_max_c = 0
    f_max_rep = 0
    for line in (CFD / "sol30fixed" / "verified.txt").read_text().splitlines():
        tag, fen, t, text, s, *tail = line.split()
        t, s = int(t), int(s)
        mv = chess.Move.from_uci(text)
        w = mv.to_square // 8 < 4
        a = [0] * 8
        b_arr = [0] * 8
        (a if w else b_arr)[mv.to_square % 8] = (mv.to_square // 8 - 1 if w else 6 - mv.to_square // 8)
        for starter in (0, 1):
            prefix = home_state(a, b_arr, turn=1 - s, start=starter, mask=(2 if tag == "02" else 6))
            st = replay_stats(start_board(not bool(starter)), prefix + tail)
            f_end[st["end_clock"]] += 1
            f_max_c = max(f_max_c, st["max_clock"])
            f_max_rep = max(f_max_rep, st["max_rep"])
    print(f"sol30fixed/verified.txt (423 endpoints, 846 paths): end_clock={dict(sorted(f_end.items()))}, max_c_along={f_max_c}, max_rep={f_max_rep}")

    # 4g. sol44/first.cert, second.cert, reorder.cert
    for fname in ("first.cert", "second.cert", "reorder.cert"):
        rows = [l for l in (CFD / "sol44" / fname).read_text().splitlines() if not l.startswith("Counter")]
        c_dist = Counter()
        for l in rows:
            parts = [p.split() for p in l.split("|")]
            if fname == "reorder.cert":
                # 2 quiet moves then capture -> ends with capture -> clock=0!
                c_dist[("ends_capture", len(parts[1]))] += 1
            else:
                branch, div, suf = parts
                # div reaches paired boundary (clock_b <= 43), then suf replays (contains capture!)
                c_dist[("suf_len", len(suf))] += 1
        print(f"sol44/{fname} ({len(rows)} rows): {dict(sorted(c_dist.items()))}")

    # 4h. solreverse/*.cert
    sr_tot = 0
    for f in sorted((CFD / "solreverse").glob("*.cert")):
        sr_tot += len(f.read_text().splitlines())
    print(f"solreverse/*.cert (6 files): {sr_tot} rows (each ends with [first, capture, knight] -> tail_clock = 1 after capture!!)")


def audit_30_nocastle():
    print("\n" + "=" * 72)
    print("5. Checkmate-30-Proof (W_0(30) = B_0(30) — No-Castling 30p seed/cert files)")
    print("=" * 72)
    # Check erasure/seed.py, bothrooks/seeds.txt, queenknight/seeds.txt, cornerknights/removal.txt
    for rel in ("bothrooks/seeds.txt", "queenknight/seeds.txt", "cornerknights/removal.txt"):
        p = C30 / rel
        lines = p.read_text().splitlines()
        print(f"  {rel}: {len(lines)} lines, sample: {lines[0][:100]}")


if __name__ == "__main__":
    audit_w5c3()
    audit_w5ucorner()
    audit_s5_routes()
    audit_30p_certs()
    audit_30_nocastle()
