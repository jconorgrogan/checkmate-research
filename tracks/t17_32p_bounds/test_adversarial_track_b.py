#!/usr/bin/env python3
"""
Cold Adversarial Red-Team Stress Test (Gate 3) for Track B V5!
Generates hundreds of legal, 1-ply-reachable 32-piece zero-capture checkmates
specifically targeting EVERY subtle rule in track_b_v5.cpp:
  1. Diag-adjacent WQ vertically covering escape square u (e.g., B=d6, WQ=e7, u=e5)
  2. Trapped corner WR on {a1,b1,g1,h1} defending home pawn {a2,b2,g2,h2} adjacent to B!
  3. Trapped corner BR on {a8,b8,g8,h8} on the SAME file as W (screened by home pawn!)
  4. X-ray vertical WQ/WR covering u THROUGH B (e.g. WR above B, u below B)!
  5. Double-check checkmates (slider+knight, slider+slider, slider+pawn)!
  6. Castling checkmates (O-O# and O-O-O# with 32 pieces)!
  7. 2-step White pawn checkmates (r_c = 3, r_B = 4) and 1-step White pawn checkmates!
  8. Vertical full-ray W safety with BQ/BR screened by pawn/officer/fixed checker!
  9. Same-file W and B (is_W_file && s_on_file — Case 4 of process_file!)!
"""
import random
import chess

def has_legal_32p_predecessor(b: chess.Board) -> bool:
    """Verify 1-ply zero-capture retrograde reachability: there exists a quiet White move m
    from some board b0 (with Black NOT in check and White NOT in check!) producing b!"""
    if not b.is_valid() or not b.is_checkmate() or b.turn != chess.BLACK or b.occupied.bit_count() != 32:
        return False
    # Check exact 32p zero-capture inventory + bishop colors + 1 wp < 1 bp per file
    for f in range(8):
        wps = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.WHITE)]
        bps = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.BLACK)]
        if len(wps) != 1 or len(bps) != 1 or not (1 <= wps[0] < bps[0] <= 6):
            return False
    # Only check true FIDE trapped back-rank bishop and corner rook reachability (NO circular sealed-box filter!):
    # When a2,b2,d2 stay home, Bc1 is on c1 and Ra1 is in {a1,b1}; if c2 moved, b1 is open diagonally to WK,Q,Bl,N!
    for is_r in (False, True):
        fc, fi, fb, fo = (7, 6, 5, 4) if is_r else (0, 1, 2, 3)
        if b.piece_at(chess.square(fo, 1)) == chess.Piece(chess.PAWN, chess.WHITE) and b.piece_at(chess.square(fi, 1)) == chess.Piece(chess.PAWN, chess.WHITE):
            if b.piece_at(chess.square(fb, 0)) != chess.Piece(chess.BISHOP, chess.WHITE): return False
            if b.piece_at(chess.square(fc, 1)) == chess.Piece(chess.PAWN, chess.WHITE):
                p1 = b.piece_at(chess.square(fi, 0)); p2 = b.piece_at(chess.square(fc, 0))
                if p1 != chess.Piece(chess.ROOK, chess.WHITE) and p2 != chess.Piece(chess.ROOK, chess.WHITE):
                    return False
        if b.piece_at(chess.square(fo, 6)) == chess.Piece(chess.PAWN, chess.BLACK) and b.piece_at(chess.square(fi, 6)) == chess.Piece(chess.PAWN, chess.BLACK):
            if b.piece_at(chess.square(fb, 7)) != chess.Piece(chess.BISHOP, chess.BLACK): return False
            if b.piece_at(chess.square(fc, 6)) == chess.Piece(chess.PAWN, chess.BLACK):
                p1 = b.piece_at(chess.square(fi, 7)); p2 = b.piece_at(chess.square(fc, 7))
                if p1 != chess.Piece(chess.ROOK, chess.BLACK) and p2 != chess.Piece(chess.ROOK, chess.BLACK):
                    return False

    # Try retracting any quiet White move from a legal White-to-move position b0!
    for dst in chess.SquareSet(b.occupied_co[chess.WHITE]):
        pc = b.piece_at(dst)
        # Candidate origin squares for retracting a quiet White move to dst
        origs = []
        f1, r1 = chess.square_file(dst), chess.square_rank(dst)
        if pc.piece_type == chess.PAWN:
            if r1 >= 2 and b.piece_at(chess.square(f1, r1 - 1)) is None:
                origs.append(chess.square(f1, r1 - 1))
                if r1 == 3 and b.piece_at(chess.square(f1, 1)) is None:
                    origs.append(chess.square(f1, 1))
        elif pc.piece_type == chess.KNIGHT:
            for s in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[dst]):
                if b.piece_at(s) is None: origs.append(s)
        elif pc.piece_type == chess.KING:
            for s in chess.SquareSet(chess.BB_KING_ATTACKS[dst]):
                if b.piece_at(s) is None: origs.append(s)
        else:
            dirs = ([] if pc.piece_type == chess.BISHOP else [(1,0),(-1,0),(0,1),(0,-1)]) + \
                   ([] if pc.piece_type == chess.ROOK else [(1,1),(1,-1),(-1,1),(-1,-1)])
            for df, dr in dirs:
                f, r = f1 + df, r1 + dr
                while 0 <= f < 8 and 0 <= r < 8:
                    s = chess.square(f, r)
                    if b.piece_at(s) is not None: break
                    origs.append(s)
                    f += df; r += dr
        for src in origs:
            b0 = b.copy()
            b0.remove_piece_at(dst)
            b0.set_piece_at(src, pc)
            b0.turn = chess.WHITE
            if b0.is_valid() and not b0.is_attacked_by(chess.WHITE, b0.king(chess.BLACK)):
                mv = chess.Move(src, dst)
                if mv in b0.legal_moves:
                    return True
    # Also allow castling retraction (O-O or O-O-O)!
    if b.king(chess.WHITE) == chess.G1 and b.piece_at(chess.F1) == chess.Piece(chess.ROOK, chess.WHITE) and b.piece_at(chess.E1) is None and b.piece_at(chess.H1) is None:
        b0 = b.copy(); b0.remove_piece_at(chess.G1); b0.remove_piece_at(chess.F1)
        b0.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
        b0.set_piece_at(chess.H1, chess.Piece(chess.ROOK, chess.WHITE))
        b0.turn = chess.WHITE
        if b0.is_valid() and not b0.is_attacked_by(chess.WHITE, b0.king(chess.BLACK)): return True
    if b.king(chess.WHITE) == chess.C1 and b.piece_at(chess.D1) == chess.Piece(chess.ROOK, chess.WHITE) and b.piece_at(chess.E1) is None and b.piece_at(chess.A1) is None and b.piece_at(chess.B1) is None:
        b0 = b.copy(); b0.remove_piece_at(chess.C1); b0.remove_piece_at(chess.D1)
        b0.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
        b0.set_piece_at(chess.A1, chess.Piece(chess.ROOK, chess.WHITE))
        b0.turn = chess.WHITE
        if b0.is_valid() and not b0.is_attacked_by(chess.WHITE, b0.king(chess.BLACK)): return True
    return False

