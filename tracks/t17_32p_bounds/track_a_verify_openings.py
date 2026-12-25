"""
Verify Kingside & Queenside Phase-0 universal openings, all 4 waiting-rook phase flips,
and Black-first color-twin mirrors in chess==2.0.0.
"""
import chess

# Clean 24-move (48-ply) Kingside Phase-0 opening reaching:
#   White: Kh1, Pg2, Ph2, Rf1, Nh6, pawns a4, b2, c2, d2, e3, f2, Bc1 home,
#          and 9 officers parked on U_11: e4(WQ), f4(WR), f5(WBl), h3(WN) +
#   Black: Kh8, pg7, ph7, Rf8, pawns a5, b7, c7, d7, e6, f7, Bc8 home,
#          and 5 Black officers on U_11: e5(BQ), g4(BR), g5(BBd), h4(BN1), g6(BN2)
#   Notice: ALL of files b, c, d (and f3!) are 100% EMPTY of officers!
#   Notice: g3 (WBd slot) and h5 (BBl slot) are EMPTY waiting for Bc1 & Bc8!
KINGSIDE_P0 = [
    "a2a4", "a7a5",
    "e2e3", "e7e6",
    "g1f3", "g8f6",
    "f1e2", "f8e7",
    "e1g1", "e8g8",
    "g1h1", "g8h8",
    "f3h4", "f6d5",
    "h4f5", "d5f4",
    "f5h6", "f4g6",   # WN_mate=h6, BN2=g6
    "e2d3", "e7g5",   # Bf1->d3, BBd=g5
    "d3f5", "d8e7",   # WBl=f5, Qd8->e7
    "d1e2", "e7c5",   # Qd1->e2, Qd8->c5
    "e2d3", "c5e5",   # Qd1->d3, BQ=e5
    "b1c3", "b8c6",
    "c3e2", "c6d4",
    "e2f4", "d4f3",
    "f4h3", "f3h4",   # WN=h3, BN1=h4
    "a1a3", "a8a6",
    "a3b3", "a6c6",   # BR->c6
    "b3b4", "c6c4",   # WR->b4, BR->c4
    "d3c3", "c4g4",   # WQ->c3 (keeps rank 4 clear!), BR=g4!
    "b4f4", "e5d5",   # WR=f4!
    "c3d4", "d5c5",   # WQ->d4
    "d4e4", "c5e5",   # WQ=e4! BQ=e5!
]

# Clean Queenside Phase-0 opening reaching the EXACT FILE REFLECTION of KINGSIDE_P0!
QUEENSIDE_P0 = [
    "h2h4", "h7h5",
    "d2d3", "d7d6",
    "b1c3", "b8c6",
    "c1f4", "c8f5",
    "d1d2", "d8d7",
    "e1c1", "e8c8",
    "c1b1", "c8b8",
    "b1a1", "b8a8",
    "d1c1", "d8c8",
    "c3a4", "c6e5",
    "a4c5", "e5c4",
    "c5a6", "c4b6",   # WN_mate=a6, BN2=b6
    "d2d4", "d7d5",   # WQ=d4, BQ=d5
    "f4e3", "f5d7",
    "e3c5", "d7b5",   # WBl(dark)=c5, BBd(light)=b5
    "g1f3", "g8f6",
    "f3e5", "f6e4",
    "e5c4", "e4c3",
    "c4a3", "c3a4",   # WN=a3, BN1=a4
    "h1h3", "h8h6",
    "h3g3", "h6g6",
    "g3c3", "g6g4",   # Wait: check c3 and g4! (d4 has WQ so g4->b4 would hit d4! Let's check!)
    "c3c4", "g4b4",
]

# Wait: in QUEENSIDE_P0 above, WQ=d4 blocks g4->b4! So keep WQ on e3/f3 until BR lands on b4!
QUEENSIDE_P0 = [
    "h2h4", "h7h5",
    "d2d3", "d7d6",
    "b1c3", "b8c6",
    "c1f4", "c8f5",
    "d1d2", "d8d7",
    "e1c1", "e8c8",
    "c1b1", "c8b8",
    "b1a1", "b8a8",
    "d1c1", "d8c8",
    "c3a4", "c6e5",
    "a4c5", "e5c4",
    "c5a6", "c4b6",   # WN_mate=a6, BN2=b6
    "d2e3", "d7d5",   # WQ->e3 (keep rank 4 clear!), BQ=d5!
    "f4g5", "f5d7",   # wait: f4->g5->e3? Wait c5=(2,4), f4=(5,3): f4->d6 blocked! f4->e5->d4->c5!
    # Check Bc1(f4) -> c5: f4->e3 (occupied if Q on e3!) -> put WQ on f3 instead! d2->e3->f3? Wait d2->e3->f3 is 2 moves!
    # Or move Bc1: f4->e3->c5 FIRST, THEN Qd2->e3->f3!
]
QUEENSIDE_P0 = [
    "h2h4", "h7h5",
    "d2d3", "d7d6",
    "b1c3", "b8c6",
    "c1f4", "c8f5",
    "d1d2", "d8d7",
    "e1c1", "e8c8",
    "c1b1", "c8b8",
    "b1a1", "b8a8",
    "d1c1", "d8c8",
    "c3a4", "c6e5",
    "a4c5", "e5c4",
    "c5a6", "c4b6",   # WN_mate=a6, BN2=b6
    "f4e3", "d7e6",   # Bc1->e3, Qd8->e6
    "e3c5", "e6d5",   # Bc1=c5! BQ=d5!
    "d2e3", "f5d7",   # Qd1->e3, Bc8->d7
    "g1f3", "d7b5",   # Ng1->f3, Bc8=b5!
    "f3e5", "g8f6",
    "e5c4", "f6e4",
    "c4a3", "e4c3",   # WN=a3!
    "h1h3", "c3a4",   # BN1=a4!
    "h3g3", "h8h6",
    "g3g4", "h6f6",
    "e3f3", "f6f4",
    "f3e3", "f4b4",   # BR=b4!
    "g4c4", "d5e5",   # WR=c4!
    "e3d4", "e5d5",   # WQ=d4! BQ=d5!
]

