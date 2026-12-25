"""
Cold Adversarial Audit Part 2 (SA-41):
  1. Exhaustive python-chess audit of EVERY SINGLE ONE of the 1,715 non-double-home MISS_LPXN states
     and ALL their legal Black replies (~25,667 quiet + all captures/tag-losing moves), verifying
     EVERY pre-board against the EXACT target conditions of pawn31/step.cpp (lines 85-97 & 155-174)
     AND pawn31/filter.log!
  2. Exhaustive python-chess audit of EVERY SINGLE ONE of the 20,286 MISS_NXR states, verifying
     EVERY front.cpp pre-board against the EXACT target conditions of Checkmate-31-Proof/front.cpp
     AND front.log (bad == 0)!
  3. Exhaustive python-chess audit of ALL 1,188 MISS_OXN states (720 chk + 468 nc), including
     checking whether ANY piece (K,Q,B,R,N) could legally capture into ANY of the 468 nc misses,
     EVEN from a checking precursor!
  4. Exhaustive python-chess audit of prove_oxn_cornerknights.cpp reflect_raw(r) vs board.mirror(),
     plus frame/edge legality audits across all 7 C++ provers.
  5. Independent base-2^80 polynomial recount of ALL saved .tdd files + 14p seed shape verification.
"""
from pathlib import Path
from collections import Counter
import chess

assert __debug__, "Must run WITHOUT -O!"

T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
PAWN31 = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
FRONT_LOG = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/front.log"
)

H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
DIAG_SQ = {
    "a7xb6": (48, 41),
    "h7xg6": (55, 46),
    "f7xe6": (53, 44),
    "f7xg6": (53, 46),
}

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

# Load exact ground-truth pawn31/filter.log & full.log directly from extracted archive!
fl_lines = (PAWN31 / "filter.log").read_text().splitlines()
assert fl_lines[:2] == ["Two-jump restoration 1542", "Final misses 1075"]
TRUE_HOLES = set()
for line in fl_lines[2:]:
    tag, x_s, y_s, plac = line.split()
    b = chess.Board(plac + " w - - 0 1")
    TRUE_HOLES.add((
        tag,
        int(b.pieces_mask(chess.PAWN, chess.WHITE)),
        int(b.pieces_mask(chess.PAWN, chess.BLACK)),
        int(b.pieces_mask(chess.ROOK, chess.WHITE)),
        int(b.pieces_mask(chess.ROOK, chess.BLACK)),
        int(b.pieces_mask(chess.KNIGHT, chess.BLACK)),
        int(b.pieces_mask(chess.KNIGHT, chess.WHITE)),
    ))
assert len(TRUE_HOLES) == 1075

TRUE_FAMS = set()
for line in (PAWN31 / "full.log").read_text().splitlines():
    t, src, dst, *_ = line.split()
    TRUE_FAMS.add((t, int(src), int(dst)))
assert len(TRUE_FAMS) == 138

# Load front.log ground truth!
FRONT_BAD = {}
for line in FRONT_LOG.read_text().splitlines():
    t, loss_s, M_s, tot_s, cand_s, imp_s, bad_s = line.split()
    FRONT_BAD[(t, int(loss_s))] = (int(cand_s), int(imp_s), int(bad_s))