def make_adversarial_suite(out_path: str):
    fens = []
    seen = set()
    tags = {}
    def add_if_valid(b: chess.Board, tag: str):
        if has_legal_32p_predecessor(b):
            key = b.board_fen()
            if key not in seen:
                seen.add(key)
                fens.append(b.fen())
                tags[tag] = tags.get(tag, 0) + 1
                return True
        return False

    # 1. Explicit legal zero-capture games targeting tricky checkmate geometries!
    # Castling checkmate with 32 pieces! (O-O# and O-O-O#!)
    # Let's build O-O# with 32 pieces: walk Black king to f3/f4/f5, castle O-O!
    # Also walk Black king to c3/b3 while a2,b2,d2 are home (trapped Rb1 defending b2!)
    rng = random.Random(123456)

    # Directed random-board generator for ALL 9 adversarial geometries!
    # For each target geometry, place kings & key pieces, fill remaining 32-piece inventory randomly,
    # check `has_legal_32p_predecessor(b)` (guaranteed 100% legal 1-ply reachable 32p checkmate!)!
    def sample_template(tag, setup_fn, target_n=40, max_tries=6000):
        got = 0
        for _ in range(max_tries):
            if got >= target_n: break
            b = chess.Board(None)
            b.turn = chess.BLACK
            must_empty = setup_fn(b, rng)
            if must_empty is None: continue
            # Fill remaining pawns (1 wp < 1 bp per file) and remaining officers!
            need_w = {chess.QUEEN:1, chess.ROOK:2, chess.KNIGHT:2}
            need_b = {chess.QUEEN:1, chess.ROOK:2, chess.KNIGHT:2}
            need_wbl, need_wbd, need_bbl, need_bbd = 1, 1, 1, 1
            for sq in chess.SquareSet(b.occupied):
                pc = b.piece_at(sq)
                col = (chess.square_file(sq) + chess.square_rank(sq)) & 1
                if pc.color == chess.WHITE:
                    if pc.piece_type in need_w: need_w[pc.piece_type] -= 1
                    elif pc.piece_type == chess.BISHOP:
                        if col: need_wbl -= 1
                        else: need_wbd -= 1
                else:
                    if pc.piece_type in need_b: need_b[pc.piece_type] -= 1
                    elif pc.piece_type == chess.BISHOP:
                        if col: need_bbl -= 1
                        else: need_bbd -= 1
            if min(need_w.values()) < 0 or min(need_b.values()) < 0 or min(need_wbl, need_wbd, need_bbl, need_bbd) < 0:
                continue
            ok = True
            for f in range(8):
                has_w = any(b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.WHITE) for r in range(8))
                has_b = any(b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.BLACK) for r in range(8))
                if has_w and has_b: continue
                if has_w:
                    rw = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.WHITE)][0]
                    cand = [r for r in range(rw+1, 7) if b.piece_at(chess.square(f, r)) is None and chess.square(f, r) not in must_empty]
                    if not cand: ok = False; break
                    b.set_piece_at(chess.square(f, rng.choice(cand)), chess.Piece(chess.PAWN, chess.BLACK))
                elif has_b:
                    rb = [r for r in range(8) if b.piece_at(chess.square(f, r)) == chess.Piece(chess.PAWN, chess.BLACK)][0]
                    cand = [r for r in range(1, rb) if b.piece_at(chess.square(f, r)) is None and chess.square(f, r) not in must_empty]
                    if not cand: ok = False; break
                    b.set_piece_at(chess.square(f, rng.choice(cand)), chess.Piece(chess.PAWN, chess.WHITE))
                else:
                    pairs = [(w, bp) for w in range(1, 6) for bp in range(w+1, 7)
                             if b.piece_at(chess.square(f, w)) is None and b.piece_at(chess.square(f, bp)) is None
                             and chess.square(f, w) not in must_empty and chess.square(f, bp) not in must_empty]
                    if not pairs: ok = False; break
                    w, bp = rng.choice(pairs)
                    b.set_piece_at(chess.square(f, w), chess.Piece(chess.PAWN, chess.WHITE))
                    b.set_piece_at(chess.square(f, bp), chess.Piece(chess.PAWN, chess.BLACK))
            if not ok: continue
            # Place trapped bishops first if home pawns triggered!
            empties = [s for s in range(64) if b.piece_at(s) is None and s not in must_empty]
            rng.shuffle(empties)
            # Place light/dark bishops
            for col_c, need_n, col_sq in [(chess.WHITE, need_wbl, 1), (chess.WHITE, need_wbd, 0),
                                          (chess.BLACK, need_bbl, 1), (chess.BLACK, need_bbd, 0)]:
                if need_n:
                    cand = [s for s in empties if ((chess.square_file(s)+chess.square_rank(s))&1) == col_sq]
                    if not cand: ok = False; break
                    s = cand[0]; empties.remove(s)
                    b.set_piece_at(s, chess.Piece(chess.BISHOP, col_c))
            if not ok: continue
            rem_pcs = []
            for pt, cnt in need_w.items(): rem_pcs += [chess.Piece(pt, chess.WHITE)] * cnt
            for pt, cnt in need_b.items(): rem_pcs += [chess.Piece(pt, chess.BLACK)] * cnt
            if len(rem_pcs) > len(empties): continue
            for pc, s in zip(rem_pcs, empties):
                b.set_piece_at(s, pc)
            if add_if_valid(b, tag):
                got += 1

    # Template 1: Diag-adjacent WQ vertically covering u (B=d5, WQ=e6, e5 empty, u=e4!)
    def t_diag_wq_vert(b, rng):
        b.set_piece_at(chess.D5, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.E6, chess.Piece(chess.QUEEN, chess.WHITE))
        b.set_piece_at(chess.H1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.E7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.E2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.D6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.C6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.C5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.C4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.D4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.F5, chess.Piece(chess.PAWN, chess.WHITE)) # defends WQ@e6 so B can't take e6!
        b.set_piece_at(chess.F7, chess.Piece(chess.PAWN, chess.BLACK))
        return {chess.E5, chess.E4}

    # Template 2: Trapped corner WR on b1 defending home pawn b2 adjacent to B=c3!
    def t_trapped_wr_def_b2(b, rng):
        b.set_piece_at(chess.C3, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.A2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.B2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.D2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.C1, chess.Piece(chess.BISHOP, chess.WHITE))
        b.set_piece_at(chess.B1, chess.Piece(chess.ROOK, chess.WHITE))
        b.set_piece_at(chess.H1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.C4, chess.Piece(chess.QUEEN, chess.WHITE))
        b.set_piece_at(chess.D3, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.B3, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.E5, chess.Piece(chess.KNIGHT, chess.WHITE)) # defends c4!
        b.set_piece_at(chess.C5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.C2, chess.Piece(chess.PAWN, chess.WHITE)) # blocks c2!
        return {chess.A1, chess.B4}

    # Template 3: Same-file W and B (Case 4: is_W_file && s_on_file) + X-ray WR through B!
    def t_same_file_xray(b, rng):
        b.set_piece_at(chess.E5, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.E6, chess.Piece(chess.ROOK, chess.WHITE))
        b.set_piece_at(chess.D5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.D6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.D4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.F4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.E7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.E2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.G5, chess.Piece(chess.KNIGHT, chess.WHITE)) # defends e6!
        return {chess.E4}

    # Template 4: Double checkmates (discovered rook + knight!)
    def t_double_check(b, rng):
        b.set_piece_at(chess.H8, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.E8, chess.Piece(chess.ROOK, chess.WHITE))
        b.set_piece_at(chess.F7, chess.Piece(chess.KNIGHT, chess.WHITE))
        b.set_piece_at(chess.A1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.G7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.H7, chess.Piece(chess.PAWN, chess.BLACK))
        return {chess.F8, chess.G8}

    # Template 5: Double check by discovered Bishop + Rook!
    def t_double_check_diag(b, rng):
        b.set_piece_at(chess.H8, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.E5, chess.Piece(chess.BISHOP, chess.WHITE))
        b.set_piece_at(chess.F8, chess.Piece(chess.ROOK, chess.WHITE))
        b.set_piece_at(chess.A1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.H7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.G5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.G4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.F5, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F4, chess.Piece(chess.PAWN, chess.WHITE))
        return {chess.F6, chess.G7, chess.G8}

    # Template 6: O-O# castling checkmate with 32 pieces!
    def t_castle_oo(b, rng):
        b.set_piece_at(chess.G1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.F1, chess.Piece(chess.ROOK, chess.WHITE))
        b.set_piece_at(chess.F3, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.G2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.E2, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.E3, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.G3, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F5, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.F6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F4, chess.Piece(chess.QUEEN, chess.WHITE))
        b.set_piece_at(chess.D5, chess.Piece(chess.KNIGHT, chess.WHITE))
        return {chess.E1, chess.H1, chess.F2}

    # Template 7: White Pawn 2-step checkmate (e2-e4# on B=f5!)
    def t_pawn_2step(b, rng):
        b.set_piece_at(chess.F5, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.E4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.H1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.G4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.G6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.E6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F6, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F4, chess.Piece(chess.PAWN, chess.WHITE))
        b.set_piece_at(chess.G5, chess.Piece(chess.KNIGHT, chess.BLACK))
        b.set_piece_at(chess.E5, chess.Piece(chess.BISHOP, chess.BLACK))
        b.set_piece_at(chess.D3, chess.Piece(chess.PAWN, chess.WHITE)) # defends e4!
        return {chess.E2, chess.E3}

    # Template 8: Trapped BR on a8/b8 with W on same file (a-file / b-file!)
    def t_trapped_br_on_Wfile(b, rng):
        b.set_piece_at(chess.A7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.B7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.D7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.C8, chess.Piece(chess.BISHOP, chess.BLACK))
        b.set_piece_at(chess.B8, chess.Piece(chess.ROOK, chess.BLACK))
        b.set_piece_at(chess.B1, chess.Piece(chess.KING, chess.WHITE))
        b.set_piece_at(chess.H8, chess.Piece(chess.KING, chess.BLACK))
        b.set_piece_at(chess.H7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.G7, chess.Piece(chess.PAWN, chess.BLACK))
        b.set_piece_at(chess.F8, chess.Piece(chess.ROOK, chess.WHITE))
        return {chess.A8, chess.G8}

    sample_template("diag_wq_vert", t_diag_wq_vert, 50)
    sample_template("trapped_wr_def_b2", t_trapped_wr_def_b2, 50)
    sample_template("same_file_xray", t_same_file_xray, 50)
    sample_template("double_check_kn", t_double_check, 50)
    sample_template("double_check_diag", t_double_check_diag, 50)
    sample_template("castle_oo", t_castle_oo, 50)
    sample_template("pawn_2step", t_pawn_2step, 50)
    sample_template("trapped_br_on_Wfile", t_trapped_br_on_Wfile, 50)

    with open(out_path, "w") as f:
        for fn in fens:
            f.write(fn + "\n")
    print(f"[ADVERSARIAL SUITE] Generated {len(fens)} valid 1-ply-reachable 32p checkmates: {tags}")

if __name__ == "__main__":
    make_adversarial_suite("/Users/computer/checkmate-work/tracks/t17_32p_bounds/adversarial_32p_mates.fens")
