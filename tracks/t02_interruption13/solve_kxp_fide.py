"""Upgrade ALL 1,276 unique knight-x-pawn boards from depth-0 move-graph closure
to 100% FULL ORDINARY FIDE closure (alt_clock <= orig_clock, zero 5-fold rep, zero 75-move draw)."""
import json
import time
from collections import Counter, defaultdict
from pathlib import Path
import chess

from solve_depth0 import (
    BRANCHES_FILE,
    OUT_DIR,
    load_remove,
    mirror_uci,
    full_key,
)
from solve_pxn_complete import (
    replay_norm,
    check_and_record,
    best_alt_clock,
    reverse_astar,
    build_launchpads,
)

assert __debug__


def build_kxp_launchpads():
    """Launchpads for depth-0 clock==0 parity flips on all 6 first-capture types!"""
    pads = build_launchpads()

    def reg(name, sw, s):
        moves = s.split()
        pads[(name, sw)] = (moves, replay_norm(moves, sw))

    # d7xe6 + 3-move Qd8-d7-d6-d8 (KQkq intact!)
    # White knights: g1f3, b1c3, f3e5, c3d5, d5e6? No: f3->g5->e6!
    # Trace: g1f3 b8a6 f3g5 a6c5 g5e6 d7e6 | b1a3 d8d7 a3b1 d7d6 b1a3 d6d8 a3b1!
    reg("d7e6_qd8_flip", True,
        "g1f3 b8a6 f3g5 a6c5 g5e6 d7e6 b1a3 d8d7 a3b1 d7d6 b1a3 d6d8")
    reg("d7e6_qd8_flip", False,
        "b8a6 g1f3 a6c5 f3g5 c5a6 g5e6 d7e6 b1a3 d8d7 a3b1 d7d6 b1a3 d6d8")

    # g7xh6 + 5-move Bf8-g7-f6-e5-g7-f8 WITHOUT moving Rh1 (KQkq intact!! White shuttles knight!)
    # Trace: g1f3 b8a6 f3e5 a6c5 e5g4 c5e4 g4h6 g7h6 | b1a3 f8g7 a3b1 g7f6 b1a3 f6e5 a3b1 e5g7 b1a3 g7f8
    reg("g7h6_bf8_KQkq", True,
        "g1f3 b8a6 f3e5 a6c5 e5g4 c5e4 g4h6 g7h6 "
        "b1a3 f8g7 a3b1 g7f6 b1a3 f6e5 a3b1 e5g7 b1a3 g7f8")
    reg("g7h6_bf8_KQkq", False,
        "b8a6 g1f3 a6c5 f3e5 c5e4 e5g4 e4c5 g4h6 g7h6 "
        "b1a3 f8g7 a3b1 g7f6 b1a3 f6e5 a3b1 e5g7 b1a3 g7f8")

    return pads


