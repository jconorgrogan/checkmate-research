#!/usr/bin/env python3
"""
SA-26 Independent Adversarial Audit of 6v0 Openings (56) and Sample Games (808)
in chess==2.0.0 — verifying BOTH White-winning AND rank-reversed Black-winning
orientations from the literal standard White-first starting array!
"""
from collections import Counter
from pathlib import Path
import chess

BASE = Path("/Users/computer/checkmate-work/tracks/t10_depth_and_6p")

def mirror_uci(uci: str) -> str:
    f1, r1, f2, r2 = uci[0], str(9 - int(uci[1])), uci[2], str(9 - int(uci[3]))
    return f1 + r1 + f2 + r2 + uci[4:]

def build_black_winning_moves(white_moves: list[str]) -> list[str]:
    """
    Convert a White-winning game starting with a 2-square White pawn push (f2-f4)
    into a standard White-first Black-winning game via the exact rank-reversed
    Black-first starter swap:
      Original Black-first game: Ng8-f6, f2-f3, Nf6-g8, f3-f4, white_moves[1:]
      Rank-reversed White-first Black-winning game:
        Ng1-f3, f7-f6, Nf3-g1, f6-f5, [mirror(m) for m in white_moves[1:]]
    """
    m0 = white_moves[0]
    assert len(m0) == 4 and m0[0] == m0[2] and m0[1] == "2" and m0[3] == "4", f"Bad opening move 1: {m0}"
    f = m0[0]
    prefix = ["g1f3", f"{f}7{f}6", "f3g1", f"{f}6{f}5"]
    return prefix + [mirror_uci(m) for m in white_moves[1:]]

def replay_game(moves: list[str], expect_winner: bool) -> tuple[chess.Board, int, int]:
    b = chess.Board()
    seen = Counter()
    peak_clock = 0
    for ply, u in enumerate(moves, 1):
        assert b.is_valid(), f"Invalid before ply {ply}"
        assert b.outcome(claim_draw=False) is None, f"Premature outcome before ply {ply}: {b.outcome(claim_draw=False)}"
        assert b.halfmove_clock < 150, f"Clock {b.halfmove_clock} before ply {ply}"
        k = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        seen[k] += 1
        assert seen[k] <= 4, f"5-fold rep before ply {ply}"
        mv = chess.Move.from_uci(u)
        assert b.is_legal(mv), f"Illegal {u} at ply {ply} FEN={b.fen()}"
        b.push(mv)
        peak_clock = max(peak_clock, b.halfmove_clock)
    k = b.fen(en_passant="legal").rsplit(" ", 2)[0]
    seen[k] += 1
    assert b.is_valid() and b.is_checkmate(), f"Not checkmate: {b.fen()}"
    out = b.outcome(claim_draw=False)
    assert out is not None and out.termination == chess.Termination.CHECKMATE and out.winner == expect_winner
    assert b.occupied.bit_count() == 8, f"Not 8 men: {b.fen()}"
    assert len(b.pieces(chess.PAWN, expect_winner)) == 6, f"Not 6 winner pawns: {b.fen()}"
    assert len(b.pieces(chess.PAWN, not expect_winner)) == 0, f"Loser has pawns: {b.fen()}"
    assert (b.occupied_co[not expect_winner]).bit_count() == 1, f"Loser not bare king: {b.fen()}"
    return b, peak_clock, max(seen.values())

def audit_openings():
    for tier, fname in [("A", "openings_A.txt"), ("B", "openings_B.txt")]:
        lines = (BASE / fname).read_text().splitlines()
        assert len(lines) == 28, f"{fname} has {len(lines)} lines"
        pairs = set()
        max_clock = 0
        max_end_clock = 0
        end_castling_nonzero = 0
        for ln in lines:
            toks = ln.split()
            u1, u2, n = int(toks[0]), int(toks[1]), int(toks[2])
            mvs = toks[3:]
            assert len(mvs) == n and 0 <= u1 < u2 < 8
            pairs.add((u1, u2))
            # Replay White-first
            bw = chess.Board()
            for u in mvs:
                mv = chess.Move.from_uci(u)
                assert bw.is_legal(mv) and bw.outcome(claim_draw=False) is None
                bw.push(mv)
                max_clock = max(max_clock, bw.halfmove_clock)
            max_end_clock = max(max_end_clock, bw.halfmove_clock)
            if bw.castling_rights != 0:
                end_castling_nonzero += 1
            # Replay Black-winning (mirrored White-first)
            bm_moves = build_black_winning_moves(mvs)
            bm = chess.Board()
            for u in bm_moves:
                mv = chess.Move.from_uci(u)
                assert bm.is_legal(mv) and bm.outcome(claim_draw=False) is None
                bm.push(mv)
            assert bm.mirror().board_fen() == bw.board_fen()
            assert bm.mirror().turn == bw.turn
            assert bm.mirror().castling_rights == bw.castling_rights
            assert bm.halfmove_clock == bw.halfmove_clock
        assert len(pairs) == 28
        print(f"OPENINGS Tier-{tier}: 28/28 PASS (both W-first & B-win mirror) | max_clock={max_clock} | max_end_clock={max_end_clock} | nonzero_end_castling={end_castling_nonzero}")

def audit_samples():
    lines = (BASE / "sample_6v0_games.txt").read_text().splitlines()
    print(f"Auditing {len(lines)} sample 6v0 games (both W-win and B-win)...")
    max_len = 0
    max_clock_w = 0
    max_clock_b = 0
    max_rep_w = 0
    max_rep_b = 0
    cap_hist = Counter()
    unique_fens = set()
    for idx, ln in enumerate(lines):
        toks = ln.split()
        wk, bk, chk, cap_sum = int(toks[0]), int(toks[1]), int(toks[2]), int(toks[3])
        mvs = toks[4:]
        cap_hist[cap_sum] += 1
        max_len = max(max_len, len(mvs))
        bw, pcw, prw = replay_game(mvs, chess.WHITE)
        assert bw.king(chess.WHITE) == wk and bw.king(chess.BLACK) == bk
        assert bw.piece_at(chk) == chess.Piece(chess.PAWN, chess.WHITE)
        max_clock_w = max(max_clock_w, pcw)
        max_rep_w = max(max_rep_w, prw)
        unique_fens.add(bw.board_fen())

        # Also replay full rank-reversed Black-winning game from standard startpos!
        bm_moves = build_black_winning_moves(mvs)
        bm, pcb, prb = replay_game(bm_moves, chess.BLACK)
        assert bm.mirror().board_fen() == bw.board_fen()
        max_clock_b = max(max_clock_b, pcb)
        max_rep_b = max(max_rep_b, prb)
    print(f"SAMPLE GAMES AUDIT PASS: {len(lines)}/{len(lines)} W-win & {len(lines)}/{len(lines)} B-win!")
    print(f"  Unique final boards in sample: {len(unique_fens)} | cap_sum hist: {dict(sorted(cap_hist.items()))}")
    print(f"  Max W-len: {max_len} | Peak clock (W/B): {max_clock_w}/{max_clock_b} | Peak rep (W/B): {max_rep_w}/{max_rep_b}")

if __name__ == "__main__":
    assert __debug__
    audit_openings()
    audit_samples()