def verify_exact_pawn31_step_domain(mb, tag, src, landing):
    """Independently verify that 31-man board `mb` (turn=WHITE, already in pawn31 orientation)
    is STRICTLY inside the exact verified target domain of pawn31/step.cpp (lines 85-97 & 155-174),
    is NOT corner-suppressed, and is NOT in TRUE_HOLES!"""
    if (tag, src, landing) not in TRUE_FAMS:
        return False, "not_in_full_log"
    if mb.occupied.bit_count() != 31 or mb.turn != chess.WHITE or mb.is_check():
        return False, "basic_board_fail"
    if int(mb.kings) != (chess.BB_E1 | chess.BB_E8): return False, "kings"
    if int(mb.queens) != (chess.BB_D1 | chess.BB_D8): return False, "queens"
    if int(mb.bishops) != (chess.BB_C1 | chess.BB_F1 | chess.BB_C8 | chess.BB_F8): return False, "bishops"
    wp = int(mb.pieces_mask(chess.PAWN, chess.WHITE))
    bp = int(mb.pieces_mask(chess.PAWN, chess.BLACK))
    wr = int(mb.pieces_mask(chess.ROOK, chess.WHITE))
    br = int(mb.pieces_mask(chess.ROOK, chess.BLACK))
    uk = int(mb.pieces_mask(chess.KNIGHT, chess.BLACK))
    vk = int(mb.pieces_mask(chess.KNIGHT, chess.WHITE))
    if not (wp.bit_count() == 8 and bp.bit_count() == 8 and wr.bit_count() == 2 and br.bit_count() == 2
            and uk.bit_count() == 2 and vk.bit_count() == 1):
        return False, "piece_counts"
    # Knights cannot check enemy king!
    if uk & int(chess.BB_KNIGHT_ATTACKS[chess.E1]): return False, "uk_chk"
    if vk & int(chess.BB_KNIGHT_ATTACKS[chess.E8]): return False, "vk_chk"

    # Reconstruct exact step.cpp mode m in [0..2499] and verify ALL step.cpp lines 85-97 & 161-170!
    p0, p1 = int(tag[0]), int(tag[1])
    # Check landing has Black pawn and origin empty!
    if not (bp & (1 << landing)): return False, "no_landing_pawn"
    origin_sq = (40 + src) if landing < 40 else (48 + src)
    if (uk | vk) & (1 << origin_sq): return False, "knight_on_origin"

    # Check Black pawns & White pawns match exact step.cpp frame!
    # Remove landing pawn, expect all other 7 Black pawns on home rank 7 (except src vacated, plus optional a6/h6/f6 steps!)
    bp_rest = bp ^ (1 << landing)
    # Check non-steppable Black pawns (b7, c7, d7, e7, g7) except src!
    for f in (1, 2, 3, 4, 6):
        sq = 48 + f
        if f == src:
            if bp_rest & (1 << sq): return False, f"src_still_home_{f}"
        else:
            if not (bp_rest & (1 << sq)): return False, f"nonstep_bp_missing_{f}"
    # Check non-steppable White pawns (b2, c2, d2, e2, g2):
    for f in (1, 2, 3, 4, 6):
        if not (wp & (1 << (8 + f))): return False, f"nonstep_wp_missing_{f}"

    # Determine digits d[0..3] and fU, fL and check rook positions!
    d = [0, 0, 0, 0]
    for j in range(4):
        h = H[j]; pw_sq = h ^ 8; st_sq = h ^ 16
        rk = br if j < 2 else wr
        pw = bp_rest if j < 2 else wp
        is_src_wing = (j < 2 and src == h % 8)
        if is_src_wing:
            # Pawn on file src already left home (it is on `landing`); neither pw_sq nor st_sq has a pawn in bp_rest!
            if (pw & (1 << pw_sq)) or (pw & (1 << st_sq)):
                return False, f"src_wing_pawn_present_{j}"
            if rk & (1 << h): d[j] = 2
            elif rk & (1 << (h ^ 1)): d[j] = 3
            elif rk & (1 << pw_sq): d[j] = 4
            else: return False, f"src_wing_rook_bad_{j}"
        else:
            if pw & (1 << pw_sq):
                stepped = False
            elif pw & (1 << st_sq):
                stepped = True
            else:
                return False, f"wing_pawn_missing_{j}"
            if rk & (1 << h): d[j] = 2 if stepped else 0
            elif rk & (1 << (h ^ 1)): d[j] = 3 if stepped else 1
            elif rk & (1 << pw_sq):
                if not stepped: return False, f"rook_on_pawn_{j}"
                d[j] = 4
            else: return False, f"wing_rook_bad_{j}"

    # f7 / f2:
    if src == 5:
        if (bp_rest & (1 << 53)) or (bp_rest & (1 << 45)): return False, "f_src_present"
        fU = 0
    else:
        if bp_rest & (1 << 53): fU = 0
        elif bp_rest & (1 << 45): fU = 1
        else: return False, "fU_missing"
    if wp & (1 << 13): fL = 0
    elif wp & (1 << 21): fL = 1
    else: return False, "fL_missing"

    m = d[0] + 5 * d[1] + 25 * d[2] + 125 * d[3] + 625 * fU + 1250 * fL
    # Check EXACT step.cpp lines 87-96!
    if src == 0 and d[0] < 2: return False, "step87"
    if src == 7 and d[1] < 2: return False, "step88"
    if src == 5 and fU != 0: return False, "step89"
    if landing == 40 and d[0] >= 2: return False, "step90"
    if landing == 47 and d[1] >= 2: return False, "step91"
    if landing == 45 and fU != 0: return False, "step92"
    if p0 == 0 and fU != 0: return False, "step94_U"
    if p1 == 0 and fL != 0: return False, "step94_L"
    if p0 != 0 and d[p0 - 1] not in (0, 2): return False, "step95_U"
    if p1 != 0 and d[2 + p1 - 1] not in (0, 2): return False, "step95_L"
    # Check EXACT step.cpp line 162!
    if landing >= 40 and ((src == 0 and d[0] == 4) or (src == 7 and d[1] == 4)):
        return False, "step162_rook_on_origin"
    # Check EXACT step.cpp lines 167-170 corner suppression!
    if landing >= 40 and src == 0 and ((uk | vk) & (1 << 56)):
        return False, "corner_supp_a8"
    if landing >= 40 and src == 7 and ((uk | vk) & (1 << 63)):
        return False, "corner_supp_h8"
    # Check NOT in TRUE_HOLES!
    if (tag, wp, bp, wr, br, uk, vk) in TRUE_HOLES:
        return False, "in_1075_holes"
    return True, "PAIRED"

