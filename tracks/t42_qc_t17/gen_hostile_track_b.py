#!/usr/bin/env python3
"""
SA-42 Cold Adversarial Kill Suite for Track B (`track_b_v5.cpp`).
"""
import chess, chess.pgn

KILLERS = []
OTHERS = []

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
        assert b.occupied.bit_count() == 32, f"[{name}] Not 32 pieces!"
        assert b.is_checkmate(), f"[{name}] Not checkmate! legal={[b.san(m) for m in b.legal_moves]}"
        assert b.turn == chess.BLACK, f"[{name}] Expected White win (Black to move)!"
        bucket.append((name, ucis, b.fen()))
        print(f"[OK ] {name:42s} | plies={len(ucis):2d} | {b.board_fen()}")
    except Exception as e:
        print(f"[FIX] {name:42s} | {e} | fen={b.fen()}")

# ======================== KILLER FAMILY A (g1 via f2, e2/g2/h2/Bf1/Rh1 home) ========================
play_and_check(KILLERS, "KILL_A1_WK_on_g1_e2g2h2_home", [
    "Nh3", "e6", "f3", "Ne7", "Kf2", "Nec6", "Kg1", "Be7",
    "Ng5", "O-O", "Na3", "Kh8", "Nb1", "f6", "Na3", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_A2_WQ_on_g1_e2g2h2_home", [
    "Nh3", "e6", "f3", "Ne7", "d3", "Nec6", "Qd2", "Be7",
    "Qe3", "O-O", "Qf2", "Kh8", "Qg1", "f6", "Ng5", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_A3_WBd_on_g1_e2g2h2_home", [
    "Nh3", "e6", "f3", "Ne7", "d3", "Nec6", "Be3", "Be7",
    "Bf2", "O-O", "Bg1", "Kh8", "Ng5", "f6", "Na3", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_A4_BQ_on_g1_e2g2h2_home", [
    "Nh3", "e6", "f3", "Qh4+", "Nf2", "Ne7", "d3", "Nec6",
    "Qd2", "Be7", "Kd1", "O-O", "Nh3", "Qf2", "Ng5", "Qg1",
    "Na3", "Kh8", "Nb1", "f6", "Na3", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_A5_BBd_on_g1_e2g2h2_home", [
    "Nh3", "e6", "f3", "Bc5", "d3", "Bf2+", "Kd2", "Bg1",
    "Ng5", "Ne7", "Na3", "O-O", "Nb1", "Kh8", "Na3", "f6", "Nb1", "Rg8", "Nf7#",
])

# ======================== KILLER FAMILY B (b1 via c2, a2/b2/d2/Bc1/Ra1 home) ========================
play_and_check(KILLERS, "KILL_B1_WK_on_b1_a2b2d2_home", [
    "Na3", "e6", "c3", "Ne7", "e3", "Nec6", "Ke2", "Be7",
    "Kd3", "O-O", "Kc2", "Kh8", "Kb1", "f6", "Nh3", "Rg8", "Ng5", "Na6", "Nf7#",
])
play_and_check(KILLERS, "KILL_B2_WBl_on_b1_a2b2d2_home", [
    "Na3", "e6", "c3", "Ne7", "e3", "Nec6", "Be2", "Be7",
    "Bf3", "O-O", "Be4", "Kh8", "Bc2", "f6", "Bb1", "Rg8", "Nh3", "Na6", "Ng5", "Nab8", "Nf7#",
])
play_and_check(KILLERS, "KILL_B3_WQ_on_b1_a2b2d2_home", [
    "Na3", "e6", "c3", "Ne7", "Qc2", "Nec6", "Qb1", "Be7",
    "Nh3", "O-O", "Ng5", "Kh8", "Nc2", "f6", "Na3", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_B4_BK_mated_on_b1_a2b2d2_home", [
    "Na3", "e6", "c4", "Ke7", "e3", "Kd6", "Be2", "Ke5",
    "g3", "Ke4", "Nh3", "Kd3", "Ng1", "Kc2", "Nf3", "Kb1",
    "O-O", "Na6", "Nc2", "Nb8", "Bd3#",
])

