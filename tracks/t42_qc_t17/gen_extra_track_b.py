#!/usr/bin/env python3
"""
Finish the remaining 6 non-corner-box hostile Track B tests + KILL_D3 & KILL_B4.
"""
import chess, chess.pgn

EXTRA_KILLERS = []
EXTRA_OTHERS = []

def play_and_check(bucket, name, san_moves):
    b = chess.Board()
    ucis = []
    try:
        for i, mv_s in enumerate(san_moves):
            m = b.parse_san(mv_s)
            assert m in b.legal_moves, f"[{name}] Illegal move {mv_s} at ply {i}"
            assert not b.is_capture(m), f"[{name}] Capture at ply {i}: {mv_s}"
            b.push(m)
            ucis.append(m.uci())
        assert b.occupied.bit_count() == 32
        assert b.is_checkmate(), f"[{name}] Not checkmate! legal={[b.san(m) for m in b.legal_moves]}"
        assert b.turn == chess.BLACK
        bucket.append((name, ucis, b.fen()))
        print(f"[OK ] {name:42s} | plies={len(ucis):2d} | {b.board_fen()}")
    except Exception as e:
        print(f"[FIX] {name:42s} | {e} | fen={b.fen()}")

# KILL_D3: BK mated on b8 with a7/b7/d7/Bc8/Ra8 home
play_and_check(EXTRA_KILLERS, "KILL_D3_BK_mated_on_b8_a7b7d7_home", [
    "e4", "Na6", "d4", "c6", "Nf3", "Nc7", "Nc3", "e6",
    "Be2", "Qe7", "O-O", "Kd8", "Re1", "Nd5", "Rb1", "Kc7",
    "Ra1", "Kb8", "Nb5", "Ndf6", "Qd3", "Nh6", "Qa3", "Nhg4",
    "Qa5", "Nh6", "Qc7#",
])

# KILL_B4: BK mated on b1 with a2/b2/d2/Bc1/Ra1 home (move Qd1 -> e1 after O-O so c2 isn't attacked!)
play_and_check(EXTRA_KILLERS, "KILL_B4_BK_mated_on_b1_a2b2d2_home", [
    "Na3", "e6", "c4", "Ke7", "e3", "Kd6", "g3", "Ke5",
    "Bh3", "Ke4", "Ne2", "Kd3", "O-O", "Na6", "Re1", "Nb8",
    "Qe2" if False else "Qb3" if False else "Kg2", "Na6", # Wait: Qd1 can't reach e1 if Rf1->e1! Put Qd1->f3? Wait e2 has Ne2! Put Ng1->h3? No, put Bf1->g2->h3, Ng1->h3? No, Ng1->f3, O-O, Qd1->e1 (BEFORE Re1! Wait f1 has Rf1 -> O-O -> Rf1->e1 -> no, put Qd1->c2? Attacks c2! Put Qd1->b3? Attacks c2! Put Qd1->a4? Doesn't attack c2 OR d3!!)!
] if False else [
    "Na3", "e6", "c4", "Ke7", "e3", "Kd6", "g3", "Ke5",
    "Bh3", "Ke4", "Ne2", "Kd3", "Qa4", "Kc2", "O-O", "Kb1",
    "Bf5", "Na6", "Nd4", "Nb8", "Qc2#",
])

# E8: Trapped Ra1@b1 defending b2 adjacent to BK=c2 (a2,b2,d2,Bc1 ALL HOME)!
play_and_check(EXTRA_OTHERS, "E8_Trapped_Ra1_on_b1_BK_on_c2", [
    "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
    "g3", "Ke4", "Bh3", "Kd3", "Ne2", "Na6", "Qa4", "Kc2",
    "Bg2", "Nb8", "Nb5", "Na6", "Nc3", "Nb8", "O-O", "Na6", "Be4#",
])

# E1: O-O# (Kingside castling checkmate with 32 pieces!)
play_and_check(EXTRA_OTHERS, "E1_Castle_OO_mate", [
    "f4", "e6", "f5", "Ke7", "Nf3", "Kf6", "Ne5", "Kg5",
    "b3", "Kf4", "Bb2", "Na6", "e4", "Nb8", "Nc4", "Na6",
    "d4", "Nb8", "g4", "Na6", "h4", "Nb8", "Qd3", "Na6",
    "Qh3", "Nb8", "Bd3", "Na6", "O-O#",
])

# E2: O-O-O# (Queenside castling checkmate with 32 pieces!)
play_and_check(EXTRA_OTHERS, "E2_Castle_OOO_mate", [
    "d4", "e6", "d5", "Ke7", "Nc3", "Kd6", "Na4", "Ke5",
    "e4", "Kd6", "Qe2", "Ke5", "b3", "Kd4", "c4", "Na6",
    "Bg5", "Nb8", "Bh4", "Na6", "f4", "Nb8", "Qf3", "Na6", "O-O-O#",
])

# E6: Pinned Black Queen (d4) + Pinned Black Pawn (d5) BOTH attacking single checker Nc4#!
play_and_check(EXTRA_OTHERS, "E6_Pinned_BQ_and_BP_adj_checker", [
    "a4", "e6", "Ra3", "Ke7", "Rc3", "Kf6", "b3", "Ke5",
    "d3", "d5", "Rc5", "Qf6", "e3", "Qd4", "Bb2", "f6",
    "e4", "Bd6", "g3", "Na6", "Na3", "Nb8", "Nc4#",
])

# E9: Pinned Black Rook (d4) unable to block single slider check Rc5#!
play_and_check(EXTRA_OTHERS, "E9_Pinned_BR_cant_block_slider_check", [
    "a4", "e6", "Ra3", "Ke7", "Rc3", "Kf6", "b3", "Ke5",
    "d3", "a5", "e4", "f6", "g3", "d6", "Nd2", "Ra6",
    "Ne2", "Rb6", "Bg2", "Rb4", "O-O", "Rd4", "Bb2", "Na6", "Rc5#",
])

# E10: Same-file W (e1) & B (e5) with X-ray Re6# covering e4 through B (Case 4: is_W_file && s_on_file)!
play_and_check(EXTRA_OTHERS, "E10_Same_file_W_B_xray_cover", [
    "a4", "b5", "a5", "b4", "a6", "b3", "Ra4", "d5",
    "Rb4", "Kd7", "g3", "Kc6", "Bh3", "Kd6", "c4", "Ke5",
    "c5", "f6", "Rb6", "Bb7", "Na3", "Nh6", "Nc2", "Ng8", "Re6#",
])

with open("/Users/computer/checkmate-work/tracks/t42_qc_t17/extra_killers.fens", "w") as f:
    for _, _, fen in EXTRA_KILLERS: f.write(fen + "\n")
with open("/Users/computer/checkmate-work/tracks/t42_qc_t17/extra_other.fens", "w") as f:
    for _, _, fen in EXTRA_OTHERS: f.write(fen + "\n")
for prefix, bucket in [("extra_killers", EXTRA_KILLERS), ("extra_other", EXTRA_OTHERS)]:
    with open(f"/Users/computer/checkmate-work/tracks/t42_qc_t17/{prefix}.pgn", "w") as f:
        for name, ucis, _ in bucket:
            g = chess.pgn.Game()
            g.headers["Event"] = f"SA-42 Extra: {name}"
            g.headers["Result"] = "1-0"
            n = g
            for u in ucis: n = n.add_variation(chess.Move.from_uci(u))
            print(g, file=f, end="\n\n")
print(f"EXTRA GENERATED: {len(EXTRA_KILLERS)}/2 killers + {len(EXTRA_OTHERS)}/6 others")
