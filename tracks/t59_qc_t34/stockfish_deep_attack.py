#!/usr/bin/env python3
"""
SA-59 Cold Adversarial Deep Stockfish 18 Attack Suite against SA-34's Two-Layer Defender.
Targets specifically 1.Nh3, 2.d3, 3.Be3, 4.Nc3, 5.Rg1 with:
  1. Engineered Tactical Opening Traps (Qh4+, Bb4+, Ng4, Nd4, Bxh3, Bxe3, f2/g2/h2 sacs, O-O/O-O-O)
     then handing control to Stockfish 18 (depth 14, restricted to non-captures at 29 men!).
  2. Deep Stockfish 18 from startpos (White defending d14, and unmirrored Black defending vs ALL 20 White first moves d12).
  3. The 30 NASTIEST handoff witness FENs (29-man, displaced kings c1/d1/d2/f1, must_black intruders,
     missing fortress pawns/pieces, Black castling rights kq) at depth 14!
"""
import os
import sys
import time
import chess
import chess.engine

sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t34_four_captures")
import audit4_concrete as a4

STOCKFISH_BIN = "/opt/homebrew/bin/stockfish"

def play_sf_game(engine, board_start, def_color, nodes, by_core, depth=14, max_plies=80,
                 from_handoff=False, first_opp=None, forced_att_moves=()):
    b = board_start.copy(stack=False)
    dfn = a4.FourCapturesDefender(def_color, nodes, by_core)
    if from_handoff:
        dfn.start_from_handoff(b)
    last_opp = first_opp
    forced_idx = 0
    plies = 0
    checks_faced = 0
    min_men = len(b.piece_map())
    worst_eval_cp = 0

    while plies < max_plies:
        men = len(b.piece_map())
        min_men = min(min_men, men)
        if men <= 28:
            return "cap4", plies, checks_faced, min_men, worst_eval_cp
        if b.is_game_over(claim_draw=False):
            if b.is_checkmate():
                if b.turn == def_color:
                    raise AssertionError(f"REFUTATION! DEFENDER CHECKMATED AT MEN={men}! FEN={b.fen()}")
                return "att_mated", plies, checks_faced, min_men, worst_eval_cp
            return "fide_draw", plies, checks_faced, min_men, worst_eval_cp

        if b.turn == def_color:
            if b.is_check():
                checks_faced += 1
            m = dfn.choose_move(b, last_opp_move=last_opp)
            assert m in b.legal_moves, f"ILLEGAL DEFENDER MOVE {m} in {b.fen()}"
            b.push(m)
        else:
            chosen = None
            if forced_idx < len(forced_att_moves):
                cand = chess.Move.from_uci(forced_att_moves[forced_idx])
                forced_idx += 1
                if cand in b.legal_moves and not (men == 29 and b.is_capture(cand)):
                    chosen = cand
            if chosen is None:
                legal = list(b.legal_moves)
                root_moves = [m for m in legal if not (men == 29 and b.is_capture(m))]
                if not root_moves:
                    return "cap4_forced", plies, checks_faced, min_men, worst_eval_cp
                info = engine.analyse(b, chess.engine.Limit(depth=depth, time=0.20), root_moves=root_moves)
                pv = info.get("pv")
                assert pv and pv[0] in root_moves
                chosen = pv[0]
                sc = info["score"].pov(not def_color)
                if sc.is_mate() and sc.mate() > 0:
                    worst_eval_cp = max(worst_eval_cp, 100000 - sc.mate())
                elif sc.score() is not None:
                    worst_eval_cp = max(worst_eval_cp, sc.score())
            b.push(chosen)
            last_opp = chosen
        plies += 1
    return "survived", plies, checks_faced, min_men, worst_eval_cp

