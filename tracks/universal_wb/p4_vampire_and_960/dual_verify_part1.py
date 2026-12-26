#!/Users/computer/checkmate-work/.venv/bin/python
"""
Independent Clean-Room Dual-Engine Verification of Part 1 (Standard Chess Red-Team Hunt).
Replays ALL 1,040 (s0 -> M, s0^dagger -> M) pairs from redteam_results.txt in python-chess (NO -O),
verifying strict FIDE legality, checkmate, non-zero castling rights, and exact 4-field state identity.
"""
import collections
import json
from pathlib import Path
import chess

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960")
S0_DAGGER_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1"


def replay_uci(start_fen: str, ucis: list[str]) -> tuple[chess.Board, list[str]]:
    b = chess.Board(start_fen)
    sans = []
    for u in ucis:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} in {b.fen()}"
        sans.append(b.san(m))
        b.push(m)
    return b, sans


def eff_ep(b: chess.Board):
    return b.ep_square if b.has_legal_en_passant() else None


def main():
    lines = [ln.strip() for ln in (OUT_DIR / "redteam_results.txt").read_text().splitlines() if ln.strip()]
    total = 0
    solved = 0
    distinct_targets = set()
    piece_hist = collections.Counter()
    cr_hist = collections.Counter()
    winner_hist = collections.Counter()
    fam_counts = collections.Counter()
    strat_counts = collections.Counter()
    showcase = {}

    showcase_names = {
        "F2_01_M4_V1_29p_16p_KQkq_Qf7",
        "F2_02_E6_28p_ZeroKnight_PureAFH_KQkq_Bxg6",
        "F2_03_E6_29p_0BKnights_KQkq_PawnMate_exf7",
        "F2_04_E6_29p_0WKnights_BlackWin_KQkq_exf2",
        "F2_07_E6_26p_0BKnights_KQ_PromoN_f8N",
        "F2_08_E6_27p_0BKnights_KQkq_Nxc8_Nxf8_Qf7",
        "F2_09_E6_29p_0BKnights_KQkq_f2xe3_f7xg6_Qf7",
        "F4_01_EP_DiscoveredMate_KQkq_exf6ep",
        "F4_03_EP_DiscoveredMate_BlackWin_KQkq_exf3ep",
        "F6_01_R4_Pkill_TrappedNc1_28p_KQkq_Qxf7",
        "F6_03_R4_TrappedNc1_ZeroFreeBKnights_29p_KQkq_Qf7",
        "F6_06_R4_DoubleTrapped_Nc1_Nf1_29p_KQkq_Qf7",
        "F7_01_R4_Pkill_4a3_NoNf3_cxd6_Qg3",
        "F7_03_E6_ZeroKnight_d2d3_5CycleOnly_KQkq_Qg6",
        "F7_04_R4_TrappedNc1_FrozenE3_d2d3_5CycleOnly_Qf7",
        "F7_05_E6_DoubleCap_f2e3_e3d4_NoE2E3_d2d3_Qg6",
        "Auto_R4_TrappedKnights_Pkill_cxd6_10",
    }

    for ln in lines:
        total += 1
        assert ln.startswith("SOLVED "), f"Found non-SOLVED line: {ln[:100]}"
        header, s0_part, s0d_part = ln.split(" | ")
        toks = header.split()
        name = toks[1]
        fam = toks[2]
        strat = [t for t in toks if t.startswith("strat=")][0].split("=", 1)[1]
        assert s0_part.startswith("S0:") and s0d_part.startswith("S0D:")
        s0_ucis = s0_part[3:].strip().split()
        s0d_ucis = s0d_part[4:].strip().split()

        b1, san1 = replay_uci(chess.STARTING_FEN, s0_ucis)
        b2, san2 = replay_uci(S0_DAGGER_FEN, s0d_ucis)

        assert b1.is_checkmate(), f"{name}: s0 target not checkmate!"
        assert b2.is_checkmate(), f"{name}: s0^dagger target not checkmate!"
        assert b1.castling_rights != 0, f"{name}: cr == 0!"
        assert b1.board_fen() == b2.board_fen(), f"{name}: board mismatch!"
        assert b1.turn == b2.turn, f"{name}: turn mismatch!"
        assert b1.castling_rights == b2.castling_rights, f"{name}: cr mismatch!"
        assert eff_ep(b1) == eff_ep(b2), f"{name}: eff_ep mismatch!"

        solved += 1
        key = (b1.board_fen(), b1.turn, b1.castling_rights, eff_ep(b1))
        distinct_targets.add(key)
        piece_hist[len(b1.piece_map())] += 1
        cr_hist[b1.castling_xfen()] += 1
        winner_hist["W-win" if b1.turn == chess.BLACK else "B-win"] += 1
        fam_counts[fam] += 1
        strat_prefix = strat.split("_")[0]
        strat_counts[strat_prefix] += 1

        if name in showcase_names:
            showcase[name] = {
                "family": fam,
                "strat": strat,
                "fen": b1.fen(),
                "pieces": len(b1.piece_map()),
                "cr": b1.castling_xfen(),
                "winner": "W" if b1.turn == chess.BLACK else "B",
                "s0_plies": len(s0_ucis),
                "s0d_plies": len(s0d_ucis),
                "s0_san": " ".join(san1),
                "s0d_san": " ".join(san2),
                "s0d_uci": " ".join(s0d_ucis),
            }

    print(f"[DUAL-ENGINE VERIFY] 100% PASSED: {solved} / {total} pairs verified in python-chess (no -O)!")
    print(f"Distinct checkmate states (exact 4-tuple): {len(distinct_targets)}")
    print(f"Winner split: {dict(winner_hist)}")
    print(f"Piece count distribution: {dict(sorted(piece_hist.items()))}")
    print(f"Castling rights distribution: {dict(cr_hist.most_common())}")
    print(f"Strategy layer distribution: {dict(sorted(strat_counts.items()))}")
    print(f"Family counts: {dict(sorted(fam_counts.items()))}")

    (OUT_DIR / "part1_dual_verified_summary.json").write_text(json.dumps({
        "total": total,
        "solved": solved,
        "distinct_targets": len(distinct_targets),
        "winner_hist": dict(winner_hist),
        "piece_hist": dict(sorted(piece_hist.items())),
        "cr_hist": dict(cr_hist),
        "strat_counts": dict(sorted(strat_counts.items())),
        "fam_counts": dict(sorted(fam_counts.items())),
        "showcase": showcase,
    }, indent=2))
    print("\n--- Showcase Verified s0^dagger Witnesses ---")
    for k in sorted(showcase):
        s = showcase[k]
        print(f"  {k} ({s['pieces']}p, cr={s['cr']}, {s['s0_plies']}p -> {s['s0d_plies']}p, {s['strat']}):")
        print(f"    s0^dagger SAN: {s['s0d_san']}")


if __name__ == "__main__":
    main()