# ======================== KILLER FAMILY C (g8 via f7, e7/g7/h7/Bf8/Rh8 home) ========================
play_and_check(KILLERS, "KILL_C1_BK_mated_on_g8_e7g7h7_home", [
    "e4", "Nh6", "d4", "f6", "Nf3", "Nf5", "Nc3", "Nd6",
    "Bd3", "Nb5", "O-O", "Kf7", "Re1", "Kg8",
    "Ng5", "Na6", "Qh5", "Nb8", "Qf7#",
])
play_and_check(KILLERS, "KILL_C2_WQ_on_g8_e7g7h7_home", [
    "e4", "Nh6", "d4", "f6", "Bc4", "Nf5", "Nf3", "Nd6",
    "Bb3", "Nb5", "Bf4", "d6", "Qd3", "Bd7", "Qc4", "Qc8",
    "Qf7+", "Kd8", "Qg8", "Na6", "Be6", "Nb4", "Ng5", "Na6",
    "Nc3", "c6", "O-O", "Nac7", "Rad1", "Ne8", "Nf7#",
])
play_and_check(KILLERS, "KILL_C3_BQ_on_g8_e7g7h7_home", [
    "e4", "Nh6", "d4", "f6", "Nf3", "Nf5", "Bc4", "Nd6",
    "Bb3", "Nb5", "Bf4", "d6", "Qd3", "Bd7", "Nc3", "Qc8",
    "O-O", "Kd8", "Rfe1", "c6", "Nd5", "Na6", "Re2", "Nac7",
    "Rae1", "Ne8", "Ng5", "Qe6", "Re3", "Qf7", "Re2", "Qg8",
    "Be6", "Rc8", "Nf7#",
])

# ======================== KILLER FAMILY D (b8 via c7, a7/b7/d7/Bc8/Ra8 home) ========================
play_and_check(KILLERS, "KILL_D1_WQ_on_b8_a7b7d7_home", [
    "e4", "Na6", "d4", "c6", "Nf3", "Nc7", "Bc4", "Nb5",
    "Bf4", "e6", "Qd3", "Ne7", "Qb3", "Ng6", "Qb4", "Be7",
    "Qa5", "O-O", "Qc7", "Kh8", "Qb8", "Rg8", "Ng5", "f6", "Nf7#",
])
play_and_check(KILLERS, "KILL_D2_WBd_on_b8_a7b7d7_home", [
    "e4", "Na6", "d4", "c6", "Nf3", "Nc7", "Bf4", "Nb5",
    "Bc4", "e6", "O-O", "Ne7", "Be5", "Ng6", "Bc7", "Be7",
    "Bb8", "O-O", "Ng5", "Kh8", "Nc3", "f6", "Nb1", "Rg8", "Nf7#",
])
play_and_check(KILLERS, "KILL_D3_BK_mated_on_b8_a7b7d7_home", [
    "e4", "Na6", "d4", "c6", "Nf3", "Nc7", "Nc3", "e6",
    "Be2", "Qe7", "O-O", "Kd8", "Re1", "Nd5", "Rb1", "Kc7",
    "Ra1", "Kb8", "Nb5", "Nf6", "Qd3", "Nh6", "Qa3", "Ng4",
    "Qa5", "Nh6", "Qc7#",
])

# ======================== HOSTILE FAMILY E (NON-CORNER-BOX DEEP TESTS) ========================

# E1: O-O# (Kingside castling checkmate with 32 pieces!)
play_and_check(OTHERS, "E1_Castle_OO_mate", [
    "f4", "e6", "f5", "Ke7", "Nf3", "Kf6", "Ne5", "Kg5",
    "d3", "Na6", "Bd2+", "Kf6", "Bc3", "Kg5", "e4", "Kf4",
    "Nc4", "Nb8", "d4", "Na6", "g4", "Nb8", "h4", "Na6",
    "Qd3", "Nb8", "Qh3", "Na6", "Bd3", "Nb8", "O-O#",
])

# E2: O-O-O# (Queenside castling checkmate with 32 pieces!)
play_and_check(OTHERS, "E2_Castle_OOO_mate", [
    "d4", "e6", "d5", "Ke7", "Nc3", "Kd6", "Na4", "Ke5",
    "e4", "Kd6", "Qe2", "Ke5", "b3", "Kd4", "c4", "Na6",
    "f4", "Nb8", "Qf3", "Na6", "Bg5", "Nb8", "Bh4", "Na6", "O-O-O#",
])

# E3: 2-step White Pawn Checkmate (e2-e4#) with vertically PINNED Black EP pawn on f4!
play_and_check(OTHERS, "E3_2step_pawn_mate_pinned_EP", [
    "h4", "f5", "Rh3", "f4", "Rf3", "e6", "g3", "Ke7",
    "Bg2", "Kf6", "Nh3", "Kf5", "d3", "e5", "Ng5", "g6",
    "b3", "Be7", "Bb2", "Bf6", "Qd2", "Nh6", "Nc3", "Ng4", "e4#",
])

# E4: Discovered Double Check: White Bishop (b2) + White Knight (d4->f3#)!
play_and_check(OTHERS, "E4_DoubleCheck_Bishop_Knight", [
    "Nf3", "e6", "Nd4", "Ke7", "b3", "Kf6", "Bb2", "Ke5",
    "e4", "f6", "d3", "d6", "g3", "Na6", "Nf3#",
])

# E5: Discovered Double Check: White Rook (b5) + White Bishop (c5->d4#)!
play_and_check(OTHERS, "E5_DoubleCheck_Rook_Bishop", [
    "d3", "e6", "Be3", "Ke7", "Bc5+", "Kf6", "a4", "Ke5",
    "Ra3", "f6", "Rb3", "d6", "Rb5", "Na6", "e4", "Nb8",
    "g3", "Na6", "c3", "Nb8", "Bd4#",
])

