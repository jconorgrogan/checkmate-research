#!/usr/bin/env python3
"""
P2-10 Independent End-to-End FIDE 2023 Cross-Validator in python-chess (`assert __debug__`).

Verifies 1,000+ reconstructed full FIDE games from `sample_1000_fide_games.jsonl`:
  1. Every move from s0^dag is legal in python-chess.
  2. Zero premature terminal states (`board.is_game_over(claim_draw=False)`).
  3. Exact FIDE 75-move rule:
     - `board.halfmove_clock < 150` at EVERY non-final ply;
     - At final ply: `<= 150` if checkmate, `< 150` if non-checkmate;
     - Recomputed `max_hm` matches C++20 `max_hm` verbatim.
  4. Exact FIDE 5-fold repetition rule:
     - `not board.is_fivefold_repetition()` at every ply;
     - Exact `_transposition_key()` max multiplicity `== 1` (loop-erased!) and matches C++20 `max_rep`.
  5. Exact target match:
     - `board_fen()` and `turn` match `target_fen4`;
     - If `board_only == False`, exact `castling_xfen()` and effective EP square match;
     - Exact `is_checkmate() == is_mate`.
  6. Exact vertical-mirror (`tau`) replay from standard WTM `chess.Board()` (`s_0`):
     - Confirms `s_0^dag ~> Q` is bijectively equivalent to a legal WTM FIDE game `s_0 ~> tau(Q)`
       with identical `max_hm`, `max_rep == 1`, and checkmate status.
"""

import argparse
import collections
import json
import sys
import time
import chess

assert __debug__, "Must run Python WITHOUT -O so all assertions are active!"

S0_DAG_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1"


def mirror_uci(uci: str) -> str:
    """Vertical rank reflection (rank r -> 9 - r) for tau-mirror WTM replay."""
    def flip_sq(sq_s: str) -> str:
        f = sq_s[0]
        r = str(9 - int(sq_s[1]))
        return f + r
    out = flip_sq(uci[0:2]) + flip_sq(uci[2:4])
    if len(uci) > 4:
        out += uci[4:]
    return out


def effective_ep_str(b: chess.Board) -> str:
    return chess.square_name(b.ep_square) if b.has_legal_en_passant() else "-"


def fen4_of(b: chess.Board) -> str:
    turn_s = "w" if b.turn == chess.WHITE else "b"
    return f"{b.board_fen()} {turn_s} {b.castling_xfen()} {effective_ep_str(b)}"


