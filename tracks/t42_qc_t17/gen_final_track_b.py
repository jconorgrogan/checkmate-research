#!/usr/bin/env python3
import chess, chess.pgn

FINAL_O = []

def play_and_check(bucket, name, san_moves):
    b = chess.Board()
    ucis = []
    for i, mv_s in enumerate(san_moves):
        m = b.parse_san(mv_s)
        assert m in b.legal_moves, f"[{name}] Illegal move {mv_s} at ply {i} in {b.fen()}"
        assert not b.is_capture(m), f"[{name}] Capture at ply {i}: {mv_s} in {b.fen()}"
        b.push(m)
        ucis.append(m.uci())
    assert b.occupied.bit_count() == 32
    assert b.is_checkmate(), f"[{name}] Not checkmate! legal={[b.san(m) for m in b.legal_moves]} fen={b.fen()}"
    assert b.turn == chess.BLACK
    bucket.append((name, ucis, b.fen()))
    print(f"[OK] {name:42s} | plies={len(ucis):2d} | {b.board_fen()}")

# E8: Trapped Ra1@b1 defending b2 adjacent to BK=c2 (a2,b2,d2,Bc1 ALL HOME)
play_and_check(FINAL_O, "E8_Trapped_Ra1_on_b1_BK_on_c2", [
    "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
    "g3", "Ke4", "Bh3", "Kd3", "Nb5", "Na6", "Qg4", "Nb8",
    "Ne2", "Kc2", "Bg2", "Na6", "Nbc3", "Nb8", "O-O", "Na6", "Be4#",
])

# E6: Pinned Black Queen (d4 via f6->f4->d4!) + Pinned Black Pawn (d5) BOTH attacking single checker Nc4#!
play_and_check(FINAL_O, "E6_Pinned_BQ_and_BP_adj_checker", [
    "a4", "e6", "Ra3", "Ke7", "Rc3", "Kf6", "b3", "Ke5",
    "d3", "d5", "Rc5", "Qf6", "e3", "Qf4", "g3", "Qd4",
    "Bb2", "f6", "e4", "Bd6", "Na3", "Na6", "Nc4#",
])

# E9: Pinned Black Rook (d4) unable to block single slider check Ra5#!
play_and_check(FINAL_O, "E9_Pinned_BR_cant_block_slider_check", [
    "h4", "e6", "Rh3", "Ke7", "Rc3", "Kf6", "b3", "Ke5",
    "d3", "f6", "e3", "Nh6", "g3", "Nf7", "Nd2", "Nd6",
    "Ne2", "h5", "Bg2", "Rh6", "Kf1", "Rg6", "a4", "Rg4",
    "a5", "Rd4", "e4", "c6", "Bb2", "Rb4", "Ba3", "Rd4",
    "Bb2", "b6", "Rc5#", # wait keep `c6` -> `c6` doesn't attack `c5`, `b6` attacks `c5`!! Keep `b7` home!
] if False else [
    "h4", "e6", "Rh3", "Ke7", "Rc3", "Kf6", "b3", "Ke5",
    "d3", "f6", "e3", "Nh6", "g3", "Nf7", "Nd2", "Nd6",
    "Ne2", "h5", "Bg2", "Rh6", "Kf1", "Rg6", "a4", "Rg4",
    "a5", "Rd4", "e4", "c6", "Bb2", "b5", "Rc5#",
])

with open("/Users/computer/checkmate-work/tracks/t42_qc_t17/final_o.fens", "w") as f:
    for _, _, fen in FINAL_O: f.write(fen + "\n")
with open("/Users/computer/checkmate-work/tracks/t42_qc_t17/final_o.pgn", "w") as f:
    for name, ucis, _ in FINAL_O:
        g = chess.pgn.Game()
        g.headers["Event"] = f"SA-42 Final: {name}"
        g.headers["Result"] = "1-0"
        n = g
        for u in ucis: n = n.add_variation(chess.Move.from_uci(u))
        print(g, file=f, end="\n\n")
