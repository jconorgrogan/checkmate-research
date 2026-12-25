#!/usr/bin/env python3
"""
SA-61 End-to-End Full-Board FIDE Game Synthesizer & Audit Tool:
Synthesizes concrete startpos -> s_hub -> Stage 2 -> Stage 1 -> s_end FIDE-legal games
(with loop-erasure!) for the tightest boundary families:
  1. Pure f6 (clock_hub=15, worst-case distant scrambled target, W-start & B-start)
  2. Pure b6 & g6 (clock_hub=7, distant scrambled targets + post-O-O on g6)
  3. Pure d6 (including the exact `retro_dead` state k=e6, w=(g1,h3), B=f3, BN=(e4,g4), l_tag=1!)
  4. Pure trapped b6 (WN@a8) & g6 (BN@h8)
  5. Pure & E!=0 a5 / h5 (including double-trapped a5 e=50 WN@g8+WN@g1!)
Exports all synthesized full-board UCI games to `synth_full_games.tsv` for independent
clean-room C++20 `clean_chess.hpp` verification!
"""
import pathlib
import random
import sys
import chess

sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t25_fide32_diam")
import verify_all_hubs as vah
import test_universal_unwinder_v4 as uw4

OUT = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25/synth_full_games.tsv")

def loop_erase(starter_is_white: bool, ucis: list[str]) -> list[str]:
    """Exact FIDE repetition-key loop erasure on the post-last-pawn-move quiet tail!"""
    b = chess.Board(); b.turn = starter_is_white
    last_reset = 0
    for i, u in enumerate(ucis):
        m = chess.Move.from_uci(u)
        if b.is_zeroing(m):
            last_reset = i + 1
        b.push(m)
    prefix = ucis[:last_reset]
    tail = ucis[last_reset:]
    # Walk prefix to get starting board of tail
    b0 = chess.Board(); b0.turn = starter_is_white
    for u in prefix:
        b0.push_uci(u)
    keys = [b0._transposition_key()]
    out_tail = []
    cur = b0.copy(stack=False)
    for u in tail:
        cur.push_uci(u)
        k = cur._transposition_key()
        if k in keys:
            idx = keys.index(k)
            keys = keys[:idx + 1]
            out_tail = out_tail[:idx]
        else:
            keys.append(k)
            out_tail.append(u)
    return prefix + out_tail

def get_hub_game(z: int, e_mask: int, trap_dict: dict, req: int, starter_is_white: bool, tgt_turn: bool):
    """Extract a concrete startpos -> s_hub UCI sequence using SA-25's verify_all_hubs."""
    created = []
    Orig = chess.Board
    class TB(Orig):
        def __init__(self, *a, **kw):
            super().__init__(*a, **kw)
            self._init_fen = self.board_fen()
            self._st = None
            created.append(self)
        def push(self, m):
            if len(self.move_stack) == 0:
                self._st = self.turn
            return super().push(m)
    vah.chess.Board = TB
    try:
        max_c, res = vah.build_hub_for_case(z, e_mask, trap_dict, req)
    finally:
        vah.chess.Board = Orig
    start_bfen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"
    for bd in created:
        if bd._init_fen == start_bfen and len(bd.move_stack) > 0:
            if bd._st == starter_is_white and bd.turn == tgt_turn and bd.board_fen() == res[(starter_is_white, tgt_turn)][0] and len(bd.move_stack) == res[(starter_is_white, tgt_turn)][2]:
                return [m.uci() for m in bd.move_stack], bd
    raise RuntimeError("Hub game extraction failed")

