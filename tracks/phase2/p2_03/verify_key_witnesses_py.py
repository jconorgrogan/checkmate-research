#!/usr/bin/env python3
"""
Independent Clean-Room python-chess 2.0.0 Verifier for P2-03 Flagship Dual-Starter Witnesses.
Replays every witness in `p2_03_key_witnesses.tsv` from BOTH:
  - s_0       = chess.Board() (startpos, White to move)
  - tau(s_0)  = chess.Board() with board.turn = chess.BLACK (startpos is tau-symmetric!)
Asserts move legality at every ply, cr == 0, exact 4-field StateKey (board, stm, cr=0, eff_ep),
and exact raw_ep consistency (including the V_{0,FEN} A_+(R3) witness!).
Runs in <0.5s single-threaded locally (obeys Hard Silent-Mac Rule).
"""
assert __debug__, "Assertions must remain enabled (strictly no -O!)"

import csv
import os
import chess

TSV_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "p2_03_key_witnesses.tsv")


def eff_ep_str(b: chess.Board) -> str:
    if b.ep_square is not None and b.has_legal_en_passant():
        return chess.square_name(b.ep_square)
    return "-"


def raw_ep_str(b: chess.Board) -> str:
    return chess.square_name(b.ep_square) if b.ep_square is not None else "-"


def replay(from_tau: bool, uci_str: str) -> chess.Board:
    b = chess.Board()
    if from_tau:
        # tau(startpos) == startpos with Black to move (startpos board & KQkq are rank-mirror invariant!)
        b = b.mirror()
        assert b.board_fen() == chess.STARTING_BOARD_FEN
        assert b.turn == chess.BLACK
        assert b.castling_rights == chess.BB_CORNERS
    for tok in uci_str.strip().split():
        m = chess.Move.from_uci(tok)
        assert m in b.legal_moves, f"Illegal move {tok} from {b.fen()} (from_tau={from_tau})"
        b.push(m)
    return b


def main() -> None:
    assert os.path.exists(TSV_PATH), f"Missing {TSV_PATH}"
    rows = []
    with open(TSV_PATH, newline="") as f:
        reader = csv.DictReader(f, delimiter="\t")
        for r in reader:
            rows.append(r)

    assert len(rows) == 19, f"Expected 19 witnesses, got {len(rows)}"
    print(f"=== P2-03 CLEAN-ROOM PYTHON-CHESS ({chess.__version__}) DUAL-STARTER VERIFIER ===")
    for i, r in enumerate(rows, 1):
        label = r["label"]
        exp_fen4 = r["target_fen4"]
        exp_raw_w = r["raw_ep_W"]
        exp_raw_b = r["raw_ep_B"]
        plies_w = int(r["plies_W"])
        plies_b = int(r["plies_B"])

        bW = replay(False, r["gW_ucis"])
        bB = replay(True, r["gB_ucis"])

        assert len(bW.move_stack) == plies_w
        assert len(bB.move_stack) == plies_b
        assert bW.castling_rights == 0, f"{label}: gW nonzero cr"
        assert bB.castling_rights == 0, f"{label}: gB nonzero cr"

        # Exact 4-field V_leg match (board, stm, cr=0, eff_ep)
        got_w_fen4 = f"{bW.board_fen()} {'w' if bW.turn == chess.WHITE else 'b'} - {eff_ep_str(bW)}"
        got_b_fen4 = f"{bB.board_fen()} {'w' if bB.turn == chess.WHITE else 'b'} - {eff_ep_str(bB)}"
        assert got_w_fen4 == exp_fen4, f"{label}: gW mismatch {got_w_fen4} != {exp_fen4}"
        assert got_b_fen4 == exp_fen4, f"{label}: gB mismatch {got_b_fen4} != {exp_fen4}"

        # Exact raw_ep match
        assert raw_ep_str(bW) == exp_raw_w, f"{label}: raw_ep_W {raw_ep_str(bW)} != {exp_raw_w}"
        assert raw_ep_str(bB) == exp_raw_b, f"{label}: raw_ep_B {raw_ep_str(bB)} != {exp_raw_b}"

        # For A_+(R3) witness, additionally verify raw_ep_W == "-" and raw_ep_B != "-" and eff_ep == "-"!
        if label == "V0FEN_Aplus_R3_witness":
            assert exp_raw_w == "-" and exp_raw_b != "-" and eff_ep_str(bW) == "-"

        print(f"  [{i:2d}/19 PASS] {label:<36} | plies W={plies_w:3d}, B={plies_b:3d} | eff_ep={eff_ep_str(bW):<2} | raw_ep W/B={exp_raw_w}/{exp_raw_b}")

    print(f"=== ALL {len(rows)} / {len(rows)} FLAGSHIP DUAL-STARTER WITNESSES CERTIFIED IN PYTHON-CHESS {chess.__version__} (0 ERRORS) ===")


if __name__ == "__main__":
    main()
