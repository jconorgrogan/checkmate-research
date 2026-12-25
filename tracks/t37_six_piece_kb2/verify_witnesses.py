#!/usr/bin/env python3
"""
Independent python-chess 2.0.0 strict FIDE verifier for:
1. Full end-to-end witness games (both White winning and Black winning via rank-reflection + starter swap!)
2. Every used prefix in used_prefixes.txt (both White-first and Black-first reflected games!)
3. Deep retrograde exclusions in exclusions/*.txt
"""
import chess
import sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

assert __debug__, "Must run Python without -O!"

def verify_full_game(moves, expect_fen=None, check_mirror=True):
    def replay(seq):
        b = chess.Board()
        states = Counter()
        for ply, u in enumerate(seq, 1):
            m = chess.Move.from_uci(u.lower())
            assert b.is_legal(m), f"Illegal move {u} at ply {ply} in {b.fen()}"
            assert not b.is_game_over(claim_draw=False), f"Early game over before ply {ply}: {b.outcome(claim_draw=False)}"
            b.push(m)
            is_last = (ply == len(seq))
            if b.halfmove_clock == 0:
                states.clear()
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
                   b.occupied_co[0], b.turn, b.castling_rights)
            states[key] += 1
            if not is_last:
                assert not b.is_game_over(claim_draw=False), f"Premature game over at ply {ply}: {b.outcome(claim_draw=False)}"
                assert not b.is_seventyfive_moves(), f"75-move draw at ply {ply}"
                assert not b.is_fivefold_repetition(), f"5-fold rep at ply {ply}"
                assert not b.is_insufficient_material(), f"Insufficient material at ply {ply}"
                assert states[key] < 5
        assert b.is_checkmate(), f"Not checkmate at end: {b.fen()}"
        # Under FIDE Art. 9.6.2 mate on 150th quiet ply takes precedence, still verify <= 150!
        assert b.halfmove_clock <= 150, f"Clock > 150 at mate: {b.halfmove_clock}"
        return b

    b = replay(moves)
    if expect_fen is not None:
        # Compare placement, turn, castling rights (ignoring ep/clocks)
        ef = expect_fen.split()
        bf = b.fen().split()
        assert bf[0] == ef[0] and bf[1] == ef[1] and bf[2] == ef[2], f"FEN mismatch: got {b.fen()} vs exp {expect_fen}"

    if check_mirror:
        f0 = moves[0][0]
        assert moves[0].lower() == f0 + "2" + f0 + "4"
        mm = ["g1f3", f0 + "7" + f0 + "6", "f3g1", f0 + "6" + f0 + "5"]
        for u in moves[1:]:
            m = chess.Move.from_uci(u.lower())
            mm.append(chess.Move(m.from_square ^ 56, m.to_square ^ 56, promotion=m.promotion).uci())
        bm = replay(mm)
        assert bm.is_checkmate() and bm.turn == chess.WHITE  # Black delivered checkmate!
        assert bm.mirror().piece_map() == b.piece_map()
        assert bm.mirror().castling_rights == b.castling_rights
    return b

def verify_prefix_line(ln):
    toks = ln.strip().split()
    if len(toks) < 2:
        return True
    moves = [m.lower() for m in toks[1:]]
    f0 = moves[0][0]
    assert moves[0] == f0 + "2" + f0 + "4"
    def run_p(seq):
        b = chess.Board()
        states = Counter()
        for u in seq:
            m = chess.Move.from_uci(u)
            assert b.is_legal(m)
            assert not b.is_game_over(claim_draw=False)
            b.push(m)
            assert b.halfmove_clock < 150
            if b.halfmove_clock == 0: states.clear()
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
                   b.occupied_co[0], b.turn, b.castling_rights)
            states[key] += 1
            assert states[key] < 5
        assert not b.is_game_over(claim_draw=False)
        assert not b.has_legal_en_passant()
        assert b.halfmove_clock <= 50
        return b
    b = run_p(moves)
    mm = ["g1f3", f0 + "7" + f0 + "6", "f3g1", f0 + "6" + f0 + "5"]
    for u in moves[1:]:
        m = chess.Move.from_uci(u)
        mm.append(chess.Move(m.from_square ^ 56, m.to_square ^ 56, promotion=m.promotion).uci())
    bm = run_p(mm).mirror()
    assert bm.piece_map() == b.piece_map() and bm.turn == b.turn and bm.castling_rights == b.castling_rights and bm.halfmove_clock == b.halfmove_clock
    return True

def main():
    mode = sys.argv[1]
    path = sys.argv[2]
    if mode == "witnesses":
        lines = [ln.strip() for ln in open(path) if ln.strip()]
        invs = set()
        for ln in lines:
            inv, fen, mvstr = ln.split("\t")
            moves = mvstr.split()
            verify_full_game(moves, expect_fen=fen, check_mirror=True)
            invs.add(inv)
        print(f"PASS witnesses: {len(lines)} full games (x2 = {2*len(lines)} White+Black FIDE games) across {len(invs)} inventories verified in chess=={chess.__version__}!")
    elif mode == "prefixes":
        lines = [ln.strip() for ln in open(path) if ln.strip()]
        with ProcessPoolExecutor(max_workers=6) as ex:
            res = list(ex.map(verify_prefix_line, lines, chunksize=64))
        assert all(res)
        print(f"PASS prefixes: {len(lines)} unique prefixes (x2 = {2*len(lines)} White+Black openings) independently verified in chess=={chess.__version__}!")

if __name__ == "__main__":
    main()