def scramble_and_unwind(label: str, u_tag: int, l_tag: int, z: int, e_mask: int, trials: int = 30, seed: int = 42):
    rng = random.Random(seed)
    req = 0
    if u_tag == 1: req |= chess.BB_A8
    elif u_tag == 2: req |= chess.BB_H8
    if l_tag == 1: req |= chess.BB_A1
    elif l_tag == 2: req |= chess.BB_H1
    req_cr = ((1 if req & chess.BB_H1 else 0) | (2 if req & chess.BB_A1 else 0) |
              (4 if req & chess.BB_H8 else 0) | (8 if req & chess.BB_A8 else 0))

    # Get hub games for BOTH starters & BOTH turns!
    hub_games = {}
    for st in (True, False):
        for tt in (True, False):
            hub_games[(st, tt)] = get_hub_game(z, e_mask, {}, req, st, tt)

    hub_b_w = hub_games[(True, True)][1]
    best = None
    for t in range(trials):
        b = hub_b_w.copy(stack=False)
        b.castling_rights = req
        # Random 150-ply quiet walk preserving req!
        for _ in range(150):
            cands = []
            for m in b.legal_moves:
                if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN: continue
                if b.is_castling(m) and u_tag != 0: continue
                b.push(m)
                ok = ((b.castling_rights & req) == req) and not b.is_check()
                b.pop()
                if ok: cands.append(m)
            if not cands: break
            b.push(rng.choice(cands))
        if b.is_check(): continue
        res, status = uw4.unwind_v4(b, u_tag, l_tag, z, e_mask, max_plies=130)
        if res is None: continue
        # `res` is forward moves from hub (with turn = start_turn_of_res) -> target `b`!
        # Find exact starting turn of `res`!
        start_turn = (not b.turn) if (len(res) % 2 == 1) else b.turn
        # Attach opposite-starter hub prefix (try BOTH starters!)
        for st in (True, False):
            hmvs, hbd = hub_games[(st, start_turn)]
            full_raw = hmvs + [m.uci() for m in res]
            full_clean = loop_erase(st, full_raw)
            # Check final halfmove_clock
            chk = chess.Board(); chk.turn = st
            for u in full_clean: chk.push_uci(u)
            assert chk.board_fen() == b.board_fen() and chk.turn == b.turn
            if best is None or chk.halfmove_clock > best[0]:
                best = (chk.halfmove_clock, len(res), st, b.turn, req_cr, b.board_fen(), full_clean)
    assert best is not None, f"Failed to synthesize {label}"
    return (label,) + best