def main():
    t0 = time.time()
    rem = load_remove()
    pads = build_kxp_launchpads()
    data = json.load(open(BRANCHES_FILE))
    kxp_d0 = json.load(open(OUT_DIR / "kxp_depth0_all.json"))
    root_prefixes = json.load(open(OUT_DIR / "root_prefixes.json"))

    by_bt = {}
    for r in data:
        if r["cap_piece"] == "knight":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    lookup = defaultdict(dict)

    # Step 1: Load ALL existing depth-0 games from kxp_depth0_all.json AND seed orig_starter (clock=0, maxR)!
    orig_starter_of = {}
    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        # 1A: Record orig_starter from root_prefixes + [quiet_move?] + [cap_move] (clock == 0!)
        rp = root_prefixes[f"{r0['first_from']}|{r0['first_to']}|{r0['root_fen']}"]
        st = int(rp["starter_w"])
        seq = list(rp["moves"])
        if r0["quiet_move"]:
            seq.append(r0["quiet_move"])
        seq.append(r0["cap_move"])
        res = check_and_record(lookup, st, seq)
        assert res is not None and res[3] == 0, (bf, seq, res)
        orig_starter_of[(bf, turn)] = st

        # 1B: Record existing depth-0 games from kxp_depth0_all.json!
        sol = kxp_d0[f"{bf}|{turn}"]
        if "by_mask" in sol:
            for m_str, ent in sol["by_mask"].items():
                for s in (0, 1):
                    wf = ent[f"s{s}_uci"]
                    norm = wf if s == 1 else [mirror_uci(u) for u in wf]
                    assert check_and_record(lookup, s, norm) is not None
        else:
            for s in (0, 1):
                wf = sol[f"s{s}_uci"]
                norm = wf if s == 1 else [mirror_uci(u) for u in wf]
                assert check_and_record(lookup, s, norm) is not None

    print(f"Step 1 ({time.time()-t0:.2f}s): Loaded all 1,276 kxp boards + orig_starter (clock=0)!")

    # Step 2: Check which of the 186 non-check ply=1 boards STILL need clock==0 for alt_starter!
    need_fide_d0 = []
    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        if r0["in_check"]:
            continue
        tb = chess.Board(bf + " " + turn + " - - 0 1")
        max_mask = int(tb.rooks & chess.BB_CORNERS)
        for s in (0, 1):
            if best_alt_clock(lookup, bf, tb.turn, s, max_mask) > 0:
                need_fide_d0.append((bf, turn, s, max_mask, r0, recs))

    print(f"Non-check kxp (board, starter) pairs needing clock==0 upgrade: {len(need_fide_d0)}")

    # Step 3: Try depth-0 clock==0 upgrade using dark/light swap + slider launchpads!
    upgraded_d0 = 0
    still_need_tree = []

    for bf, turn, s, max_mask, r0, recs in need_fide_d0:
        tb = chess.Board(bf + " " + turn + " - - 0 1")
        tb.castling_rights = max_mask
        ff_ft = r0["first_from"] + r0["first_to"]
        cap_sq = chess.parse_square(r0["cap_move"][2:4])
        cap_from = chess.parse_square(r0["cap_move"][:2])
        sw = bool(s)

        # Capture of Black pawn on cap_sq by a White knight (any legal knight neighbor of cap_sq!)
        # We force the VERY LAST MOVE to be a White knight capturing the Black pawn on cap_sq (`clock == 0`!)
        k_caps = [(True, u, cap_sq, chess.PAWN) for u in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[cap_sq])]
        found = False

        def try_lp(pname, extra_caps, max_exp=20000):
            pre, lp_b = pads[(pname, sw)]
            if (int(lp_b.castling_rights) & max_mask) != max_mask:
                return False
            # Try forcing each knight capture onto cap_sq as the last move!
            # Better: undo ANY legal knight capture onto cap_sq at g==0 manually, then reverse_astar!
            for u in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[cap_sq]):
                if tb.piece_at(u) or tb.piece_at(cap_sq) != chess.Piece(chess.KNIGHT, chess.WHITE):
                    continue
                pre_cap = tb.copy(stack=False)
                pre_cap.turn = chess.WHITE
                pre_cap.set_piece_at(u, pre_cap.remove_piece_at(cap_sq))
                pre_cap.set_piece_at(cap_sq, chess.Piece(chess.PAWN, chess.BLACK))
                fwd = chess.Move(u, cap_sq)
                if pre_cap.was_into_check() or not pre_cap.is_legal(fwd):
                    continue
                res = reverse_astar(pre_cap, lp_b, max_mask, allowed_caps=extra_caps, max_expands=max_exp)
                if res is not None:
                    _, suf = res
                    rec = check_and_record(lookup, s, pre + suf + [fwd.uci()])
                    if rec is not None and rec[3] == 0:
                        return True
            return False

        if ff_ft == "f6g5":
            # Flip parity via f7xg6 + g6-g5! (KQkq intact!)
            found = try_lp("init", [(False, chess.F7, chess.G6, chess.KNIGHT)])
        elif ff_ft == "f6e5":
            # Flip parity via f7xe6 + e6-e5! (KQkq intact!)
            found = try_lp("init", [(False, chess.F7, chess.E6, chess.KNIGHT)])
        elif ff_ft == "h6g5":
            # Flip parity via h7xg6 + g6-g5! (KQkq intact!)
            found = try_lp("init", [(False, chess.H7, chess.G6, chess.KNIGHT)])
        elif ff_ft == "d7e6":
            # Flip parity via d7e6_qd8_flip! (KQkq intact!)
            found = try_lp("d7e6_qd8_flip", [])
        elif ff_ft == "g7h6":
            # Flip parity via g7h6_bf8_KQkq or g7h6_bf8_flip!
            found = try_lp("g7h6_bf8_KQkq", [])
            if not found:
                found = try_lp("g7h6_bf8_flip", [])
        elif ff_ft == "g7f6":
            # Flip parity via g7f6_bf8_flip! (KQkq intact!)
            found = try_lp("g7f6_bf8_flip", [])

        if found:
            upgraded_d0 += 1
        else:
            still_need_tree.append((bf, turn, s, max_mask, r0, recs))

    print(f"Step 3 ({time.time()-t0:.2f}s): Upgraded to depth-0 clock==0: {upgraded_d0} / {len(need_fide_d0)} (remaining for depth-1 tree: {len(still_need_tree)})")
    for x in still_need_tree[:15]:
        print("  STILL NEED D1:", x[4]["first_from"]+x[4]["first_to"], x[4]["cap_move"], x[0])

    # Step 4: For any remaining boards in `still_need_tree`, close EVERY depth-1 child under FULL FIDE!
    # Remember: at depth 1 (Black plays m -> White to move):
    #   - If m is pawn or capture -> resets our depth-0 alt_clock to 0 <= 0 automatically!
    #   - If m is quiet non-pawn -> orig_clock == 1, White to move -> run reverse_astar to `Board - victim_home`
    #     with `force_first_rev = x_to_y` (Black capture LAST -> alt_clock == 0 <= 1!!)!
    d1_closed_boards = 0
    d1_open = []
    for bf, turn, s, max_mask, r0, recs in still_need_tree:
        tb = chess.Board(bf + " " + turn + " - - 0 1")
        req_union = 0
        for rr in recs:
            req_union |= rr["castling_mask"]
        # Test each required tag mask for this board!
        tag_masks = sorted({rr["castling_mask"] for rr in recs})
        cap_to = chess.parse_square(r0["cap_move"][2:4])
        victim_home = 48 + (cap_to % 8)  # ply=1 -> Black pawn victim!
        x_sq = chess.parse_square(r0["first_from"])
        y_sq = chess.parse_square(r0["first_to"])
        x_to_y = r0["first_from"] + r0["first_to"]
        lp_rem = chess.Board(); lp_rem.remove_piece_at(victim_home)

        ok_all_tags = True
        for rm in tag_masks:
            p = tb.copy(stack=False); p.castling_rights = rm
            prev_d = best_alt_clock(lookup, bf, p.turn, s, rm)
            assert prev_d < 140
            for m in list(p.legal_moves):
                q = p.copy(stack=False); q.push(m)
                if q.castling_rights != rm:
                    continue
                if q.halfmove_clock == 0:
                    continue  # Auto-reset to 0 <= 0!
                # Quiet non-pawn move -> orig_clock == 1!
                if best_alt_clock(lookup, q.board_fen(), q.turn, s, rm) <= 1:
                    continue
                # Synthesize game via remove[victim_home] with x->y LAST (clock == 0 <= 1)!
                res = reverse_astar(
                    q, lp_rem, rm,
                    allowed_caps=[(False, x_sq, y_sq, chess.KNIGHT)],
                    allow_slider_moves=True,
                    force_first_rev=x_to_y,
                    any_goal_turn=True,
                    max_expands=25000,
                )
                if res is not None:
                    init_t, suf = res
                    pre = rem[(victim_home, bool(s), init_t)]
                    rec = check_and_record(lookup, s, pre + suf)
                    if rec is not None and rec[3] <= 1:
                        continue
                # Fallback: without force_first_rev (accept clock <= 1!)
                res2 = reverse_astar(
                    q, lp_rem, rm,
                    allowed_caps=[(False, x_sq, y_sq, chess.KNIGHT)],
                    allow_slider_moves=True,
                    any_goal_turn=True,
                    max_expands=25000,
                )
                if res2 is not None:
                    init_t, suf = res2
                    pre = rem[(victim_home, bool(s), init_t)]
                    rec = check_and_record(lookup, s, pre + suf)
                    if rec is not None and rec[3] <= 1:
                        continue
                ok_all_tags = False
                d1_open.append((r0["first_from"]+r0["first_to"], r0["cap_move"], rm, m.uci(), q.fen()))
        if ok_all_tags:
            d1_closed_boards += 1

    print(f"Step 4 ({time.time()-t0:.2f}s): Remaining boards closed at depth 1: {d1_closed_boards} / {len(still_need_tree)} (open edges: {len(d1_open)})")
    for x in d1_open[:15]:
        print("  D1 OPEN:", x)

    # Save ALL kxp games!
    games_out = []
    for (bf, turn, starter), tbl in sorted(lookup.items()):
        for mask, (clk, wf) in sorted(tbl.items()):
            games_out.append({
                "board_fen": bf,
                "turn": "w" if turn else "b",
                "starter": starter,
                "mask": mask,
                "clock": clk,
                "white_first_uci": " ".join(wf),
            })
    out_path = OUT_DIR / "kxp_games.json"
    out_path.write_text(json.dumps(games_out))
    print(f"Saved {len(games_out)} verified kxp games to {out_path}")


if __name__ == "__main__":
    main()