def main():
    t0 = time.time()
    nodes, by_core = a4.load_closed_states()
    witnesses = []
    with open(a4.WITNESS_FILE) as fh:
        for line in fh:
            if line.strip() and not line.startswith("#"):
                cols = line.strip().split("\t")
                witnesses.append((int(cols[0]), cols[2], cols[4]))

    engine = chess.engine.SimpleEngine.popen_uci(STOCKFISH_BIN)
    engine.configure({"Threads": 2, "Hash": 128})
    try:
        # 1. Engineered Tactical Trap Attacks against 1.Nh3 2.d3 3.Be3 4.Nc3 5.Rg1 (White defending, d14)
        print("=== SF18 ATTACK 1: Engineered Tactical Opening Traps (White Defending, depth 14) ===")
        traps = [
            ("Pure SF18 d14", ()),
            ("Early Qh4+ pin f2/e3", ("e7e5", "d8h4", "f8c5")),
            ("Early Bb4+ pin c3 + d5", ("e7e6", "f8b4", "d7d5", "d8h4")),
            ("Ng4 attacks e3 + Qh4", ("g8f6", "f6g4", "e7e6", "d8h4")),
            ("Nd4 attacks f3/e2/c2", ("b8c6", "c6d4", "e7e5", "d8h4")),
            ("Bxh3 + Qh4 + f5", ("d7d5", "c8h3", "e7e6", "d8h4")),
            ("Bc5xe3 + Qh4", ("e7e5", "f8c5", "c5e3", "d8h4")),
            ("Qd6-g3 sac + Bxh3", ("d7d5", "d8d6", "d6g3", "c8h3")),
            ("O-O-O + e5 + Qh4", ("d7d5", "b8c6", "c8f5", "d8d7", "e8c8")),
            ("O-O + f5 + Qh4", ("e7e5", "g8f6", "f8c5", "e8g8")),
            ("f5-f4-f3 pawn storm", ("f7f5", "f5f4", "g8f6", "e7e5")),
            ("h5-h4-g5 kingside storm", ("h7h5", "h5h4", "g7g5", "g5g4")),
        ]
        for name, seq in traps:
            res, pl, chks, mm, wcp = play_sf_game(engine, chess.Board(), chess.WHITE, nodes, by_core,
                                                  depth=14, max_plies=80, forced_att_moves=seq)
            print(f"  [{name:28s}] -> {res:11s} plies={pl:2d} chks={chks:2d} min_men={mm} peak_att_cp={wcp}")

        # 2. Unmirrored Black Defending against ALL 20 White first moves (depth 12)
        print("\n=== SF18 ATTACK 2: Unmirrored Black Defending vs ALL 20 White First Moves (depth 12) ===")
        b_counts = {}
        for fm in chess.Board().legal_moves:
            b = chess.Board()
            b.push(fm)
            res, pl, chks, mm, wcp = play_sf_game(engine, b, chess.BLACK, nodes, by_core,
                                                  depth=12, max_plies=70, first_opp=fm)
            b_counts[res] = b_counts.get(res, 0) + 1
            if res not in ("cap4", "cap4_forced"):
                print(f"  1.{fm.uci()} -> {res} plies={pl} chks={chks} min_men={mm} peak_cp={wcp}")
        print(f"  Summary across all 20 White first moves: {b_counts}")

        # 3. 30 NASTIEST Handoff Witness FENs (sorted by smallest men, displaced king, must_black, missing g2/h2/e3/c3)
        print("\n=== SF18 ATTACK 3: 30 Nastiest Handoff Witness FENs (depth 14) ===")
        def nastiness(item):
            idx, fen, seed = item
            b = chess.Board(fen)
            men = len(b.piece_map())
            wk = b.king(chess.WHITE)
            sc = (32 - men) * 100
            if wk != chess.E1: sc += 500
            parts = seed.split("|")
            if parts[2].strip(): sc += 300 # must_black present!
            if b.piece_at(chess.G2) is None: sc += 80
            if b.piece_at(chess.H2) is None: sc += 80
            if b.piece_at(chess.E3) is None: sc += 80
            if b.piece_at(chess.C3) is None: sc += 60
            if b.piece_at(chess.D3) is None: sc += 60
            if b.has_castling_rights(chess.BLACK): sc += 40
            return -sc
        worst30 = sorted(witnesses, key=nastiness)[:30]
        h_counts = {}
        for idx, fen, seed in worst30:
            res, pl, chks, mm, wcp = play_sf_game(engine, chess.Board(fen), chess.WHITE, nodes, by_core,
                                                  depth=14, max_plies=70, from_handoff=True)
            h_counts[res] = h_counts.get(res, 0) + 1
        print(f"  Summary across 30 nastiest handoffs (d14): {h_counts}")
    finally:
        engine.quit()
    print(f"\n[PASS] ALL 62 DEEP STOCKFISH 18 ATTACK GAMES PASSED WITH 0 REFUTATIONS ({time.time()-t0:.2f}s)!")

if __name__ == "__main__":
    main()