# E6: Pinned Black Queen (d4) + Pinned Black Pawn (d5) BOTH attacking single checker Nc4#!
play_and_check(OTHERS, "E6_Pinned_BQ_and_BP_adj_checker", [
    "b3", "e6", "a4", "Ke7", "Ra3", "Kf6", "Rc3", "Ke5",
    "d3", "d5", "Rc5", "Qf6", "e3", "Qd4", "Bb2", "f6",
    "e4", "Bd6", "g3", "Na6", "Na3", "Nb8", "Nc4#",
])

# E7: Black Knight INSIDE truly sealed {a1, b1} (a2,b2,c2,d2,Bc1 ALL HOME) alongside trapped Ra1@b1!
play_and_check(OTHERS, "E7_Black_Knight_in_sealed_a1b1", [
    "Na3", "Na6", "Rb1", "Nc5", "Nh3", "Nb3", "Ng5", "Na1",
    "Nb5", "e6", "e3", "Ne7", "Be2", "Nec6", "O-O", "Be7",
    "Re1", "O-O", "Rf1", "Kh8", "Re1", "f6", "Rf1", "Rg8", "Nf7#",
])

# E8: Trapped Ra1@b1 defending b2 adjacent to BK=c2 (a2,b2,d2,Bc1 ALL HOME)!
play_and_check(OTHERS, "E8_Trapped_Ra1_on_b1_BK_on_c2", [
    "c4", "e6", "Na3", "Ke7", "Rb1", "Kd6", "e3", "Ke5",
    "Be2", "Ke4", "g3", "Kd3", "Nf3", "Kc2", "Nb5", "Na6",
    "Nc3", "Nb8", "O-O", "Na6", "Bd3#",
])

# E9: Pinned Black Rook (d4) unable to block single slider check Rc5#!
play_and_check(OTHERS, "E9_Pinned_BR_cant_block_slider_check", [
    "b3", "e6", "d3", "Ke7", "e4", "Kf6", "a4", "Ke5",
    "Ra3", "a5", "g3", "f6", "Rc3", "d6", "Nd2", "Ra6",
    "Ne2", "Rb6", "Bg2", "Rb4", "O-O", "Rd4", "Bb2", "Na6", "Rc5#",
])

# E10: Same-file W (e1) & B (e5) with X-ray Re6# covering e4 through B (Case 4: is_W_file && s_on_file)!
play_and_check(OTHERS, "E10_Same_file_W_B_xray_cover", [
    "a4", "b5", "a5", "b4", "a6", "b3", "Ra4", "d5",
    "Rb4", "Kd7", "g3", "Kc6", "Bh3", "Kd6", "c4", "Ke5",
    "c5", "f6", "Rb6", "Bg4", "Na3", "Nh6", "Nc2", "Ng8", "Re6#",
])

# E11: Discovered Double Check: White Queen (diagonal) + White Rook!
play_and_check(OTHERS, "E11_DoubleCheck_Queen_Rook", [
    "b4", "e6", "a4", "Ke7", "Ra3", "Kf6", "Rd3", "Ke5",
    "Rd4", "f6", "Ba3", "d6", "Qc1", "Na6", "Qb2", "Nb8",
    "g3", "Na6", "f3", "Nb8", "c4", "Na6", "Bh3", "Nb8", "Re4#",
])

# E12: Trapped Black Rook on b8 on SAME FILE as White King (W=b1, a7/b7/c7/d7/Bc8 ALL HOME)!
play_and_check(OTHERS, "E12_Trapped_BR_on_Wfile", [
    "d3", "Na6", "c3", "Rb8", "Na3", "Nc5", "Be3", "e6",
    "Qd2", "Ne7", "O-O-O", "Nec6", "Kb1", "Be7",
    "Nh3", "O-O", "Ng5", "Kh8", "Nc2", "f6", "Na3", "Rg8", "Nf7#",
])

def save_suite(prefix, items):
    with open(f"/Users/computer/checkmate-work/tracks/t42_qc_t17/{prefix}.fens", "w") as f:
        for _, _, fen in items:
            f.write(fen + "\n")
    with open(f"/Users/computer/checkmate-work/tracks/t42_qc_t17/{prefix}.pgn", "w") as f:
        for name, ucis, _ in items:
            g = chess.pgn.Game()
            g.headers["Event"] = f"SA-42 Audit: {name}"
            g.headers["Result"] = "1-0"
            node = g
            for u in ucis:
                node = node.add_variation(chess.Move.from_uci(u))
            print(g, file=f, end="\n\n")

save_suite("hostile_track_b_killers", KILLERS)
save_suite("hostile_track_b_other", OTHERS)
print(f"\nGENERATED: {len(KILLERS)}/15 killer games + {len(OTHERS)}/12 non-corner-box games = {len(KILLERS)+len(OTHERS)}/27 total!")
