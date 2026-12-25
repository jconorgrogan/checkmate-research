#!/usr/bin/env python3
"""
Independent FIDE full-game verifier using python-chess (chess==2.0.0, WITHOUT -O).
Verifies:
  1. 100% of base prefix games in `base_games_*.txt` (BOTH White-first AND Black-first 4-ply twin,
     exact final board matching BaseSpec/mirror(BaseSpec), stm=White, cr=0, no legal ep, halfmove=0,
     zero FIDE automatic draws along the way).
  2. Full concatenated end-to-end games from `samples_*.txt`:
     - Standard start -> BASE -> Target Checkmate (White wins)
     - Black-first start -> BASE -> Target Checkmate (equivalent via 180-deg rank-flip & color-swap = Black wins from standard start!)
     - Standard start -> mirror(BASE) -> mirror(Target Checkmate) (White wins mirrored)
     - Black-first start -> mirror(BASE) -> mirror(Target Checkmate) (Black wins mirrored!)
     Checks full FIDE legality on EVERY ply: legal move, halfmove < 150 before mate, no 5-fold repetition,
     no insufficient-material dead position before mate, and exact `board.is_checkmate()` at final ply!
"""
import sys
import time
from concurrent.futures import ProcessPoolExecutor
import chess

assert __debug__, "NEVER run with -O!"

OFF_FILE = [1, 6, 3, 0, 7, 2, 5]
OFF_TYP = [chess.KNIGHT, chess.KNIGHT, chess.QUEEN, chess.ROOK, chess.ROOK, chess.BISHOP, chess.BISHOP]


def mir_sq(s: int) -> int:
    return (s & ~7) | (7 - (s & 7))


def flip_rank_sq(s: int) -> int:
    return ((7 - (s >> 3)) << 3) | (s & 7)


def mir_uci(u: str) -> str:
    f1 = chr(ord('a') + (7 - (ord(u[0]) - ord('a'))))
    f2 = chr(ord('a') + (7 - (ord(u[2]) - ord('a'))))
    return f1 + u[1] + f2 + u[3] + u[4:]


def flip_rank_uci(u: str) -> str:
    r1 = chr(ord('1') + (7 - (ord(u[1]) - ord('1'))))
    r2 = chr(ord('1') + (7 - (ord(u[3]) - ord('1'))))
    return u[0] + r1 + u[2] + r2 + u[4:]


def base_board_from_code(code: int, mirrored: bool) -> chess.Board:
    hw = code & 0xFF
    hb = (code >> 8) & 0xFF
    offW = (code >> 16) & 0xFF
    offB = (code >> 24) & 0xFF
    exW = (code >> 32) & 0xFF
    exB = (code >> 40) & 0xFF

    b = chess.Board.empty()
    def put(sq, pt, col):
        b.set_piece_at(mir_sq(sq) if mirrored else sq, chess.Piece(pt, col))

    put(4, chess.KING, chess.WHITE)
    put(60, chess.KING, chess.BLACK)
    for f in range(8):
        if (hw | exW) & (1 << f):
            put(8 + f, chess.PAWN, chess.WHITE)
        if (hb | exB) & (1 << f):
            put(48 + f, chess.PAWN, chess.BLACK)
    for i in range(7):
        if offW & (1 << i):
            put(OFF_FILE[i], OFF_TYP[i], chess.WHITE)
        if offB & (1 << i):
            put(56 + OFF_FILE[i], OFF_TYP[i], chess.BLACK)
    b.turn = chess.WHITE
    b.castling_rights = 0
    b.ep_square = None
    b.halfmove_clock = 0
    return b