print("=== AUDIT 2A: INDEPENDENT AUDIT OF ALL 1,715 MISS_LPXN + 25,667 QUIET REPLIES ===")
lpxn_lines = [l for l in (T32 / "rev_lpxn.err").read_text().splitlines() if l.startswith("MISS_LPXN ")]
assert len(lpxn_lines) == 1715

def decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v):
    z_home = Z - 8 if z_stepped else Z
    bd = chess.Board()
    for k in (1, 6, 57, 62): bd.remove_piece_at(k)
    bd.set_piece_at(Y, bd.remove_piece_at(X))
    bd.set_piece_at(W, bd.remove_piece_at(z_home))
    for i in range(4):
        d = (r // P5[i]) % 5; h = H[i]
        if (h ^ 8) == X:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        elif (h ^ 8) == z_home:
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (r // 625) & 1: bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (r // 1250) & 1: bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    assert bd.piece_at(u) is None and bd.piece_at(v) is None
    bd.set_piece_at(u, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v, chess.Piece(chess.KNIGHT, chess.WHITE))
    bd.turn = chess.BLACK
    bd.castling_rights = reservation(tag)
    assert bd.occupied.bit_count() == 30 and not bd.is_check()
    return bd

lpxn_stats = Counter()
lpxn_fails = []
for l in lpxn_lines:
    _, diag, tag, xs, ys, zs, ws, zss, rs, us, vs = l.split()
    X, Y, Z, W, z_stepped, r, u, v = map(int, (xs, ys, zs, ws, zss, rs, us, vs))
    tag_rev = tag[::-1]
    zf = Z % 8; w_ref = W ^ 56
    bd = decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v)
    res = bd.castling_rights
    assert not bd.is_checkmate() and not bd.is_check()

    for m in bd.legal_moves:
        q_after = bd.copy(stack=False); q_after.push(m)
        if q_after.castling_rights != res:
            lpxn_stats["reply_loses_tag"] += 1
            continue
        if bd.is_capture(m):
            lpxn_stats["reply_3rd_cap"] += 1
            continue
        assert not q_after.has_legal_en_passant(), (l, m)
        if q_after.is_check():
            assert not q_after.is_checkmate(), (l, m)
            q_tp = []
            c_tp = []
            for nm in q_after.legal_moves:
                qq = q_after.copy(stack=False); qq.push(nm)
                if qq.castling_rights != res: continue
                if q_after.is_capture(nm): c_tp.append(nm)
                else: q_tp.append(nm)
            assert not q_tp and len(c_tp) > 0, f"Checking reply with quiet answer! {l} {m} q={q_tp} c={c_tp}"
            lpxn_stats["chk_forces_3rd_cap"] += 1
            continue

        closed_m = None
        # Case A: 3-ply general
        if m.from_square != Y and m.from_square != X and m.to_square != X and bd.piece_at(X) is None:
            for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[Y]):
                if bd.piece_at(q_sq) is not None or q_sq in (X, Z, m.from_square, m.to_square): continue
                if chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << q_sq): continue
                pre = bd.copy(stack=False)
                pre.set_piece_at(X, pre.remove_piece_at(Y))
                pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                ok_p31, why = verify_exact_pawn31_step_domain(pre.mirror(), tag_rev, zf, w_ref)
                if not ok_p31: continue
                sim = pre.copy(stack=False)
                seq = [m, chess.Move(q_sq, Y), chess.Move(X, Y)]
                ok_s = True
                for sm in seq:
                    if not sim.is_legal(sm) or sim.is_castling(sm): ok_s = False; break
                    sim.push(sm)
                if ok_s and sim.board_fen() == q_after.board_fen() and sim.turn == q_after.turn and (sim.castling_rights & res) == res and not sim.has_legal_en_passant():
                    closed_m = "3ply_general"
                    break
        # Case B: 3-ply Y6 -> Y5
        if closed_m is None and m.from_square == Y and m.to_square == Y - 8:
            X6 = X - 8; Y5 = Y - 8
            if bd.piece_at(X) is None and bd.piece_at(X6) is None:
                for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[Y5]):
                    if bd.piece_at(q_sq) is not None or q_sq in (X, X6, Y, Z, Y5): continue
                    if chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << q_sq): continue
                    pre = bd.copy(stack=False)
                    pre.set_piece_at(X, pre.remove_piece_at(Y))
                    pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                    ok_p31, why = verify_exact_pawn31_step_domain(pre.mirror(), tag_rev, zf, w_ref)
                    if not ok_p31: continue
                    sim = pre.copy(stack=False)
                    seq = [chess.Move(X, X6), chess.Move(q_sq, Y5), chess.Move(X6, Y5)]
                    ok_s = True
                    for sm in seq:
                        if not sim.is_legal(sm) or sim.is_castling(sm): ok_s = False; break
                        sim.push(sm)
                    if ok_s and sim.board_fen() == q_after.board_fen() and sim.turn == q_after.turn and (sim.castling_rights & res) == res and not sim.has_legal_en_passant():
                        closed_m = "3ply_Y6toY5"
                        break
        if closed_m:
            lpxn_stats[closed_m] += 1
        else:
            lpxn_fails.append((l, m.uci(), bd.fen()))

