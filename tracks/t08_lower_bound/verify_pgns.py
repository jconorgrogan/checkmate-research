"""
INDEPENDENT STANDALONE PGN REPLAY AUDITOR (verify_pgns.py).
Reads sample_mates.pgn from disk using chess.pgn.read_game() and independently verifies
EVERY SINGLE PLY of EVERY SINGLE GAME from standard move 1 to checkmate:
  - Legal chess move at every ply (board.is_legal(mv))
  - No FIDE 75-move draw at any ply (not board.is_seventyfive_moves())
  - No FIDE 5-fold repetition at any ply (not board.is_fivefold_repetition())
  - Game does not end prematurely before final move
  - Final position is true checkmate (board.is_checkmate()) for the declared Winner
  - Exact piece count (28, 27, or 26) and ZERO pawns (0 White pawns, 0 Black pawns)
  - Exact match with TargetBoardFEN header and 100% pairwise distinct final boards!
"""
import chess
import chess.pgn
from collections import Counter
from pathlib import Path
import time

t0 = time.time()
PGN_PATH = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound/sample_mates.pgn')

seen_boards = set()
n_games = 0
tot_plies = 0
max_clock_seen = 0
by_piece_win = Counter()
by_orient = Counter()
by_cfg = Counter()
by_a8 = Counter()
by_h7 = Counter()

with open(PGN_PATH) as f:
    while True:
        game = chess.pgn.read_game(f)
        if game is None: break
        n_games += 1
        h = game.headers
        bd = game.board()
        assert bd.fen() == chess.STARTING_FEN, f"Game {n_games} did not start from standard chess start!"
        moves = list(game.mainline_moves())
        assert len(moves) > 0
        for idx, mv in enumerate(moves):
            assert bd.is_legal(mv), f"Game {n_games} ply {idx+1}: illegal move {mv.uci()}"
            bd.push(mv)
            max_clock_seen = max(max_clock_seen, bd.halfmove_clock)
            assert not bd.is_seventyfive_moves(), f"Game {n_games} ply {idx+1}: FIDE 75-move draw triggered!"
            assert not bd.is_fivefold_repetition(), f"Game {n_games} ply {idx+1}: FIDE 5-fold repetition triggered!"
            if idx + 1 < len(moves):
                assert not bd.is_game_over(), f"Game {n_games} ended early at ply {idx+1}!"
            tot_plies += 1

        assert bd.is_checkmate(), f"Game {n_games}: final position is NOT checkmate!"
        exp_winner = h['Winner']
        expected_loser = chess.BLACK if exp_winner == 'White' else chess.WHITE
        assert bd.turn == expected_loser, f"Game {n_games}: wrong winner!"
        assert h['Result'] == ('1-0' if exp_winner == 'White' else '0-1')
        exp_n = int(h['PieceCount'])
        assert bd.occupied.bit_count() == exp_n, f"Game {n_games}: expected {exp_n} pieces, got {bd.occupied.bit_count()}"
        assert len(bd.pieces(chess.PAWN, chess.WHITE)) == 0 and len(bd.pieces(chess.PAWN, chess.BLACK)) == 0, \
            f"Game {n_games}: pawns remain on final board!"
        bfen = bd.board_fen()
        assert bfen == h['TargetBoardFEN'], f"Game {n_games}: TargetBoardFEN mismatch!"
        assert bfen not in seen_boards, f"Game {n_games}: duplicate final board!"
        seen_boards.add(bfen)

        by_piece_win[(exp_n, exp_winner)] += 1
        by_orient[h['Orientation']] += 1
        by_cfg[int(h['BRConfig'])] += 1
        by_a8[h['A8Mode']] += 1
        by_h7[h['H7Shield']] += 1

print(f"[100% PASS] INDEPENDENT PGN AUDIT VERIFIED ALL {n_games} GAMES ({tot_plies:,} total plies) in {time.time()-t0:.2f}s!")
print(f"  All {len(seen_boards)} final checkmate boards are pairwise distinct, 0-pawn, FIDE-legal checkmates!")
print(f"  Max halfmove_clock seen across ALL {tot_plies:,} plies: {max_clock_seen} (< 150 FIDE 75-move limit!)")
print("  By (PieceCount, Winner):", dict(sorted(by_piece_win.items())))
print("  By Orientation:         ", dict(sorted(by_orient.items())))
print("  By BR Config (0..7):    ", dict(sorted(by_cfg.items())))
print("  By A8 Mode:             ", dict(sorted(by_a8.items())))
print("  By H7 Shield:           ", dict(sorted(by_h7.items())))
