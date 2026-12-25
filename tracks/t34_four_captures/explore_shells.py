"""Phase 1 Shell Explorer for Four-Captures Theorem (>= 29 men / draw at capture 4)."""
import chess
import chess.engine
import time

SF_PATH = "/opt/homebrew/bin/stockfish"

SHELLS = {
    "3cap_base (4m)": ["d2d4", "h2h4", "g1h3", "b1c3"],
    "d3_Be3_Nh3_Nc3 (4m)": ["d2d3", "c1e3", "g1h3", "b1c3"],
    "d4_Be3_Nh3_Nc3 (4m)": ["d2d4", "c1e3", "g1h3", "b1c3"],
    "d3_h4_Nh3_Nc3_Be3 (5m)": ["d2d3", "h2h4", "g1h3", "b1c3", "c1e3"],
    "d4_h4_Nh3_Nc3_Be3 (5m)": ["d2d4", "h2h4", "g1h3", "b1c3", "c1e3"],
    "3cap+e3 (5m)": ["d2d4", "h2h4", "g1h3", "b1c3", "e2e3"],
    "3cap+Bd2 (5m)": ["d2d4", "h2h4", "g1h3", "b1c3", "c1d2"],
    "3cap+Qd2 (5m)": ["d2d4", "h2h4", "g1h3", "b1c3", "d1d2"],
    "d3_Be3_Nh3_Nc3_Qd2 (5m)": ["d2d3", "c1e3", "g1h3", "b1c3", "d1d2"],
    "d3_Be3_Nh3_Nc3_g3 (5m)": ["d2d3", "c1e3", "g1h3", "b1c3", "g2g3"],
    "d4_e3_Nh3_Nc3_Qe2 (5m)": ["d2d4", "e2e3", "g1h3", "b1c3", "d1e2"],
    "d4_e3_Nh3_Nc3_Qf3 (5m)": ["d2d4", "e2e3", "g1h3", "b1c3", "d1f3"],
    "g3_Bg2_Nh3_OO (4m)": ["g2g3", "f1g2", "g1h3", "e1g1"],
    "g3_Bg2_Nf3_OO (4m)": ["g2g3", "f1g2", "g1f3", "e1g1"],
    "g3_Bg2_Nh3_Rf1_Nc3 (5m)": ["g2g3", "f1g2", "g1h3", "h1f1", "b1c3"],
    "e3_Be2_Nf3_OO (4m)": ["e2e3", "f1e2", "g1f3", "e1g1"],
    "e3_Be2_Nh3_OO (4m)": ["e2e3", "f1e2", "g1h3", "e1g1"],
    "d3_e3_Nd2_Nh3_Be2 (5m)": ["d2d3", "e2e3", "b1d2", "g1h3", "f1e2"],
    "d4_h4_Nh3_Nc3_e3_Bd2 (6m)": ["d2d4", "h2h4", "g1h3", "b1c3", "e2e3", "c1d2"],
    "d3_h4_Nh3_Nc3_Be3_Qd2 (6m)": ["d2d3", "h2h4", "g1h3", "b1c3", "c1e3", "d1d2"],
}

# Pre-staged aggressive 32-man Black armies (EXACTLY 16 Black men on ranks 4-8!)
ATTACK_SETUPS = [
    # 1. f2 battery: Bc5, Qf6, Rf8, Ra8, Bc8, Kg8, Nc6, Ne4, pawns a7,b7,c7,d7,e5,f5,g7,h7 (8+8=16)
    ("f2_battery", "r1b2rk1/pppp2pp/2n2q2/2b1pp2/4n3/8/8/8"),
    # 2. kingside storm: Ra8, Bc8, Ke8, Rh6, Bc7, Qd6, Nc6, Ng4, pawns a7,b7,d7,e5,f5,g7,h7,c5 -> 16
    ("kingside_storm", "r1b1k3/ppbp2pp/2nq3r/2p1pp2/6n1/8/8/8"),
    # 3. e-file + double knight f3 smother: Ra8, Bc8, Ke8, Rd6, Bb4, Qe5, Nc6, Nh4, pawns a7..h7(7)+e4+h5 -> check 16
    ("e_file_smother", "r1b1k3/pppp1pp1/2nr4/4q2p/1b2p2n/8/8/8"),
    # 4. dark_sq_assault: Ra8, Rd8, Ke8, Bc8, Bc5, Qh5, Nc6, Ng4, pawns a7,b7,c7,d7,e5,f7,g7,h7 -> 16
    ("dark_sq_assault", "r1brk3/pppp1ppp/2n5/2b1p2q/6n1/8/8/8"),
    # 5. queenside_pin: Ra8, Bc8, Ke8, Rd6, Bb4, Qa5, Nc6, Nf6, pawns a7,b7,c7,d7,e4,f7,g7,h7 -> 16
    ("queenside_pin", "r1b1k3/pppp1ppp/2nr1n2/q7/1b2p3/8/8/8"),
    # 6. max_blitz: Rd8, Re8, Kg8, Bc5, Bf5, Qe6, Nc6, Ng4, pawns a7,b7,c7,d7,e5,f7,g7,h7 -> 16
    ("max_blitz", "3rr1k1/pppp1ppp/2n1q3/2b1pb2/6n1/8/8/8"),
]