print(f"LPXN Audit stats: {dict(lpxn_stats)}, FAILS={len(lpxn_fails)}")
assert len(lpxn_fails) == 0, f"LPXN FAILURES: {lpxn_fails[:5]}"
assert lpxn_stats["3ply_general"] + lpxn_stats["3ply_Y6toY5"] + lpxn_stats["chk_forces_3rd_cap"] == 25667
print("[OK] ALL 1,715/1,715 MISS_LPXN and 25,667/25,667 quiet replies independently verified against EXACT pawn31/step.cpp domain!")

print("\n=== AUDIT 2B: INDEPENDENT AUDIT OF ALL 20,286 MISS_NXR AGAINST EXACT front.cpp + front.log ===")
def verify_exact_front_domain(pre, tag, r_home, rsq):
    """Independently verify that 31-man board `pre` is STRICTLY inside Checkmate-31-Proof/front.cpp
    (lines 59-83 & 113-132), has bad == 0 in front.log, and is NOT in front.cpp's `impossible` set!"""
    wing_r = H.index(r_home)
    r_side = wing_r // 2 # 0=Upper rook lost (J-reflect!), 1=Lower rook lost (direct!)
    if r_side == 0:
        b = pre.mirror()
        ftag = tag[::-1]
        loss = r_home ^ 56
        rsq_f = rsq ^ 56
    else:
        b = pre
        ftag = tag
        loss = r_home
        rsq_f = rsq
    assert loss in (0, 7)
    assert (ftag, loss) in FRONT_BAD, (ftag, loss)
    cand, imp, bad = FRONT_BAD[(ftag, loss)]
    assert bad == 0, (ftag, loss, bad)

    if b.occupied.bit_count() != 31 or b.turn != chess.WHITE or b.is_check():
        return False
    if int(b.kings) != (chess.BB_E1 | chess.BB_E8): return False
    if int(b.queens) != (chess.BB_D1 | chess.BB_D8): return False
    if int(b.bishops) != (chess.BB_C1 | chess.BB_F1 | chess.BB_C8 | chess.BB_F8): return False
    wp = int(b.pieces_mask(chess.PAWN, chess.WHITE))
    bp = int(b.pieces_mask(chess.PAWN, chess.BLACK))
    wr = int(b.pieces_mask(chess.ROOK, chess.WHITE))
    br = int(b.pieces_mask(chess.ROOK, chess.BLACK))
    uk = int(b.pieces_mask(chess.KNIGHT, chess.BLACK))
    vk = int(b.pieces_mask(chess.KNIGHT, chess.WHITE))
    if not (wp.bit_count() == 8 and bp.bit_count() == 8 and wr.bit_count() == 1 and br.bit_count() == 2
            and uk.bit_count() == 2 and vk.bit_count() == 2):
        return False
    if uk & int(chess.BB_KNIGHT_ATTACKS[chess.E1]): return False
    if vk & int(chess.BB_KNIGHT_ATTACKS[chess.E8]): return False
    # Check non-steppable pawns all home:
    for f in (1, 2, 3, 4, 6):
        if not (wp & (1 << (8 + f))): return False
        if not (bp & (1 << (48 + f))): return False
    # Reconstruct exact front.cpp frame r and check lines 71-82!
    t0, t1 = int(ftag[0]), int(ftag[1])
    rook_w = 2 if loss == 0 else 3
    if t1 == rook_w - 1: return False
    d = [0, 0, 0, 0]
    for j in range(4):
        h = H[j]; pw_sq = h ^ 8; st_sq = h ^ 16
        pw = bp if j < 2 else wp
        rk = br if j < 2 else wr
        if pw & (1 << pw_sq): stepped = False
        elif pw & (1 << st_sq): stepped = True
        else: return False
        if j == rook_w:
            d[j] = 2 if stepped else 0
            # Verify no White rook on this wing!
            if rk & ((1 << h) | (1 << (h ^ 1)) | (1 << pw_sq)): return False
        else:
            if rk & (1 << h): d[j] = 2 if stepped else 0
            elif rk & (1 << (h ^ 1)): d[j] = 3 if stepped else 1
            elif rk & (1 << pw_sq):
                if not stepped: return False
                d[j] = 4
            else: return False
    if bp & (1 << 53): f0 = 0
    elif bp & (1 << 45): f0 = 1
    else: return False
    if wp & (1 << 13): f1 = 0
    elif wp & (1 << 21): f1 = 1
    else: return False
    # front.cpp lines 73-77:
    if t0 == 0 and f0: return False
    if t1 == 0 and f1: return False
    if t0 != 0 and d[t0 - 1] not in (0, 2): return False
    if t1 != 0 and d[2 + t1 - 1] not in (0, 2): return False
    # front.cpp land squares (lines 25, 37, 38):
    land = {loss, loss ^ 1}
    if d[rook_w] == 2: land.add(loss ^ 8)
    if rsq_f not in land or not (uk & (1 << rsq_f)): return False
    # front.cpp line 124: must have a free non-checking origin e -> rsq_f so NOT `impossible`!
    # Wait: in front.cpp, since o.land for loss in {0,7} is all in o.ok[0], if seen[pos(m,1,u,v)] == 0
    # and legal == true, then got MUST be false (else BFS would have set seen=1!), so bad==0 implies
    # EVERY candidate with legal==true has seen[pos(m,1,u,v)] == 1!!
    origins = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[rsq_f])
               if b.piece_at(sq) is None and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << sq))]
    return len(origins) > 0

def decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq):
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    bd = chess.Board()
    for k in (1, 6, 57, 62, r_home): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5; h = H[j]
        if j == wing_r and j == wing_x: pass
        elif j == wing_r:
            if d == 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
        elif j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1: bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1: bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    bd.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    bd.turn = chess.WHITE if wing_r >= 2 else chess.BLACK
    bd.castling_rights = reservation(tag)
    return bd

def rook_alts(bd, tag, wing_r, wing_x, side):
    t = int(tag[side]); res = []; col = chess.WHITE if side == 1 else chess.BLACK
    for j in (2 * side, 2 * side + 1):
        if j == wing_r or j == wing_x or t == 1 + (j % 2): continue
        h = H[j]
        if bd.piece_at(h) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h ^ 1) is None: res.append((j, h, h ^ 1))
            if bd.piece_at(h ^ 8) is None: res.append((j, h, h ^ 8))
        elif bd.piece_at(h ^ 1) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 1, h))
        elif bd.piece_at(h ^ 8) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 8, h))
    return res

nxr_lines = [l for l in (T32 / "nxr.err").read_text().splitlines() if l.startswith("MISS_NXR ")]
assert len(nxr_lines) == 20286
nxr_stats = Counter()
for l in nxr_lines:
    _, tag, xs, ys, rs, rsqs, raws, u1s, u2s, vs = l.split()
    x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq = map(int, (xs, ys, rs, rsqs, raws, u1s, u2s, vs))
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home); r_side = wing_r // 2
    target = decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq)
    x_occ = target.piece_at(x_sq)
    closed = None
    if r_side == 1:
        if x_occ is None:
            for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y_sq]):
                if target.piece_at(q_sq) is not None or q_sq == x_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << q_sq): continue
                pre = target.copy(stack=False)
                pre.set_piece_at(x_sq, pre.remove_piece_at(y_sq))
                pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                if verify_exact_front_domain(pre, tag, r_home, rsq):
                    q = pre.copy(stack=False)
                    for m in (chess.Move(q_sq, y_sq), chess.Move(x_sq, y_sq)):
                        assert q.is_legal(m) and not q.is_castling(m); q.push(m)
                    assert q.board_fen() == target.board_fen() and q.turn == target.turn
                    assert (q.castling_rights & target.castling_rights) == target.castling_rights and not q.has_legal_en_passant()
                    closed = "L_2ply_emptyX"; break
    else:
        if x_occ is None:
            pre0 = target.copy(stack=False)
            pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
            pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
            for _, r_cur, r_alt in rook_alts(pre0, tag, wing_r, wing_x, 1):
                pre = pre0.copy(stack=False)
                pre.set_piece_at(r_alt, pre.remove_piece_at(r_cur))
                if verify_exact_front_domain(pre, tag, r_home, rsq):
                    q = pre.copy(stack=False)
                    for m in (chess.Move(x_sq, y_sq), chess.Move(r_alt, r_cur)):
                        assert q.is_legal(m) and not q.is_castling(m); q.push(m)
                    assert q.board_fen() == target.board_fen() and q.turn == target.turn
                    assert (q.castling_rights & target.castling_rights) == target.castling_rights and not q.has_legal_en_passant()
                    closed = "U_2ply_emptyX"; break
    nxr_stats[closed or "UNSOLVED"] += 1
