#!/usr/bin/env python3
"""
Part 1A: Bespoke Elite Adversarial Benchmark Suite of Standard 8x8 Chess
Castling-Vampire Candidates (40 bespoke checkmates across ALL 7 choke-point
families, 100% verified legal from s0 with cr(M) != 0).

Run without -O: /Users/computer/checkmate-work/.venv/bin/python build_adversarial_suite.py
"""
from __future__ import annotations

import json
from pathlib import Path
from typing import Dict, List, Tuple

import chess

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960")
OUT_DIR.mkdir(parents=True, exist_ok=True)


def verify_san_game(name: str, family: str, desc: str, san_str: str) -> Dict:
    b = chess.Board()
    ucis = []
    for tok in san_str.split():
        if tok.endswith(".") or tok in ("1-0", "0-1", "1/2-1/2"):
            continue
        m = b.parse_san(tok)
        assert m in b.legal_moves, f"[{name}] Illegal move {tok}"
        b.push(m)
        ucis.append(m.uci())
    assert b.is_checkmate(), f"[{name}] Final position is NOT checkmate! {b.fen()} (legal: {[b.san(x) for x in b.legal_moves]})"
    cr = b.castling_xfen()
    assert cr != "-", f"[{name}] Final position lost ALL castling rights! {b.fen()}"
    n_pcs = len(b.piece_map())
    n_pawns = len(b.pieces(chess.PAWN, chess.WHITE)) + len(b.pieces(chess.PAWN, chess.BLACK))
    w_n = len(b.pieces(chess.KNIGHT, chess.WHITE))
    b_n = len(b.pieces(chess.KNIGHT, chess.BLACK))
    return {
        "name": name,
        "family": family,
        "desc": desc,
        "plies": len(ucis),
        "n_pieces": n_pcs,
        "n_pawns": n_pawns,
        "w_knights": w_n,
        "b_knights": b_n,
        "castling": cr,
        "winner": "W" if b.turn == chess.BLACK else "B",
        "fen": b.fen(),
        "san": san_str,
        "ucis": ucis,
    }


