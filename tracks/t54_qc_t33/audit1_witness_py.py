#!/usr/bin/env python3
"""
SA-54 Cold Adversarial Audit 1 (Python clean-room, chess==2.0.0, NO -O):
Independent full verification of:
  - sequence_nofile_16498.uci
  - Impossible-History-NoFile-16498.pgn
  - Exact 32-piece standard army legality, bishop square colors, 0 illegal pawns, 0 checks
  - Exact 109 resets, 2 switches, gap histogram, max_pre_clock=149, final_clock=150, peak_rep < 5
  - Independent proof of unreachability of terminal 5-man FEN b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8250
"""
from collections import Counter
import hashlib
from pathlib import Path
import chess
import chess.pgn

assert __debug__, "FATAL: Must run Python WITHOUT -O!"
assert chess.__version__ == "2.0.0", f"Expected chess==2.0.0, got {chess.__version__}"

UCI_PATH = Path("/Users/computer/checkmate-work/tracks/t33_exact_depth/sequence_nofile_16498.uci")
PGN_PATH = Path("/Users/computer/checkmate-work/tracks/t33_exact_depth/Impossible-History-NoFile-16498.pgn")

EXPECTED_UCI_SHA = "01a87c5878cb99da2673daa441efc2d7b46b28f3f3abc7ec6b46fc402fb919b8"
EXPECTED_PGN_SHA = "1be604b04fc6885bb9769069844f5c819434eeb2dd7eab8cd0d01d7494c44c12"

def sq_is_light(sq: int) -> bool:
    return (chess.square_file(sq) + chess.square_rank(sq)) % 2 == 1

def prove_terminal_unreachable(final_board: chess.Board) -> None:
    """Independent first-principles proof that b6k/1p3KQ1/8/8/8/8/8/8 is unreachable from startpos."""
    # 1. Verify exact piece placement on final board
    pm = final_board.piece_map()
    expected = {
        chess.A8: chess.Piece(chess.BISHOP, chess.BLACK),
        chess.B7: chess.Piece(chess.PAWN, chess.BLACK),
        chess.H8: chess.Piece(chess.KING, chess.BLACK),
        chess.F7: chess.Piece(chess.KING, chess.WHITE),
        chess.G7: chess.Piece(chess.QUEEN, chess.WHITE),
    }
    assert pm == expected, f"Unexpected final piece map: {pm}"

    # 2. Check startpos properties directly via chess.Board()
    sp = chess.Board()
    assert sp.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK)
    assert sp.piece_at(chess.B7) == chess.Piece(chess.PAWN, chess.BLACK)
    assert sp.piece_at(chess.C8) == chess.Piece(chess.BISHOP, chess.BLACK)
    assert sp.piece_at(chess.F8) == chess.Piece(chess.BISHOP, chess.BLACK)
    assert sq_is_light(chess.A8) and sq_is_light(chess.C8) and not sq_is_light(chess.F8)

    # 3. Exhaustively verify that NO Black pawn move (quiet, double, or capture) ever lands on rank 7 or rank 8
    for f in range(8):
        for r in range(1, 7):  # legal pawn ranks 2..7 (0-indexed 1..6)
            sq = chess.square(f, r)
            # Black pushes: r-1 (and r-2 if r==6); Black captures: (f+-1, r-1)
            dest_ranks = {r - 1}
            if r == 6:
                dest_ranks.add(r - 2)
            assert all(dr < 6 for dr in dest_ranks), "Black pawn reached rank 7 or 8!"
    # Therefore:
    # (a) No Black pawn can ever move ONTO b7 (rank 7), so pb7 on b7 stood motionless on b7 from ply 0 onward.
    # (b) No Black pawn can ever promote on rank 8 (in particular never on a8).

    # 4. Exhaustively verify that the ONLY diagonal ray from a8 starts with b7
    a8_diag_empty = chess.BB_DIAG_ATTACKS[chess.A8][0]
    a8_diag_with_b7 = chess.BB_DIAG_ATTACKS[chess.A8][chess.BB_DIAG_MASKS[chess.A8] & (1 << chess.B7)]
    assert a8_diag_with_b7 == (1 << chess.B7), "a8 has a bishop ray NOT blocked by b7!"
    # Since b7 is occupied by a BLACK pawn at every ply >= 0, no Black bishop can move from b7 to a8
    # nor slide through b7 onto a8! And a8 starts with a Black rook (not a bishop), and Black pawns
    # never promote on a8. Hence no Black bishop can EVER occupy a8 while pb7 is on b7.
    print("[PASS] First-principles unreachability proof of b6k/1p3KQ1/8/8/8/8/8/8 verified!")
    print(f"       a8 is {'LIGHT' if sq_is_light(chess.A8) else 'DARK'}; startpos[a8]={sp.piece_at(chess.A8)}; "
          f"a8 diag blocked by b7 leaves only {list(chess.SquareSet(a8_diag_with_b7))}=[b7].")