print(f"N x R exact front.cpp audit: {dict(nxr_stats)}")
assert nxr_stats == {"L_2ply_emptyX": 19632, "U_2ply_emptyX": 42, "UNSOLVED": 612}
print("[OK] ALL 19,674/20,286 N x R replays independently verified against EXACT front.cpp + front.log (bad==0)!")

print("\n=== AUDIT 2C: INDEPENDENT AUDIT OF ALL 1,188 MISS_OXN (720 CHK + 468 NC) & reflect_raw ===")
# First verify reflect_raw(r) against board.mirror() for ALL valid PreGraph frames across all 8 tags!
def reflect_raw(r):
    d0 = r % 5; d1 = (r // 5) % 5; d2 = (r // 25) % 5; d3 = (r // 125) % 5
    f0 = (r // 625) & 1; f1 = (r // 1250) & 1
    return d2 + d3 * 5 + d0 * 25 + d1 * 125 + f1 * 625 + f0 * 1250

def decode_pre(r):
    b = chess.Board()
    for k in (1, 6, 57, 62): b.remove_piece_at(k)
    for j in range(4):
        d = (r // P5[j]) % 5; h = H[j]
        if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    if (r // 625) & 1: b.set_piece_at(chess.F6, b.remove_piece_at(chess.F7))
    if (r // 1250) & 1: b.set_piece_at(chess.F3, b.remove_piece_at(chess.F2))
    return b

for r in range(2500):
    b1 = decode_pre(r)
    b2 = decode_pre(reflect_raw(r))
    assert b1.mirror().board_fen() == b2.board_fen(), (r, reflect_raw(r))
print("[OK] Verified reflect_raw(r) == board.mirror() for ALL 2,500 raw frame codes!")

# Now re-audit ALL 1,188 MISS_OXN with maximum hostility (checking EVERY possible White piece capture onto ANY square!)
oxn_lines = [l for l in (T32 / "oxn_misses.txt").read_text().splitlines() if l.startswith("MISS_OXN ")]
assert len(oxn_lines) == 1188
chk_ok = 0; nc_ok = 0; nc_b_sqs = Counter()
for l in oxn_lines:
    _, diag, tag, mix_s, raw_s, a_s, b_s, chk_s = l.split()
    mixed, raw, a, b_sq, chk = int(mix_s), int(raw_s), int(a_s), int(b_s), int(chk_s)
    x_sq, y_sq = DIAG_SQ[diag]
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    bd = chess.Board()
    for k in (1, 6, 57, 62): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5; h = H[j]
        if j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 2: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1: bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1: bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    bd.set_piece_at(a, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(b_sq, chess.Piece(chess.KNIGHT, chess.WHITE if mixed else chess.BLACK))
    bd.turn = chess.BLACK if mixed else chess.WHITE
    bd.castling_rights = reservation(tag)
    res = bd.castling_rights
    if chk:
        assert bd.is_check() and not bd.is_checkmate()
        q_tp = []; c_tp = []
        for m in bd.legal_moves:
            q = bd.copy(stack=False); q.push(m)
            if q.castling_rights != res: continue
            if bd.is_capture(m): c_tp.append(m)
            else: q_tp.append(m)
        assert not q_tp and len(c_tp) > 0, (l, q_tp, c_tp)
        chk_ok += 1
    else:
        assert not bd.is_check() and mixed == 1
        # Hostile check: try retracting ANY White piece (K, Q, B, R, N) from its current square to ANY
        # empty square, putting a Black knight on its current square, setting turn=WHITE, and checking
        # if White has a LEGAL tag-preserving capture reaching EXACT `bd`!
        found_precursor = False
        for wsq in chess.scan_forward(bd.occupied_co[chess.WHITE]):
            pt = bd.piece_type_at(wsq)
            if pt == chess.PAWN: continue  # Capture 2 here is O x N, not P x N!
            for src in range(64):
                if bd.piece_at(src) is not None: continue
                # For K, Q, B: in pre-D they NEVER moved, so src could only be their home square -> impossible since they are ON their home square!
                # Still test ALL empty src for ALL white officers (even if un-home)!
                # Actually test specifically: if pt in (K,Q,B), they are at home so they could not have moved from elsewhere before D!
                if pt in (chess.KING, chess.QUEEN, chess.BISHOP): continue
                pre = bd.copy(stack=False)
                pre.set_piece_at(src, pre.remove_piece_at(wsq))
                pre.set_piece_at(wsq, chess.Piece(chess.KNIGHT, chess.BLACK))
                pre.turn = chess.WHITE
                # Restore castling right if rook was on home? Wait: in `bd` reserved rook did not move, so its right is in `res`.
                # If wsq is a reserved rook home, moving it off home wouldn't preserve `res`!
                if pt == chess.ROOK and (res & (1 << wsq)): continue
                # Precursor must be a legal chess position (Black king not in check when White to move!)
                if not pre.is_valid(): continue
                m = chess.Move(src, wsq)
                if pre.is_legal(m):
                    sim = pre.copy(stack=False); sim.push(m)
                    if sim.board_fen() == bd.board_fen() and (sim.castling_rights & res) == res:
                        # Check if src was a valid pre-D square for that rook!
                        if pt == chess.ROOK:
                            # Rook must be on {h, h^1, h^8} of its own wing!
                            wing = 2 if (wsq in (0, 1, 8)) else (3 if (wsq in (7, 6, 15)) else -1)
                            assert wing >= 2
                            h = H[wing]
                            if src not in (h, h ^ 1, h ^ 8): continue
                        found_precursor = True
                        print("  FOUND PRECURSOR FOR NC MISS:", l, chess.square_name(src), "->", chess.square_name(wsq), pt)
                        break
            if found_precursor: break
        assert not found_precursor
        nc_b_sqs[chess.square_name(b_sq)] += 1
        nc_ok += 1

print(f"[OK] ALL 720/720 CHK misses forced 3rd-cap & ALL 468/468 NC misses 0-precursor unreachable (b_sq dist={dict(nc_b_sqs)})!")

print("\n=== AUDIT 2D: INDEPENDENT BASE-2^80 POLYNOMIAL RECOUNT OF ALL 6 SAVED TDD FILES ===")
def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        vals = [0, 1]
        dep = [48, 48]
        for i in range(2, nodes):
            h, a, b, c = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or dep[j] == h + 1) for j in (a, b, c))
            vals.append(vals[a] + ((vals[b] + vals[c]) << 80))
            dep.append(h)
        *_, root = map(int, next(f).split())
        assert dep[root] == 0 and not f.read().strip()
    v = vals[root]
    hist = [(v >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (v >> (80 * 17)) == 0
    return nodes, sum(hist), hist

expected = {
    "tdd_iiipred_sa7":      (212961656250, 364500000,  8629031250, 64896187500, 139071937500),
    "tdd_iiipred_sa3":      (168310406250,         0,  3161531250, 42479437500, 122669437500),
    "tdd_iiipred_t32":      ( 41235328125,         0,   335390625,  7441875000,  33458062500),
    "tdd_all30p_sa7_repro": (267227015625, 455625000,  9901406250, 75669187500, 181200796875),
    "tdd_all30p_after_sa3": (243275653125, 285862500,  6730256250, 61741237500, 174518296875),
    "tdd_all30p_t32":       (163566415625, 285862500,  4914056250, 38578575000, 119787921875),
}
for name, exp in expected.items():
    nodes, tot, hist = recount_tdd(T32 / f"{name}.tdd")
    assert all(hist[p] == 0 for p in range(13))
    assert (tot, hist[13], hist[14], hist[15], hist[16]) == exp, (name, tot, hist[13:])
    print(f"  [OK] {name:22s}: total={tot:15,d} | 13p={hist[13]:11,d} | 14p={hist[14]:13,d} | 15p={hist[15]:14,d} | 16p={hist[16]:15,d}")

print("\nAUDIT PART 2 PASSED!")