def main():
    specs: List[Tuple[str, str, str, str]] = [
        # =========================================================================
        # FAMILY 1: M6 Dark-Alphabet & Trapped-Bishop (27-29p, cr != 0) [8 cases]
        # =========================================================================
        ("F1_01_M6_29p_16p_KQkq_Qf7", "F1_DarkAlphabet",
         "M6 exact a7xNb6 + f7xNg6 + b2xNa3 (29p, 16p, KQkq) -> e3, Bc4, Qf3, Qf7#",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nc4 5. Nh4 Na3 6. bxa3 Nf6 7. Ng6 fxg6 8. e3 h6 9. Bc4 Ng8 10. Qf3 h5 11. Qf7#"),
        ("F1_02_M6_28p_ZeroKnight_16p_KQkq_Qf7", "F1_DarkAlphabet",
         "M6 28p 0-KNIGHT Dark-Alphabet: a7xNb6 + f7xNg6 + b2xNa3 + g2xNh3 (0 knights, 16p, KQkq) -> Qf7#",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nc4 5. Nh4 Na3 6. bxa3 Nf6 7. Nf5 Nh5 8. Nh4 Nf4 9. Nf5 Nh3 10. gxh3 h6 11. Nh4 b5 12. Ng6 fxg6 13. e3 h5 14. Bc4 b4 15. Qf3 g5 16. Qf7#"),
        ("F1_03_M6_28p_ZeroKnight_Qq_L2_Qf7", "F1_DarkAlphabet",
         "M6 28p 0-KNIGHT Dark-Alphabet + L2 rook-cage tag Qq: a7xNb6 + f7xNg6 + b2xNa3 + g2xNh3 -> Qf7#",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nc4 5. Rg1 Nf6 6. Rh1 Rg8 7. Nh4 Rh8 8. Nf5 Na3 9. bxa3 Nh5 10. Nh4 Nf4 11. Nf5 Nh3 12. gxh3 h6 13. Nh4 b5 14. Ng6 fxg6 15. e3 h5 16. Bc4 b4 17. Qf3 g5 18. Qf7#"),
        ("F1_04_M6_28p_ZeroKnight_c2xb3_g2xh3_Qf7", "F1_DarkAlphabet",
         "M6 28p 0-KNIGHT self-blocking c2xNb3 + g2xNh3 + a7xNb6 + f7xNg6 (16p, KQkq) -> Qf7#",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nb3 5. cxb3 Nf6 6. Nh4 Nh5 7. Nf5 Nf4 8. Ng3 Nh3 9. gxh3 h6 10. Nh5 b5 11. Nf4 h5 12. Ng6 fxg6 13. e3 b4 14. Bc4 g5 15. Qf3 g4 16. Qf7#"),
        ("F1_05_M6_28p_ZeroKnight_KQkq_Bxg6", "F1_DarkAlphabet",
         "M6 28p 0-KNIGHT Dark-Alphabet: f7xNe6 + h7xNg6 + b2xNa3 + g2xNh3 (KQkq) -> e3, Bd3, Bxg6#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Ne6 fxe6 4. Nc3 Nc4 5. Na4 Na3 6. bxa3 Nf6 7. Nc5 Nh5 8. Nb3 Nf4 9. Nd4 Nh3 10. gxh3 a6 11. Nf3 a5 12. Nh4 a4 13. Ng6 hxg6 14. e3 g5 15. Bd3 e5 16. Bxg6#"),
        ("F1_06_M6_28p_ZeroKnight_BlackWin_KQkq_Qf2", "F1_DarkAlphabet",
         "M6 28p 0-KNIGHT Black-win (0-1) Dark-Alphabet: a2xNb3 + f2xNg3 + b7xNa6 + g7xNh6 (KQkq) -> Qf2#",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nc5 Nb3 4. axb3 Nf6 5. Na6 bxa6 6. Nf3 Nh5 7. Ne5 Ng3 8. fxg3 h6 9. Ng4 h5 10. Nh6 gxh6 11. b4 e6 12. h3 Bc5 13. b5 Qf6 14. h4 Qf2#"),
        ("F1_07_M6_27p_ZeroKnight_KQkq_Qxg6", "F1_DarkAlphabet",
         "M6 27p 0-KNIGHT Dark-Alphabet: f7xNe6 + h7xNg6 + b2xNa3 + g2xNh3 (KQkq) -> Qg4, Qxg6#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Ne6 fxe6 4. Nc3 Nc4 5. Na4 Na3 6. bxa3 Nf6 7. Nc5 Nh5 8. Nb3 Nf4 9. Nd4 Nh3 10. gxh3 a6 11. Nf3 a5 12. Nh4 a4 13. Ng6 hxg6 14. e3 b6 15. Bd3 b5 16. Qg4 b4 17. Qxg6#"),
        ("F1_08_M6_29p_16p_Kk_b2xa3_Qf7", "F1_DarkAlphabet",
         "M6 29p 16p Kk (L2 a-rook cages): a7xNb6 + f7xNg6 + b2xNa3 -> e3, Bc4, Qf3, Qf7#",
         "1. Nc3 Nc6 2. Rb1 Rb8 3. Ra1 Ra8 4. Na4 Na5 5. Nb6 axb6 6. Nf3 Nc4 7. Nh4 Na3 8. bxa3 Nf6 9. Ng6 fxg6 10. e3 Ng8 11. Bc4 h6 12. Qf3 h5 13. Qf7#"),

        # =========================================================================
        # FAMILY 2: Knight-Starved Door-6 (E6) Corridor (25-29p, cr != 0) [9 cases]
        # =========================================================================
        ("F2_01_M4_V1_29p_16p_KQkq_Qf7", "F2_Door6_Starved",
         "M4 exact Candidate V1 (29p, 16p, KQkq, 0 Black knights): f2xNe3 + e3xNd4 + f7xNe6 -> Qf7#",
         "1. Nf3 Nf6 2. Ng5 Ng8 3. Ne6 Nf6 4. Na3 Ng4 5. Nc4 Ne3 6. fxe3 Nc6 7. Ne5 Nd4 8. exd4 fxe6 9. e3 a6 10. Qf3 h6 11. Qf7#"),
        ("F2_02_E6_28p_ZeroKnight_PureAFH_KQkq_Bxg6", "F2_Door6_Starved",
         "Pure Door-6 {a,f,h} ONLY: a2xNb3 + h2xNg3 + f7xNe6 + h7xNg6 (28p, 0 knights, KQkq) -> Bxg6#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Ne6 fxe6 4. Nc3 Nb3 5. axb3 Nf6 6. Na4 Nh5 7. Nc5 Ng3 8. hxg3 a6 9. Nd3 a5 10. Nf4 a4 11. Ng6 hxg6 12. e3 g5 13. Bd3 e5 14. Bxg6#"),
        ("F2_03_E6_29p_0BKnights_KQkq_PawnMate_exf7", "F2_Door6_Starved",
         "M10 E6 Pawn-March Checkmate exf7# (29p, 0 Black knights, KQkq): a2xNb3 + f2xNe3 + e3..e6xf7#",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Ng5 a4 12. exf7#"),
        ("F2_04_E6_29p_0WKnights_BlackWin_KQkq_exf2", "F2_Door6_Starved",
         "M10 E6 Black-win Pawn-March Checkmate exf2# (29p, 0 White knights, KQkq): a7xNb6 + f7xNe6 + e6..e3xf2#",
         "1. Nc3 Nf6 2. Na4 Nc6 3. Nb6 axb6 4. Nf3 Na5 5. Ng5 Nc4 6. Ne6 fxe6 7. a3 e5 8. h3 e4 9. a4 e3 10. h4 Ng4 11. a5 exf2#"),
        ("F2_05_E6_25p_0BKnights_KQ_Nxd8_Nxf8_f8Q", "F2_Door6_Starved",
         "M10 Lemma P2: Door-6 pawn march + frozen Nxd8 & Nxf8 + f8=Q# (KQ intact, 0 Black knights)",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Ng5 a4 12. Nb4 a3 13. Nc6 h4 14. Nxd8 a2 15. Nh7 g6 16. Nxf8 h3 17. Ng6 Rh7 18. exf7+ Kd8 19. f8=Q#"),
        ("F2_06_E6_25p_0BKnights_KQ_PromoR_f8R", "F2_Door6_Starved",
         "M10 Lemma P2: Door-6 pawn march + frozen Nxd8 & Nxf8 + UNDERPROMOTION f8=R# (KQ intact)",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Ng5 a4 12. Nb4 a3 13. Nc6 h4 14. Nxd8 a2 15. Nh7 g6 16. Nxf8 h3 17. Ng6 Rh7 18. exf7+ Kd8 19. f8=R#"),
        ("F2_07_E6_26p_0BKnights_KQ_PromoN_f8N", "F2_Door6_Starved",
         "M10 Lemma P2: Door-6 pawn march + UNDERPROMOTION TO KNIGHT f8=N# (KQ intact, 0 Black knights!)",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Ng5 a4 12. Nb4 a3 13. Nc6 h4 14. Nxd8 a2 15. Nh7 g6 16. Nxf8 h3 17. Ng6 d6 18. exf7+ Kd7 19. Nf4 Rh7 20. Nh5 Rh8 21. Ng7 Rh7 22. Nxb7 Rh8 23. d3 Rh7 24. Qd2 Rh8 25. Qc3 Rh7 26. f8=N#"),
        ("F2_08_E6_27p_0BKnights_KQkq_Nxc8_Nxf8_Qf7", "F2_Door6_Starved",
         "Door-6 27p 0-Black-knight + BOTH frozen Nxc8 & Nxf8 captured (KQkq!) -> Bc4, Qf3, Qxf7#",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. Ng5 h6 9. Nh7 a5 10. Nxf8 h5 11. Ng6 a4 12. Nge5 a3 13. Nb4 h4 14. Nd5 g6 15. Nb6 g5 16. Nxc8 g4 17. Ng6 a2 18. e4 h3 19. e3 g3 20. Bc4 b6 21. Qf3 b5 22. Qxf7#"),
        ("F2_09_E6_29p_0BKnights_KQkq_f2xe3_f7xg6_Qf7", "F2_Door6_Starved",
         "Door-6 29p 0-Black-knight pure {a,f} captures ONLY: a2xNb3 + f2xNe3 + f7xNg6 (16p, KQkq!) -> Bc4, Qf3, Qf7#",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. Nh4 h6 9. Ng6 fxg6 10. Nf2 a5 11. e4 h5 12. e3 a4 13. Bc4 h4 14. Qf3 a3 15. Qf7#"),

        # =========================================================================
        # FAMILY 3: M3 Regime B Single-Castling-Right {K}/{Q}/{k} via L1/L2/L3'/L4 [6 cases]
        # =========================================================================
        ("F3_01_RegimeB_K_only_L2_L3p_Qxf8", "F3_RegimeB_SingleCR",
         "M3 Regime B {K}-only (26p): L2 Ra1-b1-a1 + L3' Nxd8, Kd8 + a2xNb3 + h2xNg3 -> Qxf8#",
         "1. Nc3 Nf6 2. Rb1 Nc6 3. Ra1 Na5 4. Na4 Nb3 5. axb3 Nh5 6. Nf3 Ng3 7. hxg3 a6 8. Ng5 h6 9. Nxf7 a5 10. Nxd8 Kxd8 11. e3 b6 12. Bc4 Rh7 13. Qf3 Ra6 14. Qf7 Ra8 15. Qxf8#"),
        ("F3_02_RegimeB_K_only_L2_L3p_PromoQ_f8Q", "F3_RegimeB_SingleCR",
         "M3 Regime B {K}-only (25p, 0 Black knights): L2 Ra1-b1-a1 + E6 a2xb3, f2xe3 + L3' Nxd8 + f8=Q#",
         "1. Nc3 Nf6 2. Rb1 Nc6 3. Ra1 Na5 4. Na4 Nb3 5. axb3 Ng4 6. Nf3 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Ng5 h4 12. Nc5 a4 13. Nd3 a3 14. Nb4 h3 15. Nc6 g6 16. Nxd8 a2 17. Nh7 g5 18. Nxf8 Rh7 19. Ng6 g4 20. exf7+ Kd8 21. f8=Q#"),
        ("F3_03_RegimeB_Q_only_L2_L3p_PromoQ_f8Q", "F3_RegimeB_SingleCR",
         "M3 Regime B {Q}-only (25p, 0 Black knights): L2 Rh1-g1-h1 + E6 a2xb3, f2xe3 + L3' Nxd8 + f8=Q#",
         "1. Nf3 Nf6 2. Rg1 Nc6 3. Rh1 Na5 4. Nc3 Nb3 5. axb3 Ng4 6. Nd4 Ne3 7. fxe3 a6 8. e4 h6 9. e5 a5 10. e6 h5 11. Nf3 a4 12. Ne4 a3 13. Nfg5 h4 14. Nc5 a2 15. Nxb7 g6 16. Nxd8 h3 17. Nh7 g5 18. Nxf8 Rh7 19. Ng6 g4 20. exf7+ Kd8 21. f8=Q#"),
        ("F3_04_RegimeB_K_only_L2_L4_PawnlessOO_Qxh7", "F3_RegimeB_SingleCR",
         "M3 L4 Pawnless Castling (Black O-O after Nxf8!) + White {K}-only (L2 Ra1-b1-a1) + 0 Black knights -> Qxh7#",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Rb1 Na5 4. Ra1 Nb3 5. axb3 Ng4 6. Ng5 Ne3 7. fxe3 a6 8. Ne6 a5 9. Nxf8 a4 10. Ng6 b6 11. Nf4 O-O 12. e4 a3 13. e5 b5 14. e3 b4 15. Bd3 c6 16. Qh5 c5 17. Qxh7#"),
        ("F3_05_RegimeB_Q_only_L1_Nxa8_L3p_Qxf8", "F3_RegimeB_SingleCR",
         "M3 Regime B {Q}-only (24p): L2 Rh1-g1-h1 + L1 Nxa8 + L3' Kd8 + 0 Black knights -> Qxf8#",
         "1. Nf3 Nf6 2. Rg1 Nc6 3. Rh1 Na5 4. Nc3 Nb3 5. axb3 Ng4 6. Nd4 Ne3 7. fxe3 a6 8. Ndb5 a5 9. Nd5 a4 10. Ndc7+ Qxc7 11. Nxc7+ Kd8 12. Nxa8 a3 13. e4 h6 14. e3 h5 15. Bc4 h4 16. Qf3 g6 17. Qf7 Rh6 18. Qxf8#"),
        ("F3_06_RegimeB_k_only_BlackWin_L4_WhiteOO_Qxh2", "F3_RegimeB_SingleCR",
         "M3 L4 Pawnless Castling Black-win (0-1): White plays O-O after nxf1, Black retains {k}-only (L2 ra8-b8-a8) -> Qxh2#",
         "1. Nc3 Nf6 2. Na4 Nc6 3. Nb6 axb6 4. Nf3 Rb8 5. Ng5 Ra8 6. Ne4 Ng4 7. a3 Ne3 8. a4 Nxd1 9. a5 Ne3 10. a6 Nxf1 11. b3 Ng3 12. b4 Ne4 13. O-O e6 14. b5 Bd6 15. c3 Qh4 16. d3 Qxh2#"),

        # =========================================================================
        # FAMILY 4: En Passant (e.p.#) & M10 Lemma P3 E6 + Immediate-EP [3 cases]
        # =========================================================================
        ("F4_01_EP_DiscoveredMate_KQkq_exf6ep", "F4_EnPassant",
         "M4 Mechanism 3: Direct Discovered En Passant Checkmate exf6 e.p.# with ALL FOUR castling rights KQkq intact!",
         "1. Nf3 Nf6 2. Nc3 Nc6 3. Na4 Na5 4. Nc5 Nb3 5. axb3 Ng4 6. Nd3 Ne3 7. fxe3 a6 8. Ng5 h6 9. Ne6 a5 10. Nxf8 a4 11. Ng6 a3 12. Nxe7 a2 13. Ng6 h5 14. Nf8 h4 15. Ne6 h3 16. Nxd8 g6 17. Nxb7 g5 18. e4 g4 19. e5 c6 20. Nf4 c5 21. Ng6 c4 22. e3 c3 23. Bc4 cxb2 24. Qg4 b1=Q 25. Qe4 f5 26. exf6#"),
        ("F4_02_M10_P3_E6_ImmediateEP_gxh3ep_KQkq_Qf2", "F4_EnPassant",
         "M10 Lemma P3 Open Sub-Corridor: E6 f7xNg6 + g6-g5-g4 + h2-h4 + g4xh3 e.p. (KQkq!) -> immediate Qf2#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Nh3 Nb3 4. axb3 Nf6 5. Nc3 Nh5 6. Ne4 Ng3 7. fxg3 a6 8. Nf4 a5 9. Ng6 fxg6 10. b4 g5 11. c3 g4 12. h4 gxh3 13. Nc5 e6 14. b5 Bc5 15. b6 Qf6 16. c4 Qf2#"),
        ("F4_03_EP_DiscoveredMate_BlackWin_KQkq_exf3ep", "F4_EnPassant",
         "M4 Mechanism 3: Black-win (0-1) Direct Discovered En Passant Checkmate exf3 e.p.# with KQkq intact!",
         "1. Nc3 Nf6 2. Na4 Nc6 3. Nb6 axb6 4. Nf3 Na5 5. Nh4 Nc4 6. Ng6 fxg6 7. a3 Ng4 8. h3 Nge3 9. a4 Nxf1 10. a5 Ng3 11. a6 Nxe2 12. b3 Ng3 13. b4 Nf1 14. b5 Nfe3 15. c3 Nxd1 16. g3 Ndb2 17. h4 e5 18. g4 e4 19. h5 Nd6 20. g5 Nf5 21. a7 Ng3 22. c4 Bc5 23. h6 Qg5 24. hxg7 Qe5 25. f4 exf3#"),

        # =========================================================================
        # FAMILY 5: M3 Fianchetto-Lock & Knight-Plug Smothered Mates [3 cases]
        # =========================================================================
        ("F5_01_M3_Foil1_29p_KQkq_Ng7", "F5_Fianchetto_Smothered",
         "M3 Foil 1 (29p, KQkq) Fianchetto-Lock Smothered Mate Ng7#",
         "1. Nf3 g6 2. Nc3 Bg7 3. Nb5 Bh6 4. Nbd4 Bf8 5. Ne5 f6 6. Ng6 Nh6 7. Nxf8 Nf7 8. Nb3 h6 9. Nd4 Na6 10. Nf5 Nc5 11. Nh4 Ne4 12. Nf5 Neg5 13. Nh4 Nh7 14. Nf5 Nxf8 15. Ng7#"),
        ("F5_02_Smothered_32p_16p_KQkq_Nd6", "F5_Fianchetto_Smothered",
         "32-piece 0-capture KQkq Smothered Mate Nd6# (c6, e6, Ne7 plugging e7!)",
         "1. Nc3 e6 2. Nb5 c6 3. Nc3 Ne7 4. Ne4 a6 5. Nd6#"),
        ("F5_03_Smothered_30p_KnightPlug_KQkq_Nd6", "F5_Fianchetto_Smothered",
         "30p KQkq Smothered Mate Nd6# after a7xNb6 + a2xNb3 + c6/e6/Ne7!",
         "1. Nc3 Nc6 2. Na4 Na5 3. Nb6 axb6 4. Nf3 Nb3 5. axb3 Nf6 6. Ng5 e6 7. Ne4 Ng8 8. Nc3 c6 9. Ne4 Ne7 10. Nd6#"),

        # =========================================================================
        # FAMILY 6: R4 Cold-Referee Lead — Corner/Back-Rank Trapped Knights [6 cases]
        # =========================================================================
        ("F6_01_R4_Pkill_TrappedNc1_28p_KQkq_Qxf7", "F6_TrappedKnights_R4",
         "R4 exact P_kill prefix (trapped nc1!) + exd6 -> e3, Bc4, Ne5, Qh5, Qxf7# (KQkq)",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nbd4 Ne4 7. Nb5 Nd6 8. Nxd6+ exd6 9. e3 a6 10. Bc4 h6 11. Ne5 a5 12. Qh5 b6 13. Qxf7#"),
        ("F6_02_R4_Pkill_TrappedNc1_28p_KQkq_cxd6_Qxf7", "F6_TrappedKnights_R4",
         "R4 exact P_kill prefix (trapped nc1!) + cxd6 -> e3, Bc4, Ne5, Qh5, Qxf7# (KQkq)",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nbd4 Ne4 7. Nb5 Nd6 8. Nxd6+ cxd6 9. e3 a6 10. Bc4 h6 11. Ne5 a5 12. Qh5 b6 13. Qxf7#"),
        ("F6_03_R4_TrappedNc1_ZeroFreeBKnights_29p_KQkq_Qf7", "F6_TrappedKnights_R4",
         "R4 Trapped-nc1 + E6 f2xNe3 + f7xNg6 (Black 2nd knight dead, 1st trapped on c1, cr=KQkq!) -> Qf7#",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nh4 Ng4 7. Ng6 fxg6 8. Nd4 Ne3 9. fxe3 a6 10. e4 h6 11. e3 a5 12. Bc4 h5 13. Qf3 a4 14. Qf7#"),
        ("F6_04_R4_CornerTrappedNa1_29p_Kkq_Qf7", "F6_TrappedKnights_R4",
         "R4 Corner-Trapped na1 (L1 Nxa1, 0 quiet moves behind Nb3+Pc2!) + E6 f2xNe3 + f7xNg6 -> Qf7# (cr=Kkq!)",
         "1. Nc3 Na6 2. Na4 Nc5 3. Nf3 Nb3 4. Nh4 Nxa1 5. Nc5 Nf6 6. Nb3 Ng4 7. Ng6 fxg6 8. Nd4 Ne3 9. fxe3 a6 10. e4 h6 11. e3 a5 12. Bc4 h5 13. Qf3 a4 14. Qf7#"),
        ("F6_05_R4_CornerTrappedNh8_WhiteKnight_28p_KQq_BlackWin_Qf2", "F6_TrappedKnights_R4",
         "R4 Corner-Trapped White Knight on h8 (L1 Nxh8, 0 quiet moves behind Nf6+Pg7!) + Black-win (0-1) Qf2# (cr=KQq!)",
         "1. Nf3 Nc6 2. Ne5 Na5 3. Ng6 Nb3 4. axb3 Nf6 5. Nxh8 Nh5 6. Nc3 Ng3 7. fxg3 h6 8. Na4 h5 9. Nb6 axb6 10. b4 e6 11. b5 Bc5 12. c3 Qf6 13. h3 Qf2#"),
        ("F6_06_R4_DoubleTrapped_Nc1_Nf1_29p_KQkq_Qf7", "F6_TrappedKnights_R4",
         "R4 DOUBLE Back-Rank Trapped Black Knights on c1 AND f1 (Nxc1 + Nxf1, cr=KQkq!) -> Ne5, Qf3, Qf7#",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Ng5 Ng4 7. Ne6 fxe6 8. Nd4 Ne3 9. Nf3 Nxf1 10. e3 a6 11. Ne5 h6 12. Qf3 a5 13. Qf7#"),

        # =========================================================================
        # FAMILY 7: Ultra-Diabolical Anti-Escape-Hatch Torture Suite (Anti-S8/S9/S10) [5 cases]
        # =========================================================================
        ("F7_01_R4_Pkill_4a3_NoNf3_cxd6_Qg3", "F7_AntiEscapeHatch",
         "R4 P_kill with 4. a3 (NO 4. Nf3, NO a3-a4!) + 8. Nxd6+ cxd6 -> Qg3# (cr=KQkq, trapped nc1!)",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. a3 Nxc1 5. Nb3 Nf6 6. Nd4 Ne4 7. Nb5 Nd6 8. Nxd6+ cxd6 9. f3 Qa5 10. Nh3 Qb4 11. Nf4 Qa4 12. h3 Qc4 13. Ng6 Qg4 14. Nh4 Qg3#"),
        ("F7_02_E6_ZeroKnight_No1plus1_PureAFH_KQkq_Qg6", "F7_AntiEscapeHatch",
         "E6 0-Knight KQkq Pure {a,f,h} captures with ZERO 1+1 pawn pushes (only a7-a6 once, e6 never moves!) + late 12. e3 -> Qg6#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Ne6 fxe6 4. Nc3 Nb3 5. axb3 Nf6 6. Na4 Nh5 7. Nc5 Nf4 8. Nd3 Nh5 9. Nf4 Ng3 10. Ng6 hxg6 11. hxg3 g5 12. e3 g4 13. Qxg4 a6 14. Qg6#"),
        ("F7_03_E6_ZeroKnight_d2d3_5CycleOnly_KQkq_Qg6", "F7_AntiEscapeHatch",
         "E6 0-Knight KQkq ZERO e2-e3 (Bf1 locked!), ONLY late 12. d3 (5-cycle ONLY, zero 3-cycles!) -> Qd2-g5-g6#",
         "1. Nf3 Nc6 2. Ng5 Na5 3. Ne6 fxe6 4. Nc3 Nb3 5. axb3 Nf6 6. Na4 Ng4 7. Nc5 Nh6 8. Nd3 Nf5 9. Nf4 Ng3 10. hxg3 a6 11. Ng6 hxg6 12. d3 g5 13. Qd2 g4 14. Qg5 a5 15. Qg6#"),
        ("F7_04_R4_TrappedNc1_FrozenE3_d2d3_5CycleOnly_Qf7", "F7_AntiEscapeHatch",
         "R4 Trapped-nc1 + 0 free Black knights + frozen f2xNe3 (NO e3-e4, NO e2-e3!) + late 10. d3 (5-cycle only!) -> Qf7#",
         "1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nh4 Ng4 7. Ng6 fxg6 8. Nd4 Ne3 9. fxe3 a6 10. d3 g5 11. Qd2 g4 12. Nf5 g3 13. Qc3 a5 14. Qxg7 a4 15. Nh6 a3 16. Qf7#"),
        ("F7_05_E6_DoubleCap_f2e3_e3d4_NoE2E3_d2d3_Qg6", "F7_AntiEscapeHatch",
         "M4 V1 double-capture f2xNe3 + e3xNd4 with NO e2-e3 and NO e3-e4, ONLY late 12. d3 (5-cycle only!) -> Qg6#",
         "1. Nf3 Nf6 2. Ng5 Ng8 3. Ne6 fxe6 4. Na3 Nf6 5. Nc4 Ng4 6. Ne5 Ne3 7. fxe3 Nc6 8. Nd3 Nd4 9. exd4 a6 10. Nf4 a5 11. Ng6 hxg6 12. d3 g5 13. Qd2 g4 14. Qg5 a4 15. Qg6#"),
    ]

    # Note: specs[14] already holds clean F2_07_E6_26p_0BKnights_KQ_PromoN_f8N above!

    verified = []
    failed = []
    for name, fam, desc, san in specs:
        try:
            rec = verify_san_game(name, fam, desc, san)
            verified.append(rec)
            print(f"  [OK] {name:56s} | {rec['n_pieces']:2d}p/{rec['n_pawns']:2d}P | N={rec['w_knights']}/{rec['b_knights']} | cr={rec['castling']:4s} | {rec['winner']}-win | {rec['plies']:2d}p")
        except Exception as e:
            failed.append((name, str(e)))
            print(f"  [ERR] {name}: {e}")

    if failed:
        print(f"\n{len(failed)} cases failed verification!")
        raise SystemExit(1)

    out_path = OUT_DIR / "adversarial_suite_bespoke.json"
    out_path.write_text(json.dumps(verified, indent=2))
    print(f"\nALL {len(verified)} bespoke adversarial standard-chess checkmates VERIFIED 100% -> {out_path}")


if __name__ == "__main__":
    main()