def verify_base_chunk(lines):
    ok = 0
    max_hm = 0
    for line in lines:
        parts = line.strip().split()
        if len(parts) < 3:
            continue
        code = int(parts[0])
        mir = int(parts[1]) != 0
        ucis = parts[2:]
        tgt = base_board_from_code(code, mir)

        # Verify move 0 is White double pawn push
        m0 = ucis[0]
        assert m0[0] == m0[2] and m0[1] == '2' and m0[3] == '4' and len(m0) == 4, f"bad m0 {m0}"
        f0_ch = m0[0]

        # 1) White-first prefix (exact O(1) FIDE checks via chess==2.0.0 is_legal + transposition key + halfmove + dead pos)
        b = chess.Board()
        seen = {b._transposition_key(): 1}
        for idx, u in enumerate(ucis):
            mv = chess.Move.from_uci(u)
            assert b.is_legal(mv), f"illegal move {u} at ply {idx} for code={code} mir={mir}"
            b.push(mv)
            if b.halfmove_clock == 0:
                seen.clear()
            if b.halfmove_clock > max_hm:
                max_hm = b.halfmove_clock
            assert b.halfmove_clock < 150, f"75-move draw in base code={code}"
            k = b._transposition_key()
            cnt = seen.get(k, 0) + 1
            seen[k] = cnt
            assert cnt < 5, f"5-fold rep in base code={code}"
            assert not b.is_insufficient_material(), f"dead pos in base code={code}"

        assert b.board_fen() == tgt.board_fen(), f"board mismatch code={code} mir={mir}: {b.board_fen()} vs {tgt.board_fen()}"
        assert b.turn == chess.WHITE, f"turn mismatch code={code}"
        assert b.castling_rights == 0, f"cr nonzero code={code}"
        assert not b.has_legal_en_passant(), f"ep legal code={code}"
        assert b.halfmove_clock == 0, f"hm nonzero code={code}"

        # 2) Black-first twin prefix (gives Black-win mirror via rank-flip & color-swap from standard White-first start!)
        bf_moves = ["g1f3", f"{f0_ch}7{f0_ch}6", "f3g1", f"{f0_ch}6{f0_ch}5"] + [flip_rank_uci(u) for u in ucis[1:]]
        bf = chess.Board()
        seen_bf = {bf._transposition_key(): 1}
        for idx, u in enumerate(bf_moves):
            mv = chess.Move.from_uci(u)
            assert bf.is_legal(mv), f"illegal BF move {u} at ply {idx} for code={code} mir={mir}"
            bf.push(mv)
            if bf.halfmove_clock == 0:
                seen_bf.clear()
            assert bf.halfmove_clock < 150
            k = bf._transposition_key()
            cnt = seen_bf.get(k, 0) + 1
            seen_bf[k] = cnt
            assert cnt < 5
            assert not bf.is_insufficient_material()
        # Final board must be exact rank-flip & color-swap of tgt with Black to move, cr=0, hm=0!
        tgt_flip = tgt.mirror()
        assert bf.board_fen() == tgt_flip.board_fen(), f"BF board mismatch code={code}"
        assert bf.turn == chess.BLACK
        assert bf.castling_rights == 0
        assert not bf.has_legal_en_passant()
        assert bf.halfmove_clock == 0
        ok += 1
    return ok, max_hm


def verify_full_game(ucis, expected_board_fen, expected_winner_color):
    b = chess.Board()
    seen = {b._transposition_key(): 1}
    max_hm = 0
    for idx, u in enumerate(ucis):
        mv = chess.Move.from_uci(u)
        assert b.is_legal(mv), f"illegal full-game move {u} at ply {idx} in {b.fen()}"
        b.push(mv)
        if b.halfmove_clock == 0:
            seen.clear()
        if b.halfmove_clock > max_hm:
            max_hm = b.halfmove_clock
        is_last = (idx + 1 == len(ucis))
        if not is_last:
            assert b.halfmove_clock < 150, f"75-move draw at ply {idx}"
            k = b._transposition_key()
            cnt = seen.get(k, 0) + 1
            seen[k] = cnt
            assert cnt < 5, f"5-fold rep at ply {idx}"
            assert not b.is_insufficient_material(), f"dead pos at ply {idx}"
        else:
            # FIDE 9.6: checkmate takes precedence over 75-move / 5-fold on the mating move itself,
            # though our continuations also keep hm < 150!
            assert b.is_checkmate(), f"final pos not checkmate: {b.fen()}"
            assert b.turn == (not expected_winner_color), f"wrong loser turn: {b.fen()}"
            assert b.board_fen() == expected_board_fen, f"final board mismatch: {b.board_fen()} vs {expected_board_fen}"
    return max_hm


