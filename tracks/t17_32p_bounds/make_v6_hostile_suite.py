#!/usr/bin/env python3
"""
Extreme Hostile Diagonal-Door Red-Team Suite for Track B V6!
Constructs move-by-move FIDE-legal 32-piece zero-capture checkmates from standard startpos
(verified in chess==2.0.0) covering EVERY extreme corner-door interaction:
  - H1: WQ@b1# discovered double-check mate (a2,b2,d2 home, Bc1@c1, Ra1@a1, c2 moved!)
  - H2: WBl@b1# discovered double-check mate (a2,b2,d2 home, Bc1@c1, Ra1@a1, c2 moved!)
  - H3: WQ@g1# discovered double-check mate (e2,g2,h2 home, Bf1@f1, Rh1@h1, f2 moved!)
  - H4: WBd@g1# discovered double-check mate (e2,g2,h2 home, Bf1@f1, Rh1@h1, f2 moved!)
  - H5: WQ@b8# discovered double-check mate (a7,b7,d7 home, Bc8@c8, Ra8@a8, c7 moved!)
  - H6: 3 diagonal-door corners SIMULTANEOUSLY (WK@b1+Ra1@a1, BQ@g1+Rh1@h1, BK@g8+Rh8@h8)!
  - H7: Same-file W=b1 (via c2<->b1 door) and B=b5 (Case 4 is_W_file && s_on_file + pawn mate c4#)!
"""
import chess

def run_seq(tag, seq):
    b = chess.Board()
    for i, s in enumerate(seq):
        mv = b.parse_san(s)
        assert not b.is_capture(mv), f"{tag} ply {i+1}: capture {s}"
        b.push(mv)
    assert b.is_valid(), f"{tag}: invalid board!\n{b}"
    assert b.is_checkmate(), f"{tag}: NOT checkmate! legal={[b.san(m) for m in b.legal_moves]}\n{b}"
    assert b.occupied.bit_count() == 32
    print(f"  [OK] {tag} ({len(seq)} plies): {b.fen()}")
    return b.fen()

def verify_and_collect():
    fens = []

    # H1: WQ@b1# + Nb4# (Qc2->Qb1 so doesn't collide with Bb3!)
    fens.append(run_seq("H1_WQ_b1_double_check_mate", [
        "e3", "e6", "g3", "Ke7", "Bg2", "Kf6", "Bd5", "Kg5",
        "Bb3", "Kf5", "c4", "Ke4", "Na3", "Nf6", "Qc2+", "Ke5",
        "Qb1", "Ng8", "Nc2", "Ke4", "Nh3", "Kd3", "O-O", "d5",
        "Re1", "d4", "Ng5", "e5", "Nh3", "e4", "Nb4#",
    ]))

    # H2: WBl@b1# + Nb4# (Bb1 BEFORE Qa4->Qb3->Nc2!)
    fens.append(run_seq("H2_WBl_b1_double_check_mate", [
        "c3", "e6", "e3", "Ke7", "g3", "Kf6", "Bg2", "Kg5",
        "Bd5", "Kf5", "Bb3", "Ke4", "Na3", "Ke5", "Bc2", "Nf6",
        "Bb1", "Ng8", "Qa4", "Nf6", "Qb3", "Ng8", "Nc2", "Ke4",
        "Nh3", "Kd3", "O-O", "d5", "Re1", "d4", "Ng5", "e5",
        "Nh3", "e4", "Nb4#",
    ]))

    # H3: WQ@g1# + Ng4# (Nf6/Ng8 tempo while BK stays on c5/d5!)
    fens.append(run_seq("H3_WQ_g1_double_check_mate", [
        "d3", "d6", "b3", "Kd7", "Bb2", "Kc6", "Be5", "Kb5",
        "Bg3", "Kc5", "f4", "Nf6", "Na3", "Ng8", "Qd2", "Nf6",
        "O-O-O", "Ng8", "Nh3", "Nf6", "Qe3+", "Kc6", "Qf2", "Kd5",
        "Qg1", "Ng8", "Nf2", "Kd4", "Kb1", "Ke3", "Ka1", "d5",
        "Kb1", "d4", "Ka1", "e5", "Kb1", "e4", "Ng4#",
    ]))

    # H4: WBd@g1# + Ng4# (Bf2+ -> Kc6, then Bg1, Na3, Qd2, O-O-O, Qe3, Qg3, Nf2!)
    fens.append(run_seq("H4_WBd_g1_double_check_mate", [
        "f3", "d6", "d3", "Kd7", "b3", "Kc6", "Bb2", "Kb5",
        "Be5", "Kc5", "Bg3", "Nf6", "Nh3", "Ng8", "Bf2+", "Kc6",
        "Bg1", "Kd5", "Na3", "Nf6", "Qd2", "Ng8", "O-O-O", "Nf6",
        "Qe3", "Ng8", "Qf4", "Nf6", "Qg3", "Ng8", "Nf2", "Kd4", "Kb1", "Ke3",
        "Ka1", "d5", "Kb1", "d4", "Ka1", "e5", "Kb1", "e4", "Ng4#",
    ]))

    # H5: WQ@b8# + Nb5# (Na6 frees b8 first! a7,b7,d7 home, Bc8@c8, Ra8@a8, c7->c6!)
    fens.append(run_seq("H5_WQ_b8_double_check_mate", [
        "d4", "c6", "Qd3", "Na6", "Qf5", "f6", "Qe5", "Kf7",
        "Qb8", "Ke6", "Na3", "Nh6", "Nb5", "Nf7", "Nc7+", "Kd6",
        "c4", "Rg8", "f4", "Rh8", "f5", "Rg8", "Nb5#",
    ]))

    # H6: 3 diagonal-door corners simultaneously (WK@b1+Ra1@a1, BQ@g1+Rh1@h1, BK@g8+Rh8@h8)!
    fens.append(run_seq("H6_3corners_WK_b1_BQ_g1_BK_g8", [
        "c3", "c6", "f3", "f6", "Na3", "Qa5", "Nh3", "Qh5",
        "Kf2", "Qh4+", "Ke3", "Qg3", "Kd3", "Qf2", "Kc2", "Qg1",
        "Kb1", "Nh6", "Qa4", "Kf7", "Qh4", "Kg8", "Qh5", "Na6",
        "Ng5", "Nf5", "Qf7#",
    ]))

    # H7: Same-file W=b1 (via c2<->b1 door, a2,b2,d2 home!) and B=b5 (Case 4 + vertical Qb3#!)
    fens.append(run_seq("H7_WK_b1_same_file_BK_b5", [
        "c3", "e6", "f3", "Ke7", "Kf2", "Kd6", "Na3", "Kc5",
        "Nc2", "Kb5", "Ne1", "a5", "Ke3", "b6", "Kd3", "c5",
        "Kc2", "Ba6", "Kb1", "Qc7", "g3", "Qc6", "Bh3", "Ne7",
        "e3", "Rg8", "Qc2", "Rh8", "Qb3#",
    ]))

    out = "/Users/computer/checkmate-work/tracks/t17_32p_bounds/v6_hostile_corners.fens"
    with open(out, "w") as f:
        for fn in fens:
            f.write(fn + "\n")
    print(f"[ALL {len(fens)} EXTREME HOSTILE DIAGONAL-DOOR FIDE 32P CHECKMATES VERIFIED!]")

if __name__ == "__main__":
    verify_and_collect()