def build_position(white_moves, black_fen_top):
    b_w = chess.Board()
    for uci in white_moves:
        b_w.turn = chess.WHITE
        m = chess.Move.from_uci(uci)
        assert b_w.is_legal(m), f"Illegal white move {uci} in {white_moves}"
        b_w.push(m)
    b = chess.Board(None)
    for sq in chess.SQUARES:
        p = b_w.piece_at(sq)
        if p and p.color == chess.WHITE:
            b.set_piece_at(sq, p)
    b_top = chess.Board(black_fen_top + " b - - 0 1")
    black_count = 0
    for sq in chess.SQUARES:
        p = b_top.piece_at(sq)
        if p and p.color == chess.BLACK:
            if b.piece_at(sq) is not None:
                return None
            b.set_piece_at(sq, p)
            black_count += 1
    assert black_count == 16, f"Expected 16 black pieces in {black_fen_top}, got {black_count}"
    b.turn = chess.BLACK
    b.castling_rights = 0
    if not b.is_valid():
        return None
    if b.is_check():
        return None
    return b


def play_4cap_game(engine, board, depth=9, max_plies=18):
    b = board.copy()
    moves = []
    for ply in range(max_plies):
        men = b.occupied.bit_count()
        if men <= 28:
            return "DRAW_CAP4", ply, men, moves
        if b.is_checkmate():
            return ("WHITE_MATED" if b.turn == chess.WHITE else "BLACK_MATED"), ply, men, moves
        if b.is_game_over(claim_draw=False):
            return "DRAW_RULE", ply, men, moves
        legal = list(b.legal_moves)
        if b.turn == chess.WHITE:
            if men == 29:
                caps = [m for m in legal if b.is_capture(m)]
                if caps:
                    b.push(caps[0])
                    moves.append(caps[0].uci())
                    return "DRAW_W4", ply + 1, b.occupied.bit_count(), moves
            m = engine.play(b, chess.engine.Limit(depth=depth)).move
        else:
            if men == 29:
                allowed = [m for m in legal if not b.is_capture(m)]
                if not allowed:
                    return "DRAW_B4", ply, men, moves
                m = engine.play(b, chess.engine.Limit(depth=depth), root_moves=allowed).move
            else:
                m = engine.play(b, chess.engine.Limit(depth=depth)).move
        b.push(m)
        moves.append(m.uci())
    return "SURV", max_plies, b.occupied.bit_count(), moves


def main():
    t0 = time.time()
    engine = chess.engine.SimpleEngine.popen_uci(SF_PATH)
    engine.configure({"Threads": 4, "Hash": 64})
    try:
        for name, wmoves in SHELLS.items():
            results = []
            mated = None
            for aname, afen in ATTACK_SETUPS:
                b = build_position(wmoves, afen)
                if b is None:
                    results.append(f"{aname[:6]}:SKIP")
                    continue
                status, plies, men, mv = play_4cap_game(engine, b, depth=9, max_plies=18)
                results.append(f"{aname[:6]}:{status}({plies}p)")
                if status == "WHITE_MATED":
                    mated = (aname, b.fen(), mv)
            tag = "MATED" if mated else "OK"
            print(f"{tag:5s} | {name:27s} | " + " ".join(results), flush=True)
            if mated:
                print(f"    WITNESS ({mated[0]}): {mated[1]} -> {' '.join(mated[2])}", flush=True)
    finally:
        engine.quit()
    print(f"Done in {time.time()-t0:.1f}s")


if __name__ == "__main__":
    main()
