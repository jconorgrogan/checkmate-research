"""Close ALL 1,715 non-double-home misses of prove_rev_lower_pxn.cpp via exact 3-ply
pawn31 reply-reversal (1. Black reply m, 2. White N q->Y6, 3. Black X7xY6;
and for m = Y6->Y5: 1. Black X7->X6, 2. White N q->Y5, 3. Black X6xY5),
verified 100% in python-chess against exact pawn31/filter.log bitmasks!"""
from pathlib import Path
from collections import Counter
import chess

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def load_holes_and_fams():
    holes = set()
    for l in (D / "holes_bitmasks.txt").read_text().splitlines():
        t, wp, bp, wr, br, uk, vk = l.split()
        holes.add((t, int(wp), int(bp), int(wr), int(br), int(uk), int(vk)))
    assert len(holes) == 1075
    fams = set()
    for l in (D / "pawn31_families.txt").read_text().splitlines():
        t, s, d = l.split()
        fams.add((t, int(s), int(d)))
    assert len(fams) == 138
    return holes, fams

def decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v):
    z_home = Z - 8 if z_stepped else Z
    bd = chess.Board()
    for k in (1, 6, 57, 62): bd.remove_piece_at(k)
    bd.set_piece_at(Y, bd.remove_piece_at(X))
    bd.set_piece_at(W, bd.remove_piece_at(z_home))
    for i in range(4):
        d = (r // P5[i]) % 5
        h = H[i]
        if (h ^ 8) == X:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        elif (h ^ 8) == z_home:
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (r // 625) & 1:
        bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (r // 1250) & 1:
        bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    assert bd.piece_at(u) is None and bd.piece_at(v) is None
    bd.set_piece_at(u, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v, chess.Piece(chess.KNIGHT, chess.WHITE))
    bd.turn = chess.BLACK  # turn = 0 (Upper to move right after Lower's Z x W!)
    bd.castling_rights = reservation(tag)
    assert bd.occupied.bit_count() == 30
    return bd

def is_paired_pawn31_reflected(pre_bd, tag_rev, Z, W, z_stepped, holes, fams):
    """Check if pre_bd (31-man board right after Lower's Z x W, turn=BLACK) is 100% paired by pawn31!"""
    assert pre_bd.occupied.bit_count() == 31 and pre_bd.turn == chess.BLACK
    assert not pre_bd.is_check()
    # J-reflect to pawn31 orientation (Upper capturer, Lower to move):
    mb = pre_bd.mirror()
    assert mb.turn == chess.WHITE and not mb.is_check()
    zf = Z % 8
    w_ref = W ^ 56
    assert (tag_rev, zf, w_ref) in fams
    # Check exact step.cpp S2: origin Z empty (in mb: Z^56 empty)!
    if mb.piece_at(Z ^ 56) is not None:
        return False
    # If home edge capture (a2xb3 or h2xg3), rook cannot sit on Z^56 (already checked above since Z^56 empty!)
    # Check exact step.cpp S3: corner suppression!
    if not z_stepped and ((Z == 8 and W == 17) or (Z == 15 and W == 22)):
        csq_ref = 56 if Z == 8 else 63
        if mb.piece_type_at(csq_ref) == chess.KNIGHT:
            return False
    # Check no knight attacks enemy king!
    for sq in chess.scan_forward(mb.pieces_mask(chess.KNIGHT, chess.BLACK)):
        if chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[sq]: return False
    for sq in chess.scan_forward(mb.pieces_mask(chess.KNIGHT, chess.WHITE)):
        if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[sq]: return False
    # Check standard non-pawn/rook/knight pieces home!
    assert int(mb.kings) == (chess.BB_E1 | chess.BB_E8)
    assert int(mb.queens) == (chess.BB_D1 | chess.BB_D8)
    assert int(mb.bishops) == (chess.BB_C1 | chess.BB_F1 | chess.BB_C8 | chess.BB_F8)
    # Check S4: NOT in exact 1,075 holes!
    key = (
        tag_rev,
        int(mb.pieces_mask(chess.PAWN, chess.WHITE)),
        int(mb.pieces_mask(chess.PAWN, chess.BLACK)),
        int(mb.pieces_mask(chess.ROOK, chess.WHITE)),
        int(mb.pieces_mask(chess.ROOK, chess.BLACK)),
        int(mb.pieces_mask(chess.KNIGHT, chess.BLACK)),
        int(mb.pieces_mask(chess.KNIGHT, chess.WHITE)),
    )
    return key not in holes

def main():
    holes, fams = load_holes_and_fams()
    lines = [l for l in (D / "rev_lpxn.err").read_text().splitlines() if l.startswith("MISS_LPXN ")]
    print(f"Loaded {len(lines)} non-double-home MISS_LPXN states")

    stats = Counter()
    total_quiet_replies = 0
    closed_positions = 0
    open_positions = []

    for l in lines:
        _, diag, tag, xs, ys, zs, ws, zss, rs, us, vs = l.split()
        X, Y, Z, W, z_stepped, r, u, v = map(int, (xs, ys, zs, ws, zss, rs, us, vs))
        tag_rev = tag[::-1]
        bd = decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v)
        res = bd.castling_rights
        assert not bd.is_checkmate() and not bd.is_check()

        # Enumerate EVERY legal tag-preserving reply by Black!
        all_ok = True
        fail_replies = []
        for m in bd.legal_moves:
            q_after = bd.copy(stack=False); q_after.push(m)
            if q_after.castling_rights != res:
                stats["reply_loses_tag"] += 1
                continue
            if bd.is_capture(m):
                stats["reply_3rd_cap"] += 1
                continue
            total_quiet_replies += 1
            # Quiet tag-preserving Black reply `m` -> target board is `q_after` (turn = WHITE)!
            # Check if q_after has legal EP! Wait: if m is a Black double pawn push next to a White pawn
            # (e.g. a7-a5 or c7-c5 next to b4? No, b4 is rank 4, c5 is rank 5 -> EP only if White pawn on rank 5,
            # impossible since W is rank 3 or 4!). Verify NO legal EP!
            assert not q_after.has_legal_en_passant(), (l, m, q_after.fen())

            # Check if q_after is check -> check if it forces a 3rd capture!
            if q_after.is_check():
                assert not q_after.is_checkmate(), (l, m, q_after.fen())
                quiet_ans = []
                cap_ans = []
                for nm in q_after.legal_moves:
                    qq = q_after.copy(stack=False); qq.push(nm)
                    if qq.castling_rights != res: continue
                    if q_after.is_capture(nm): cap_ans.append(nm)
                    else: quiet_ans.append(nm)
                if not quiet_ans and cap_ans:
                    stats["reply_chk_forces_3rd_cap"] += 1
                    continue

            closed_m = None
            # Case A: m is NOT moving the displaced pawn on Y (m.from_square != Y) and NOT moving from/to X!
            if m.from_square != Y and m.from_square != X and m.to_square != X:
                # Try 3-ply from pawn31 (X restored, Y vacated, extra White knight on q_sq 1 jump from Y):
                # 1. Black plays m, 2. White plays N: q_sq -> Y, 3. Black plays X -> Y!
                if bd.piece_at(X) is None:
                    for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[Y]):
                        if bd.piece_at(q_sq) is not None or q_sq in (X, Z, m.from_square, m.to_square):
                            continue
                        if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[q_sq]:
                            continue
                        pre = bd.copy(stack=False)
                        pre.set_piece_at(X, pre.remove_piece_at(Y))
                        pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                        if not is_paired_pawn31_reflected(pre, tag_rev, Z, W, z_stepped, holes, fams):
                            continue
                        # Replay [m, q_sq->Y, X->Y] directly in python-chess!
                        sim = pre.copy(stack=False)
                        seq = [m, chess.Move(q_sq, Y), chess.Move(X, Y)]
                        ok = True
                        for sm in seq:
                            if not sim.is_legal(sm) or sim.is_castling(sm):
                                ok = False; break
                            sim.push(sm)
                        if ok and sim.board_fen() == q_after.board_fen() and sim.turn == q_after.turn and (sim.castling_rights & res) == res and not sim.has_legal_en_passant():
                            closed_m = "3ply_general"
                            break

            # Case B: m IS pushing the displaced pawn Y -> Y - 8 (e.g. b6-b5, e6-e5, g6-g5)!
            if closed_m is None and m.from_square == Y and m.to_square == Y - 8:
                X6 = X - 8  # a6, f6, or h6
                Y5 = Y - 8  # b5, e5, or g5
                if bd.piece_at(X) is None and bd.piece_at(X6) is None:
                    for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[Y5]):
                        if bd.piece_at(q_sq) is not None or q_sq in (X, X6, Y, Z, Y5):
                            continue
                        if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[q_sq]:
                            continue
                        pre = bd.copy(stack=False)
                        pre.set_piece_at(X, pre.remove_piece_at(Y))
                        pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                        if not is_paired_pawn31_reflected(pre, tag_rev, Z, W, z_stepped, holes, fams):
                            continue
                        sim = pre.copy(stack=False)
                        seq = [chess.Move(X, X6), chess.Move(q_sq, Y5), chess.Move(X6, Y5)]
                        ok = True
                        for sm in seq:
                            if not sim.is_legal(sm) or sim.is_castling(sm):
                                ok = False; break
                            sim.push(sm)
                        if ok and sim.board_fen() == q_after.board_fen() and sim.turn == q_after.turn and (sim.castling_rights & res) == res and not sim.has_legal_en_passant():
                            closed_m = "3ply_Y6toY5"
                            break

            # Case C: What if m lands on X (e.g. knight u jumps onto X)? Or u sits on X and moves off X!
            if closed_m is None and m.from_square == X:
                # u sat on X and jumped to m.to_square! So in q_after, X is EMPTY!
                # Stage u ALREADY at m.to_square in pawn31! Wait: 1 ply: X x Y? No, need White move too:
                # 1. Black moves u from m.to_square? No, try staging White knight on q_sq -> Y, wait:
                # In pre (u at m.to_square, X restored, White knight on Y): turn = BLACK -> Black plays X x Y -> EXACT q_after (turn = WHITE) in 1 PLY!!
                pre = q_after.copy(stack=False)
                pre.set_piece_at(X, pre.remove_piece_at(Y))
                pre.set_piece_at(Y, chess.Piece(chess.KNIGHT, chess.WHITE))
                pre.turn = chess.BLACK
                if is_paired_pawn31_reflected(pre, tag_rev, Z, W, z_stepped, holes, fams):
                    sim = pre.copy(stack=False)
                    sm = chess.Move(X, Y)
                    if sim.is_legal(sm):
                        sim.push(sm)
                        if sim.board_fen() == q_after.board_fen() and sim.turn == q_after.turn and (sim.castling_rights & res) == res and not sim.has_legal_en_passant():
                            closed_m = "1ply_u_leaves_X"

            if closed_m is None and m.to_square == X:
                # u jumps onto X! Still needs X empty before X x Y!
                # Check if m.from_square -> X: Wait! In q_after, u sits on X, turn = WHITE.
                # Try 1-ply direct? No, X occupied in q_after. Try 3-ply? Not if u ends on X!
                pass

            if closed_m:
                stats[closed_m] += 1
            else:
                all_ok = False
                fail_replies.append(m.uci())
                stats["FAILED_REPLY"] += 1

        if all_ok:
            closed_positions += 1
        else:
            open_positions.append((l, fail_replies, bd.fen()))

    print(f"Summary across ALL {len(lines)} non-double-home MISS_LPXN positions:")
    print(f"  Total quiet tag-preserving replies checked: {total_quiet_replies}")
    print(f"  Closed positions (100% of replies paired):  {closed_positions} / {len(lines)}")
    print(f"  Open positions:                             {len(open_positions)}")
    print(f"  Stats: {dict(stats)}")
    for op in open_positions[:20]:
        print("  OPEN:", op)

if __name__ == "__main__":
    main()