def fref_sq(sq):
    return chess.square(7 - chess.square_file(sq), chess.square_rank(sq))

def fref_board_fen(board):
    b2 = chess.Board.empty()
    for sq in range(64):
        p = board.piece_at(sq)
        if p: b2.set_piece_at(fref_sq(sq), p)
    return b2.board_fen()

def mirror_uci(u):
    return u[0] + str(9 - int(u[1])) + u[2] + str(9 - int(u[3]))

# 1. Verify Kingside P0
bk = chess.Board()
for i, u in enumerate(KINGSIDE_P0):
    m = chess.Move.from_uci(u)
    assert m in bk.legal_moves, f"Kingside illegal at ply {i} ({u}):\n{bk}"
    bk.push(m)
assert bk.occupied.bit_count() == 32 and bk.turn == chess.WHITE
print(f"KINGSIDE_P0 PASS! plies={len(KINGSIDE_P0)}, clock={bk.halfmove_clock}")

# 2. Verify Queenside P0 matches EXACT file reflection of Kingside P0!
bq = chess.Board()
for i, u in enumerate(QUEENSIDE_P0):
    m = chess.Move.from_uci(u)
    assert m in bq.legal_moves, f"Queenside illegal at ply {i} ({u}):\n{bq}"
    bq.push(m)
assert bq.occupied.bit_count() == 32 and bq.turn == chess.WHITE
assert bq.board_fen() == fref_board_fen(bk), f"Queenside != file_ref(Kingside)!\nQ: {bq.board_fen()}\nK: {fref_board_fen(bk)}"
print(f"QUEENSIDE_P0 EXACT FILE-REFLECTION MATCH PASS! plies={len(QUEENSIDE_P0)}, clock={bq.halfmove_clock}")

# 3. Verify ALL 4 waiting-rook phase flips for BOTH Kingside and Queenside!
for name, board, w_flip_seq, w_stay_seq, b_flip_seq, b_stay_seq, wr_home, wr_alt, br_home, br_alt in [
    ("Kingside", bk, ["f1g1","g1f1","f1g1"], ["e4c4","c4d4","d4e4"],
     ["f8g8","g8f8","f8g8"], ["e5c5","c5d5","d5e5"], chess.F1, chess.G1, chess.F8, chess.G8),
    ("Queenside", bq, ["c1b1","b1c1","c1b1"], ["d4f4","f4e4","e4d4"],
     ["c8b8","b8c8","c8b8"], ["d5f5","f5e5","e5d5"], chess.C1, chess.B1, chess.C8, chess.B8),
]:
    for wf in (False, True):
        for bf in (False, True):
            bt = board.copy()
            ws = w_flip_seq if wf else w_stay_seq
            bs = b_flip_seq if bf else b_stay_seq
            for wm, bm in zip(ws, bs):
                bt.push_uci(wm); bt.push_uci(bm)
            assert bt.piece_at(wr_alt if wf else wr_home) == chess.Piece(chess.ROOK, chess.WHITE)
            assert bt.piece_at(br_alt if bf else br_home) == chess.Piece(chess.ROOK, chess.BLACK)
            assert bt.turn == chess.WHITE
    print(f"{name}: ALL 4 waiting-rook phase flips PASS!")

# 4. Verify White-first Black-win color twins (mirrored 4-ply prefix) for BOTH wings!
for name, p0, bf_prefix, target_board in [
    ("Kingside",  KINGSIDE_P0,  ["b1c3", "a7a6", "c3b1", "a6a5"], bk),
    ("Queenside", QUEENSIDE_P0, ["g1f3", "h7h6", "f3g1", "h6h5"], bq),
]:
    bm = chess.Board()
    for u in bf_prefix + [mirror_uci(x) for x in p0[1:]]:
        m = chess.Move.from_uci(u)
        assert m in bm.legal_moves, f"{name} mirror illegal: {u}\n{bm}"
        bm.push(m)
    assert bm.mirror().board_fen() == target_board.board_fen()
    assert bm.turn == chess.BLACK
    print(f"{name}: Exact White-first Black-win color-twin PASS! (plies={len(bf_prefix)+len(p0)-1})")