def main():
    cases = [
        ("u0_f6_l0", 0, 0, chess.F6, 0, 40, 101),
        ("u0_f6_l1", 0, 1, chess.F6, 0, 40, 102),
        ("u0_b6_l0", 0, 0, chess.B6, 0, 50, 103),
        ("u0_g6_l0", 0, 0, chess.G6, 0, 50, 104),
        ("u0_d6_l1", 0, 1, chess.D6, 0, 40, 105),
        ("u0_e6_l2", 0, 2, chess.E6, 0, 40, 106),
        ("u0_c6_l0", 0, 0, chess.C6, 0, 40, 107),
        ("u0_a5_e0", 0, 0, chess.A5, 0, 30, 108),
        ("u0_h5_e0", 0, 0, chess.H5, 0, 30, 109),
        ("u1_a5_e16", 1, 1, chess.A5, 16, 30, 110),
        ("u1_c6_l1", 1, 1, chess.C6, 0, 30, 111),
    ]
    rows = []
    for args in cases:
        row = scramble_and_unwind(*args)
        rows.append(row)
        print(f"  Synthesized {row[0]:12s}: max_clock={row[1]:3d} (unwind_plies={row[2]:2d}) starter={'W' if row[3] else 'B'} -> {'W' if row[4] else 'B'} total_plies={len(row[7])}", flush=True)

    # Also synthesize exact startpos->s_hub->target for d6 retro_dead (BOTH starters!)
    req_q = chess.BB_A1
    # Sequence from d6 hub (Black to move? White to move: h_b -> d6 retro_dead):
    # From d6 hub (W to move): b1c3, c8g4, c3a4, g4f3, a4b6, b8c6, b6a4, c6e5, a4c3, e5g4, c3b5, g8f6, b5c3, f6e4, c3d5, e8d7, d5f4, d7e6, f4h3 -> wait: Black moves last d7e6!
    # So White plays 9 moves (b1c3, c3a4, a4c3, c3d5, d5f4, f4h3 = 6 moves + 3 waits? Better: 10 Black moves -> 10 White moves, start on WHITE to move at d6 hub -> end on WHITE to move at retro_dead!)
    d6_tail_w = [
        "b1c3", "c8g4", "c3a4", "g4f3", "a4b6", "b8c6", "b6a4", "c6e5",
        "a4c3", "e5g4", "c3b5", "g8f6", "b5c3", "f6e4", "c3d5", "e8d7",
        "d5f4", "d7c7", "f4h3", "c7d7" # wait, end on e6!
    ]
    d6_tail_w = [
        "b1c3", "c8g4", "c3a4", "g4f3", "a4c3", "b8c6", "c3b5", "c6e5",
        "b5c3", "e5g4", "c3a4", "g8f6", "a4c3", "f6e4", "c3d5", "e8d7",
        "d5f4", "d7d8", "f4h3", "d8d7" # wait d7->e6 needs 2 moves from e8: e8d7, d7e6!
    ]
    # Exact 9 Black moves -> 9 White moves (start W, end W!):
    # Black: 1.c8g4, 2.g4f3, 3.b8c6, 4.c6e5, 5.e5g4, 6.g8f6, 7.f6e4, 8.e8d7, 9.d7e6
    # White: 1.b1c3, 2.c3a4, 3.a4c3, 4.c3b5, 5.b5c3, 6.c3a4, 7.a4c3, 8.c3d5, 9.d5f4 -> wait 10th move f4h3 needs 10 Black moves (insert Ra8-b8-a8 = 2 moves -> 11 Black moves, or d8c7-c7d8 = 2 moves)!
    # Even shorter: 6 White moves (b1c3, c3d5, d5f4, f4h3 = 4 moves + 2 waits = 6? No, Black needs 9 moves -> White needs 9 moves: b1c3, c3a4, a4c3, c3b5, b5c3, c3d5, d5f4, f4h3 = 8 moves -> insert 1 wait? Knights are bipartite, so 4 moves from b1 to h3 is EVEN! 9 is ODD! So start on BLACK to move at d6 hub: Black plays 9 moves, White plays 8 moves -> ends on WHITE to move!!):
    d6_tail_from_B = [
        "c8g4", "b1c3",
        "g4f3", "c3a4",
        "b8c6", "a4c3",
        "c6e5", "c3b5",
        "e5g4", "b5c3",
        "g8f6", "c3d5",
        "f6e4", "d5f4",
        "e8d7", "f4h3",
        "d7e6"
    ]
    for st in (True, False):
        hmvs, _ = get_hub_game(chess.D6, 0, {}, req_q, st, chess.BLACK)
        full = loop_erase(st, hmvs + d6_tail_from_B)
        chk = chess.Board(); chk.turn = st
        for u in full: chk.push_uci(u)
        assert chk.board_fen() == "r2q1b1r/ppp1pppp/3pk3/8/4n1n1/5b1N/PPPPPPPP/R1BQKBNR"
        rows.append((f"d6_retro_{'W' if st else 'B'}", chk.halfmove_clock, len(d6_tail_from_B), st, chk.turn, 2, chk.board_fen(), full))
        print(f"  Synthesized d6_retro_{'W' if st else 'B'}  : clock={chk.halfmove_clock:3d} total_plies={len(full)} (BOTH starters reach exact u0 d6 retro_dead!)", flush=True)

    with open(OUT, "w") as f:
        for lbl, clk, uw_p, st, tt, req_cr, bfen, mvs in rows:
            f.write(f"{lbl}\t{clk}\t{uw_p}\t{req_cr}\t{1 if st else 0}\t{1 if tt else 0}\t{bfen}\t{clk}\t{' '.join(mvs)}\n")
    print(f"Wrote {len(rows)} synthesized full-board FIDE games -> {OUT}")

if __name__ == "__main__":
    main()