def main():
    if len(sys.argv) < 2:
        print("Usage: verify_pychess.py <base_games.txt> [samples.txt ...]")
        sys.exit(1)

    base_file = sys.argv[1]
    sample_files = sys.argv[2:]

    t0 = time.time()
    with open(base_file) as f:
        lines = [ln for ln in f if ln.strip()]
    print(f"Verifying {len(lines)} base prefix games (BOTH White-first & Black-first twins) in chess=={chess.__version__}...")

    # Build lookup map for full-game concatenation
    base_map = {}
    for ln in lines:
        p = ln.strip().split()
        base_map[(int(p[0]), int(p[1]))] = p[2:]

    n_workers = 6
    chunk_sz = max(1, (len(lines) + n_workers - 1) // n_workers)
    chunks = [lines[i:i + chunk_sz] for i in range(0, len(lines), chunk_sz)]
    total_ok = 0
    max_base_hm = 0
    with ProcessPoolExecutor(max_workers=n_workers) as ex:
        for ok, mhm in ex.map(verify_base_chunk, chunks):
            total_ok += ok
            if mhm > max_base_hm:
                max_base_hm = mhm
    print(f"  PASS: {total_ok}/{len(lines)} base prefixes verified (x2 starter colors = {total_ok*2} games, max_hm={max_base_hm}) in {time.time()-t0:.2f}s")

    if sample_files:
        t1 = time.time()
        n_samples = 0
        n_games = 0
        max_full_hm = 0
        for sf in sample_files:
            with open(sf) as f:
                for ln in f:
                    if not ln.strip():
                        continue
                    parts = ln.strip().split(" | ")
                    if len(parts) == 2:
                        # Direct standard-start full game (`FEN | uci moves`, e.g. games_6v0_15cap.txt)
                        tgt_fen = parts[0].split()[0]
                        full = parts[1].split()
                        hm1 = verify_full_game(full, tgt_fen, chess.WHITE)
                        f0 = full[0][0]
                        bf = ["g1f3", f"{f0}7{f0}6", "f3g1", f"{f0}6{f0}5"] + [flip_rank_uci(u) for u in full[1:]]
                        tgt_J = chess.Board(tgt_fen + " b - - 0 1").mirror().board_fen()
                        hm2 = verify_full_game(bf, tgt_J, chess.BLACK)
                        max_full_hm = max(max_full_hm, hm1, hm2)
                        n_samples += 1
                        n_games += 2
                        continue
                    hdr = parts[0].split()
                    code = int(hdr[2])
                    tgt_fen = parts[1].split()[0]
                    cont = parts[2].split()

                    # Verify ALL 4 full standard-chess games from initial array!
                    # 1) White wins M
                    pL = base_map[(code, 0)]
                    hm1 = verify_full_game(pL + cont, tgt_fen, chess.WHITE)
                    # 2) Black wins J(M) (rank-flip + color-swap!)
                    f0_L = pL[0][0]
                    pL_bf = ["g1f3", f"{f0_L}7{f0_L}6", "f3g1", f"{f0_L}6{f0_L}5"] + [flip_rank_uci(u) for u in pL[1:]]
                    cont_bf = [flip_rank_uci(u) for u in cont]
                    tgt_J = chess.Board(tgt_fen + " b - - 0 1").mirror().board_fen()
                    hm2 = verify_full_game(pL_bf + cont_bf, tgt_J, chess.BLACK)
                    # 3) White wins mirror(M)
                    pR = base_map[(code, 1)]
                    cont_R = [mir_uci(u) for u in cont]
                    b_m = chess.Board(tgt_fen + " b - - 0 1")
                    b_mir = chess.Board.empty()
                    for sq in chess.SQUARES:
                        pc = b_m.piece_at(sq)
                        if pc:
                            b_mir.set_piece_at(mir_sq(sq), pc)
                    tgt_mir = b_mir.board_fen()
                    hm3 = verify_full_game(pR + cont_R, tgt_mir, chess.WHITE)
                    # 4) Black wins J(mirror(M))
                    f0_R = pR[0][0]
                    pR_bf = ["g1f3", f"{f0_R}7{f0_R}6", "f3g1", f"{f0_R}6{f0_R}5"] + [flip_rank_uci(u) for u in pR[1:]]
                    cont_R_bf = [flip_rank_uci(u) for u in cont_R]
                    tgt_mir_J = b_mir.mirror().board_fen()
                    hm4 = verify_full_game(pR_bf + cont_R_bf, tgt_mir_J, chess.BLACK)

                    max_full_hm = max(max_full_hm, hm1, hm2, hm3, hm4)
                    n_samples += 1
                    n_games += 4
        print(f"  PASS: {n_samples} sample mate pairs -> {n_games} FULL end-to-end games (start -> checkmate, W/B x L/R) verified in chess=={chess.__version__} (max_hm={max_full_hm}) in {time.time()-t1:.2f}s")


if __name__ == "__main__":
    main()