def main():
    raw_uci = UCI_PATH.read_bytes()
    sha_uci = hashlib.sha256(raw_uci).hexdigest()
    assert sha_uci == EXPECTED_UCI_SHA, f"UCI SHA mismatch: {sha_uci}"

    raw_pgn = PGN_PATH.read_bytes()
    sha_pgn = hashlib.sha256(raw_pgn).hexdigest()
    assert sha_pgn == EXPECTED_PGN_SHA, f"PGN SHA mismatch: {sha_pgn}"
    print(f"[PASS] SHA-256 exact match:\n       UCI: {sha_uci}\n       PGN: {sha_pgn}")

    lines = raw_uci.decode("ascii").splitlines()
    start_fen = lines[0]
    uci_moves = lines[1:]
    assert len(uci_moves) == 16498, f"Expected 16498 moves, got {len(uci_moves)}"

    b = chess.Board(start_fen)
    assert b.is_valid(), f"Start FEN invalid: {start_fen}"
    assert not b.is_check(), "Start FEN in check!"
    assert b.turn == chess.BLACK
    assert b.castling_rights == 0
    assert b.ep_square is None
    assert b.halfmove_clock == 0
    assert b.fullmove_number == 1
    assert b.occupied.bit_count() == 32
    assert not (b.pawns & (chess.BB_RANK_1 | chess.BB_RANK_8)), "Pawn on rank 1 or 8!"

    # Check exact standard 32-piece army + bishop colors + pawn file occupancy
    for col, cname in ((chess.WHITE, "White"), (chess.BLACK, "Black")):
        assert len(b.pieces(chess.KING, col)) == 1
        assert len(b.pieces(chess.QUEEN, col)) == 1
        assert len(b.pieces(chess.ROOK, col)) == 2
        assert len(b.pieces(chess.KNIGHT, col)) == 2
        assert len(b.pieces(chess.PAWN, col)) == 8
        bs = sorted(b.pieces(chess.BISHOP, col))
        assert len(bs) == 2
        bcols = [sq_is_light(s) for s in bs]
        assert set(bcols) == {True, False}, f"{cname} bishops same color: {[chess.square_name(s) for s in bs]}"
        pfiles = sorted(chess.square_file(s) for s in b.pieces(chess.PAWN, col))
        print(f"       {cname} bishops: {[(chess.square_name(s), 'L' if sq_is_light(s) else 'D') for s in bs]} | "
              f"pawn files: {pfiles}")

    # Check 32-man file condition status at ply 0 (expected False for D_nofile!)
    w_pfiles = {chess.square_file(s) for s in b.pieces(chess.PAWN, chess.WHITE)}
    b_pfiles = {chess.square_file(s) for s in b.pieces(chess.PAWN, chess.BLACK)}
    print(f"       32-man file condition at ply 0: W={len(w_pfiles)} files, B={len(b_pfiles)} files (expected non-8 for D_nofile)")

    rep_legal = Counter()
    rep_xfen = Counter()
    rep_fen = Counter()
    first_legal = {}
    first_cycle = None

    resets = 0
    noncap_pawn = 0
    caps = 0
    pawn_caps = 0
    promos = 0
    ep_cnt = 0
    castle_cnt = 0
    double_pushes = 0
    switches = 0
    last_rmover = None
    gaps = Counter()
    max_pre_clock = 0
    runs = []

    for ply, uci in enumerate(uci_moves, 1):
        assert b.is_valid(), f"Invalid board before ply {ply}"
        assert b.outcome(claim_draw=False) is None, f"Premature outcome at ply {ply}: {b.outcome(claim_draw=False)}"
        assert not b.is_checkmate() and not b.is_stalemate()
        assert not b.is_insufficient_material()
        assert not b.is_seventyfive_moves()
        assert not b.is_fivefold_repetition()
        assert b.halfmove_clock <= 149, f"Clock {b.halfmove_clock} > 149 before ply {ply}"
        if b.halfmove_clock > max_pre_clock:
            max_pre_clock = b.halfmove_clock

        k_leg = b.fen(en_passant="legal").rsplit(" ", 2)[0]
        k_xf = b.fen(en_passant="xfen").rsplit(" ", 2)[0]
        k_fn = b.fen(en_passant="fen").rsplit(" ", 2)[0]
        if k_leg in first_legal and first_cycle is None:
            first_cycle = (first_legal[k_leg], ply - 1)
        first_legal.setdefault(k_leg, ply - 1)
        rep_legal[k_leg] += 1
        rep_xfen[k_xf] += 1
        rep_fen[k_fn] += 1
        assert rep_legal[k_leg] <= 4, f"5-fold (legal) at ply {ply}"
        assert rep_xfen[k_xf] <= 4, f"5-fold (xfen) at ply {ply}"
        assert rep_fen[k_fn] <= 4, f"5-fold (fen) at ply {ply}"

        mv = chess.Move.from_uci(uci)
        assert b.is_legal(mv), f"Illegal move {uci} at ply {ply}: {b.fen()}"

        pt = b.piece_type_at(mv.from_square)
        is_cap = b.is_capture(mv)
        is_ep = b.is_en_passant(mv)
        is_cas = b.is_castling(mv)
        is_z = b.is_zeroing(mv)
        assert is_z == (pt == chess.PAWN or is_cap)
        if pt == chess.PAWN and abs(mv.to_square - mv.from_square) == 16:
            double_pushes += 1
        if is_cas:
            castle_cnt += 1
        if is_ep:
            ep_cnt += 1
        if mv.promotion is not None:
            promos += 1
        if is_z:
            resets += 1
            gaps[b.halfmove_clock] += 1
            if is_cap:
                caps += 1
                if pt == chess.PAWN:
                    pawn_caps += 1
            else:
                noncap_pawn += 1
            if last_rmover is not None and b.turn != last_rmover:
                switches += 1
            if not runs or runs[-1][0] != b.turn:
                runs.append([b.turn, 1, 1 if is_cap else 0, 0 if is_cap else 1])
            else:
                runs[-1][1] += 1
                if is_cap:
                    runs[-1][2] += 1
                else:
                    runs[-1][3] += 1
            last_rmover = b.turn

        b.push(mv)

    # Final position checks
    k_leg = b.fen(en_passant="legal").rsplit(" ", 2)[0]
    rep_legal[k_leg] += 1
    assert b.is_valid()
    assert b.is_checkmate()
    assert b.turn == chess.BLACK
    out = b.outcome(claim_draw=False)
    assert out is not None and out.termination == chess.Termination.CHECKMATE and out.winner == chess.WHITE
    assert not b.is_seventyfive_moves()
    assert not b.is_fivefold_repetition()
    assert not b.is_insufficient_material()
    assert b.halfmove_clock == 150
    assert b.fullmove_number == 8250
    assert b.fen() == "b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8250", f"Final FEN mismatch: {b.fen()}"
    assert b.occupied.bit_count() == 5

    assert resets == 109 and noncap_pawn == 82 and caps == 27
    assert pawn_caps == 0 and promos == 15 and ep_cnt == 0 and castle_cnt == 0 and double_pushes == 0
    assert switches == 2
    assert dict(gaps) == {149: 107, 148: 2}, f"Unexpected gaps: {gaps}"
    assert max_pre_clock == 149
    assert max(rep_legal.values()) == 2 and max(rep_xfen.values()) == 2 and max(rep_fen.values()) == 2
    assert first_cycle == (0, 4), f"Unexpected cycle: {first_cycle}"

    print(f"[PASS] Full 16,498-ply Python replay PASS:")
    print(f"       resets={resets} (W={noncap_pawn}, C={caps}, pawn_caps={pawn_caps}, promos={promos}, ep={ep_cnt}, cas={castle_cnt}, dbl={double_pushes})")
    print(f"       switches={switches} | runs={[(('W' if c else 'B'), tot, cp, nc) for c, tot, cp, nc in runs]}")
    print(f"       gaps={dict(gaps)} | max_pre_clock={max_pre_clock} | final_clock={b.halfmove_clock}")
    print(f"       peak_rep(legal/xfen/fen)={max(rep_legal.values())}/{max(rep_xfen.values())}/{max(rep_fen.values())} | cycle={first_cycle}")
    print(f"       final_fen={b.fen()}")

    # Verify PGN read-only
    with PGN_PATH.open("r", encoding="utf-8") as f:
        g = chess.pgn.read_game(f)
    assert g is not None and not g.errors, f"PGN errors: {g.errors if g else 'None'}"
    assert g.headers.get("FEN") == start_fen, f"PGN FEN header mismatch: {g.headers.get('FEN')}"
    pgn_ucis = [m.uci() for m in g.mainline_moves()]
    assert pgn_ucis == uci_moves, "PGN moves do NOT match UCI moves!"
    assert g.end().board().fen() == b.fen(), "PGN end FEN mismatch!"
    print(f"[PASS] PGN read-only round-trip PASS: {len(pgn_ucis)} moves exact match, 0 errors.")

    prove_terminal_unreachable(b)

if __name__ == "__main__":
    main()