def verify_one_game(rec: dict, line_no: int) -> dict:
    dag_moves = rec["dag_moves"]
    orig_moves = rec.get("orig_moves", [])
    target_fen4 = rec["target_fen4"]
    board_only = bool(rec["board_only"])
    is_mate = bool(rec["is_mate"])
    cpp_max_hm = int(rec["max_hm"])
    cpp_max_rep = int(rec["max_rep"])

    # 1. If orig_moves is provided, verify orig_moves from s0 reaches target_fen4!
    if orig_moves:
        bo = chess.Board()
        for i, uci in enumerate(orig_moves):
            mv = chess.Move.from_uci(uci)
            assert bo.is_legal(mv), f"line {line_no}: orig_moves illegal at ply {i+1}: {uci}"
            bo.push(mv)
        assert fen4_of(bo) == target_fen4, (
            f"line {line_no}: orig_moves end mismatch: got {fen4_of(bo)} want {target_fen4}"
        )
        assert bo.is_checkmate() == is_mate, f"line {line_no}: orig mate flag mismatch"

    # 2. Replay dag_moves from s0^dag with full FIDE 2023 checks!
    b = chess.Board(S0_DAG_FEN)
    seen = collections.Counter()
    seen[b._transposition_key()] += 1
    max_hm = 0
    max_nonfinal_hm = 0
    max_rep = 1

    L = len(dag_moves)
    assert L > 0, f"line {line_no}: empty dag_moves"

    for i, uci in enumerate(dag_moves):
        mv = chess.Move.from_uci(uci)
        assert b.is_legal(mv), f"line {line_no}: dag_moves illegal at ply {i+1}/{L}: {uci} on {b.fen()}"
        b.push(mv)
        hm = b.halfmove_clock
        if hm > max_hm:
            max_hm = hm
        is_last = (i + 1 == L)
        if not is_last:
            if hm > max_nonfinal_hm:
                max_nonfinal_hm = hm
            assert hm < 150, f"line {line_no}: FIDE 75-move draw at non-final ply {i+1}: hm={hm}"
            assert not b.is_game_over(claim_draw=False), (
                f"line {line_no}: premature game over at ply {i+1}/{L}: {b.outcome(claim_draw=False)}"
            )
        else:
            if is_mate:
                assert hm <= 150, f"line {line_no}: checkmate beyond ply 150: hm={hm}"
            else:
                assert hm < 150, f"line {line_no}: non-mate hit FIDE 75-move draw: hm={hm}"

        assert not b.is_fivefold_repetition(), f"line {line_no}: fivefold repetition at ply {i+1}"
        k = b._transposition_key()
        seen[k] += 1
        if seen[k] > max_rep:
            max_rep = seen[k]

    # 3. Exact target match
    t_parts = target_fen4.split()
    t_bfen, t_turn, t_cr, t_ep = t_parts[0], t_parts[1], t_parts[2], t_parts[3]
    got_turn = "w" if b.turn == chess.WHITE else "b"
    assert b.board_fen() == t_bfen, f"line {line_no}: board mismatch: got {b.board_fen()} want {t_bfen}"
    assert got_turn == t_turn, f"line {line_no}: stm mismatch: got {got_turn} want {t_turn}"
    if not board_only:
        assert b.castling_xfen() == t_cr, f"line {line_no}: CR mismatch: got {b.castling_xfen()} want {t_cr}"
        assert effective_ep_str(b) == t_ep, f"line {line_no}: EP mismatch: got {effective_ep_str(b)} want {t_ep}"
    assert b.is_checkmate() == is_mate, f"line {line_no}: mate mismatch: got {b.is_checkmate()} want {is_mate}"
    assert max_hm == cpp_max_hm, f"line {line_no}: max_hm mismatch: py={max_hm} cpp={cpp_max_hm}"
    assert max_rep == cpp_max_rep, f"line {line_no}: max_rep mismatch: py={max_rep} cpp={cpp_max_rep}"
    assert max_rep == 1, f"line {line_no}: expected loop-erased max_rep=1, got {max_rep}"

    # 4. Exact tau-mirror replay from standard WTM s_0!
    bm = chess.Board()
    mseen = collections.Counter()
    mseen[bm._transposition_key()] += 1
    m_max_hm = 0
    m_max_rep = 1
    for i, uci in enumerate(dag_moves):
        mmv = chess.Move.from_uci(mirror_uci(uci))
        assert bm.is_legal(mmv), f"line {line_no}: tau-mirror illegal at ply {i+1}: {mmv}"
        bm.push(mmv)
        if bm.halfmove_clock > m_max_hm:
            m_max_hm = bm.halfmove_clock
        mk = bm._transposition_key()
        mseen[mk] += 1
        if mseen[mk] > m_max_rep:
            m_max_rep = mseen[mk]
        if i + 1 < L:
            assert bm.halfmove_clock < 150
            assert not bm.is_game_over(claim_draw=False)
    assert bm.is_checkmate() == is_mate
    assert m_max_hm == max_hm and m_max_rep == 1
    assert bm.mirror().board_fen() == t_bfen

    return {
        "family": rec["family"],
        "plies": L,
        "max_hm": max_hm,
        "max_nonfinal_hm": max_nonfinal_hm,
        "max_rep": max_rep,
        "is_mate": is_mate,
        "board_only": board_only,
        "route": rec.get("route_path", rec.get("route", "")),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jsonl", default="sample_1000_fide_games.jsonl")
    ap.add_argument("--report", default="pychess_1000_report.txt")
    ap.add_argument("--min-games", type=int, default=1000)
    args = ap.parse_args()

    t0 = time.time()
    fam_counts = collections.Counter()
    fam_mates = collections.Counter()
    fam_max_hm = collections.Counter()
    route_counts = collections.Counter()
    total = 0
    total_mates = 0
    total_board_only = 0
    g_max_hm = 0
    g_max_nf = 0
    g_max_rep = 1
    g_max_plies = 0

    with open(args.jsonl, "r", encoding="utf-8") as f:
        for line_no, line in enumerate(f, 1):
            line = line.strip()
            if not line:
                continue
            rec = json.loads(line)
            st = verify_one_game(rec, line_no)
            total += 1
            fam = st["family"]
            fam_counts[fam] += 1
            if st["is_mate"]:
                fam_mates[fam] += 1
                total_mates += 1
            if st["board_only"]:
                total_board_only += 1
            if st["max_hm"] > fam_max_hm[fam]:
                fam_max_hm[fam] = st["max_hm"]
            if st["max_hm"] > g_max_hm:
                g_max_hm = st["max_hm"]
            if st["max_nonfinal_hm"] > g_max_nf:
                g_max_nf = st["max_nonfinal_hm"]
            if st["max_rep"] > g_max_rep:
                g_max_rep = st["max_rep"]
            if st["plies"] > g_max_plies:
                g_max_plies = st["plies"]
            route_counts[st["route"]] += 1

    elapsed = time.time() - t0
    assert total >= args.min_games, f"Expected >= {args.min_games} verified games, got {total}"

    lines = [
        f"=== P2-10 PYTHON-CHESS {chess.__version__} END-TO-END CROSS-VALIDATION (assert __debug__=True) ===",
        f"Verified Games: {total} / {total} (100.00%, 0 errors) | Elapsed: {elapsed:.2f}s",
        f"Checkmates: {total_mates} | Board-Only: {total_board_only} | Strict V_leg: {total - total_board_only}",
        f"Global max_hm={g_max_hm} (<150 non-final: PASS, max_nonfinal_hm={g_max_nf}) | max_rep={g_max_rep} (==1: PASS) | max_plies={g_max_plies}",
        "Tau-mirror standard-s0 WTM replay: 100.00% PASS on all verified games",
        "",
        "Per-Family Verified Counts:",
    ]
    for fam in sorted(fam_counts):
        lines.append(f"  {fam:36s} count={fam_counts[fam]:4d}  mates={fam_mates[fam]:3d}  max_hm={fam_max_hm[fam]:3d}")
    lines.append("")
    lines.append("Top Route Breakdown:")
    for rt, cnt in route_counts.most_common(12):
        lines.append(f"  {cnt:5d}  {rt}")

    out_txt = "\n".join(lines) + "\n"
    with open(args.report, "w", encoding="utf-8") as rf:
        rf.write(out_txt)
    print(out_txt, end="")


if __name__ == "__main__":
    main()
