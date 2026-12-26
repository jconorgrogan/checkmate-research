#!/usr/bin/env python3
"""
P2-04 Independent Clean-Room Python Verification (python-chess).
Verifies every headline discovery of P2-04 independently of clean_chess.hpp:
  1. Both KQkq checkmate vampires (M_KQkq_30 & WM_KQkq_30) + V_board+stm rook-3-cycle pairing games.
  2. All 5 KQkq leak families (L1, MechF x5, L2, L4, X6a x2) + 2 world's-first 15p KQkq vampires (Bxh3, Bxa3).
  3. Concrete V7 1-ply ghost bug samples (Fam3 bn=0 & Fam5 D0_bn0): >=1 1-ply C_ext pred yet 0 reachability!
  4. Unique mod-2 V_FEN fixed-point pair in X3a_e7e6_bn2 (bn={f2,h2}, wn={e4,g4}, 4+3=7 phantom-EP!).
"""
import chess
from collections import deque

assert __debug__, "Must run Python without -O so assertions are active!"

W_INNER = [chess.B2, chess.C2, chess.D2, chess.E2, chess.G2]
B_INNER = [chess.B7, chess.C7, chess.D7, chess.E7, chess.G7]
W_A = [(chess.A2, 0), (chess.A3, 0), (chess.B3, 1), (chess.C4, 2)]
W_F = [(chess.F2, 0), (chess.F3, 0), (chess.E3, 1), (chess.G3, 1), (chess.D4, 2)]
W_H = [(chess.H2, 0), (chess.H3, 0), (chess.G3, 1), (chess.F4, 2)]

W_OUTER_MAP = {}
B_OUTER_MAP = {}
for a, ca in W_A:
    for f, cf in W_F:
        for h, ch in W_H:
            if ca + cf + ch <= 2 and len({a, f, h}) == 3:
                W_OUTER_MAP[frozenset([a, f, h])] = (a, f, h, ca + cf + ch)
                ba, bf, bh = a ^ 56, f ^ 56, h ^ 56
                B_OUTER_MAP[frozenset([ba, bf, bh])] = (ba, bf, bh, ca + cf + ch)

def is_light(sq): return ((chess.square_file(sq) + chess.square_rank(sq)) & 1) == 1

def cext_r1_info(b: chess.Board):
    """If b is in Reg-I C_ext|_{KQkq}, return (phi, r1_tuple); else None."""
    if b.castling_rights != chess.BB_CORNERS or b.ep_square is not None:
        return None
    if b.king(chess.WHITE) != chess.E1 or b.king(chess.BLACK) != chess.E8:
        return None
    if set(b.pieces(chess.ROOK, chess.WHITE)) != {chess.A1, chess.H1}: return None
    if set(b.pieces(chess.ROOK, chess.BLACK)) != {chess.A8, chess.H8}: return None
    wb = set(b.pieces(chess.BISHOP, chess.WHITE))
    bb = set(b.pieces(chess.BISHOP, chess.BLACK))
    if chess.C1 not in wb or not wb.issubset({chess.C1, chess.F1}): return None
    if chess.C8 not in bb or not bb.issubset({chess.C8, chess.F8}): return None
    wq = set(b.pieces(chess.QUEEN, chess.WHITE))
    bq = set(b.pieces(chess.QUEEN, chess.BLACK))
    if not wq.issubset({chess.D1}) or not bq.issubset({chess.D8}): return None
    wp = set(b.pieces(chess.PAWN, chess.WHITE))
    bp = set(b.pieces(chess.PAWN, chess.BLACK))
    if not set(W_INNER).issubset(wp) or not set(B_INNER).issubset(bp): return None
    wo = frozenset(wp - set(W_INNER))
    bo = frozenset(bp - set(B_INNER))
    if wo not in W_OUTER_MAP or bo not in B_OUTER_MAP: return None
    wa, wf, wh, wc = W_OUTER_MAP[wo]
    ba, bf, bh, bc = B_OUTER_MAP[bo]
    wn = frozenset(b.pieces(chess.KNIGHT, chess.WHITE))
    bn = frozenset(b.pieces(chess.KNIGHT, chess.BLACK))
    if wc != 2 - len(bn) or bc != 2 - len(wn): return None
    # Check opponent king not in check
    if b.is_attacked_by(b.turn, b.king(not b.turn)): return None
    p = ((chess.square_rank(wa) - 1) ^ (chess.square_rank(wf) - 1) ^ (chess.square_rank(wh) - 1)) & 1
    p ^= ((6 - chess.square_rank(ba)) ^ (6 - chess.square_rank(bf)) ^ (6 - chess.square_rank(bh))) & 1
    if wa == chess.B3: p ^= 1
    if bf in (chess.E6, chess.G6): p ^= 1
    if bh == chess.G6: p ^= 1
    p ^= (sum(1 for s in (wn | bn) if is_light(s)) & 1)
    if b.turn == chess.BLACK: p ^= 1
    return (p, (wa, wf, wh, ba, bf, bh, chess.D1 in wq, chess.F1 in wb, chess.D8 in bq, chess.F8 in bb, wn, bn, b.turn))

def is_r1_rich(b: chess.Board):
    """Sufficient richness test in C_ext|_{KQkq}: both kings check-free & each side has >=1 non-g1/g8-trapped reversible knight move."""
    if b.is_check(): return False
    opp_k = b.king(not b.turn)
    if b.is_attacked_by(b.turn, opp_k): return False
    occ = b.occupied
    w_chk = chess.BB_KNIGHT_ATTACKS[chess.E8]
    b_chk = chess.BB_KNIGHT_ATTACKS[chess.E1]
    wp = b.pieces(chess.PAWN, chess.WHITE)
    bp = b.pieces(chess.PAWN, chess.BLACK)
    # Exclude trapped corner g1 (if f3&h3) and g8 (if h6) for W, mirror for B
    tw = (chess.BB_G1 if (chess.F3 in wp and chess.H3 in wp) else 0) | (chess.BB_G8 if chess.H6 in bp else 0)
    tb = (chess.BB_G8 if (chess.F6 in bp and chess.H6 in bp) else 0) | (chess.BB_G1 if chess.H3 in wp else 0)
    wok = False
    for sq in b.pieces(chess.KNIGHT, chess.WHITE):
        if (1 << sq) & (w_chk | tw): continue
        if chess.BB_KNIGHT_ATTACKS[sq] & ~occ & ~w_chk & ~tw:
            wok = True; break
    bok = False
    for sq in b.pieces(chess.KNIGHT, chess.BLACK):
        if (1 << sq) & (b_chk | tb): continue
        if chess.BB_KNIGHT_ATTACKS[sq] & ~occ & ~b_chk & ~tb:
            bok = True; break
    return wok and bok

def cext_r1_preds(b: chess.Board):
    """Exact retrograde predecessors staying inside Reg-I C_ext|_{KQkq}."""
    out = []
    prev_c = not b.turn
    vic_c = b.turn
    info = cext_r1_info(b)
    assert info is not None
    _, (wa, wf, wh, ba, bf, bh, qd1, bf1, qd8, bf8, wn, bn, _) = info
    # Check if prev_c's move gave check
    checkers = list(b.checkers())
    if len(checkers) >= 2: return out
    if len(checkers) == 1:
        q = checkers[0]
        assert b.piece_type_at(q) == chess.KNIGHT
        for src in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[q] & ~b.occupied):
            pb = b.copy(stack=False); pb.turn = prev_c; pb.ep_square = None
            pb.remove_piece_at(q); pb.set_piece_at(src, chess.Piece(chess.KNIGHT, prev_c))
            if not pb.is_attacked_by(prev_c, pb.king(vic_c)): out.append(pb)
        return out
    opp_k = b.king(vic_c)
    opp_chk = chess.BB_KNIGHT_ATTACKS[opp_k]
    # Knight quiet & slider-cap unmoves
    for q in (wn if prev_c == chess.WHITE else bn):
        for src in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[q] & ~b.occupied & ~opp_chk):
            pb = b.copy(stack=False); pb.turn = prev_c; pb.ep_square = None
            pb.remove_piece_at(q); pb.set_piece_at(src, chess.Piece(chess.KNIGHT, prev_c))
            out.append(pb)
            if prev_c == chess.WHITE and ((q == chess.D8 and not qd8) or (q == chess.F8 and not bf8)):
                pb2 = pb.copy(stack=False)
                pb2.set_piece_at(q, chess.Piece(chess.QUEEN if q == chess.D8 else chess.BISHOP, chess.BLACK))
                out.append(pb2)
            if prev_c == chess.BLACK and ((q == chess.D1 and not qd1) or (q == chess.F1 and not bf1)):
                pb2 = pb.copy(stack=False)
                pb2.set_piece_at(q, chess.Piece(chess.QUEEN if q == chess.D1 else chess.BISHOP, chess.WHITE))
                out.append(pb2)
    # Outer pawn unmoves
    if prev_c == chess.WHITE:
        for dst, src, is_cap in [
            (chess.A3, chess.A2, False), (chess.F3, chess.F2, False), (chess.H3, chess.H2, False),
            (chess.B3, chess.A2, True),  (chess.C4, chess.B3, True),
            (chess.E3, chess.F2, True),  (chess.G3, chess.F2, True),  (chess.D4, chess.E3, True),
            (chess.G3, chess.H2, True),  (chess.F4, chess.G3, True),
        ]:
            if dst in (wa, wf, wh) and b.piece_at(src) is None:
                # ensure right pawn (e.g. G3 could be wf or wh)
                if (dst == chess.B3 and wa != chess.B3) or (dst == chess.C4 and wa != chess.C4): continue
                if (dst == chess.E3 and wf != chess.E3) or (dst == chess.D4 and wf != chess.D4): continue
                if (dst == chess.G3 and src == chess.F2 and wf != chess.G3): continue
                if (dst == chess.G3 and src == chess.H2 and wh != chess.G3): continue
                if (dst == chess.F4 and wh != chess.F4): continue
                pb = b.copy(stack=False); pb.turn = chess.WHITE; pb.ep_square = None
                pb.remove_piece_at(dst); pb.set_piece_at(src, chess.Piece(chess.PAWN, chess.WHITE))
                if is_cap: pb.set_piece_at(dst, chess.Piece(chess.KNIGHT, chess.BLACK))
                if not pb.is_attacked_by(chess.WHITE, chess.E8): out.append(pb)
    else:
        for dst, src, is_cap in [
            (chess.A6, chess.A7, False), (chess.F6, chess.F7, False), (chess.H6, chess.H7, False),
            (chess.B6, chess.A7, True),  (chess.C5, chess.B6, True),
            (chess.E6, chess.F7, True),  (chess.G6, chess.F7, True),  (chess.D5, chess.E6, True),
            (chess.G6, chess.H7, True),  (chess.F5, chess.G6, True),
        ]:
            if dst in (ba, bf, bh) and b.piece_at(src) is None:
                if (dst == chess.B6 and ba != chess.B6) or (dst == chess.C5 and ba != chess.C5): continue
                if (dst == chess.E6 and bf != chess.E6) or (dst == chess.D5 and bf != chess.D5): continue
                if (dst == chess.G6 and src == chess.F7 and bf != chess.G6): continue
                if (dst == chess.G6 and src == chess.H7 and bh != chess.G6): continue
                if (dst == chess.F5 and bh != chess.F5): continue
                pb = b.copy(stack=False); pb.turn = chess.BLACK; pb.ep_square = None
                pb.remove_piece_at(dst); pb.set_piece_at(src, chess.Piece(chess.PAWN, chess.BLACK))
                if is_cap: pb.set_piece_at(dst, chess.Piece(chess.KNIGHT, chess.WHITE))
                if not pb.is_attacked_by(chess.BLACK, chess.E1): out.append(pb)
    return out

S0_KEY = chess.Board()._transposition_key()
def is_cext_r1_reachable(b: chess.Board):
    """Exact backward BFS inside Reg-I C_ext|_{KQkq} from b (or mirror(b) if phi==1)."""
    info = cext_r1_info(b)
    if info is None: return False
    start = b if info[0] == 0 else b.mirror()
    if start._transposition_key() == S0_KEY or is_r1_rich(start): return True
    seen = {start._transposition_key()}
    q = deque([start])
    while q:
        cur = q.popleft()
        for u in cext_r1_preds(cur):
            k = u._transposition_key()
            if k == S0_KEY or is_r1_rich(u): return True
            if k not in seen:
                seen.add(k); q.append(u)
    return False

def min_emd(pawns_bb):
    cnt = [bin(pawns_bb & (0x0101010101010101 << f)).count("1") for f in range(8)]
    n = sum(cnt)
    if n == 8:
        pref = emd = 0
        for f in range(7): pref += cnt[f] - 1; emd += abs(pref)
        return emd
    if n == 7:
        best = 99
        for miss in range(8):
            pref = emd = 0
            for f in range(7): pref += cnt[f] + (1 if f == miss else 0) - 1; emd += abs(pref)
            best = min(best, emd)
        return best
    return 0

def is_feasible(b: chess.Board):
    wt = bin(b.occupied_co[chess.WHITE]).count("1")
    bt = bin(b.occupied_co[chess.BLACK]).count("1")
    wp = b.pawns & b.occupied_co[chess.WHITE]
    bp = b.pawns & b.occupied_co[chess.BLACK]
    nwp, nbp = bin(wp).count("1"), bin(bp).count("1")
    if wt > 16 or bt > 16 or nwp > 8 or nbp > 8: return False
    dbw = dbb = 0
    wb, wq = b.bishops & b.occupied_co[chess.WHITE], b.queens & b.occupied_co[chess.WHITE]
    bb, bq = b.bishops & b.occupied_co[chess.BLACK], b.queens & b.occupied_co[chess.BLACK]
    if (wp & (chess.BB_B2 | chess.BB_D2)) == (chess.BB_B2 | chess.BB_D2):
        if (wb & chess.BB_DARK_SQUARES) & ~chess.BB_C1: return False
        if not (wb & chess.BB_C1): dbw += 1
    if (wp & (chess.BB_E2 | chess.BB_G2)) == (chess.BB_E2 | chess.BB_G2):
        if (wb & chess.BB_LIGHT_SQUARES) & ~chess.BB_F1: return False
        if not (wb & chess.BB_F1): dbw += 1
    if (wp & (chess.BB_B2 | chess.BB_C2 | chess.BB_D2 | chess.BB_E2)) == (chess.BB_B2 | chess.BB_C2 | chess.BB_D2 | chess.BB_E2) and (wb & chess.BB_C1):
        if wq & ~chess.BB_D1: return False
        if not (wq & chess.BB_D1): dbw += 1
    if (bp & (chess.BB_B7 | chess.BB_D7)) == (chess.BB_B7 | chess.BB_D7):
        if (bb & chess.BB_LIGHT_SQUARES) & ~chess.BB_C8: return False
        if not (bb & chess.BB_C8): dbb += 1
    if (bp & (chess.BB_E7 | chess.BB_G7)) == (chess.BB_E7 | chess.BB_G7):
        if (bb & chess.BB_DARK_SQUARES) & ~chess.BB_F8: return False
        if not (bb & chess.BB_F8): dbb += 1
    if (bp & (chess.BB_B7 | chess.BB_C7 | chess.BB_D7 | chess.BB_E7)) == (chess.BB_B7 | chess.BB_C7 | chess.BB_D7 | chess.BB_E7) and (bb & chess.BB_C8):
        if bq & ~chess.BB_D8: return False
        if not (bq & chess.BB_D8): dbb += 1
    # 7p file isolation when opponent has 16 pieces
    uw = ub = 0
    if bt == 16 and nwp == 7 and nbp == 8:
        fc = [bin(wp & (0x0101010101010101 << f)).count("1") for f in range(8)]
        if fc.count(0) == 1 and fc.count(1) == 7:
            fm = fc.index(0)
            if bp & (1 << chess.square(fm, 6)):
                off = [chess.square_file(s) for s in chess.SquareSet(bp & ~chess.BB_RANK_7)]
                if all(1 + abs(fq - fm) > (16 - wt) for fq in off): uw = 1
    if wt == 16 and nbp == 7 and nwp == 8:
        fc = [bin(bp & (0x0101010101010101 << f)).count("1") for f in range(8)]
        if fc.count(0) == 1 and fc.count(1) == 7:
            fm = fc.index(0)
            if wp & (1 << chess.square(fm, 1)):
                off = [chess.square_file(s) for s in chess.SquareSet(wp & ~chess.BB_RANK_2)]
                if all(1 + abs(fq - fm) > (16 - bt) for fq in off): ub = 1
    if min_emd(bp) > (16 - wt) - (dbw if nbp == 8 else 0) - uw: return False
    if min_emd(wp) > (16 - bt) - (dbb if nwp == 8 else 0) - ub: return False
    return True

def retro_preds_py(b: chess.Board):
    """Sound python-chess retrograde predecessor generator for KQkq (15p & 16p)."""
    out = []
    prev_c = not b.turn
    vic_c = b.turn
    vic_tot = bin(b.occupied_co[vic_c]).count("1")
    miss = []
    if vic_tot < 16:
        vm_p = len(b.pieces(chess.PAWN, vic_c)) < 8
        if vm_p: miss.append(chess.PAWN)
        if vm_p or len(b.pieces(chess.KNIGHT, vic_c)) < 2: miss.append(chess.KNIGHT)
        if vm_p or len(b.pieces(chess.BISHOP, vic_c)) < 2: miss.append(chess.BISHOP)
        if vm_p or len(b.pieces(chess.QUEEN, vic_c)) < 1: miss.append(chess.QUEEN)
        if vm_p: miss.append(chess.ROOK)
    home_kr = {chess.A1, chess.E1, chess.H1} if prev_c == chess.WHITE else {chess.A8, chess.E8, chess.H8}

    def try_p(src, dst, pt, cap_pt):
        if cap_pt == chess.PAWN and chess.square_rank(dst) in (0, 7): return
        pb = b.copy(stack=False); pb.turn = prev_c; pb.ep_square = None
        pb.remove_piece_at(dst); pb.set_piece_at(src, chess.Piece(pt, prev_c))
        if cap_pt is not None: pb.set_piece_at(dst, chess.Piece(cap_pt, vic_c))
        if not is_feasible(pb) or pb.is_attacked_by(prev_c, pb.king(vic_c)): return
        mv = chess.Move(src, dst)
        if mv not in pb.legal_moves: return
        tb = pb.copy(stack=False); tb.push(mv)
        if tb.has_legal_en_passant(): return
        out.append(pb)

    for dst in chess.SquareSet(b.occupied_co[prev_c]):
        if dst in home_kr: continue
        pt = b.piece_type_at(dst)
        f, r = chess.square_file(dst), chess.square_rank(dst)
        if pt == chess.PAWN:
            step = -1 if prev_c == chess.WHITE else 1
            hr = 1 if prev_c == chess.WHITE else 6
            sr = r + step
            if 1 <= sr <= 6:
                s1 = chess.square(f, sr)
                if b.piece_at(s1) is None:
                    try_p(s1, dst, chess.PAWN, None)
                    if (prev_c == chess.WHITE and r == 3) or (prev_c == chess.BLACK and r == 4):
                        s2 = chess.square(f, hr)
                        if b.piece_at(s2) is None: try_p(s2, dst, chess.PAWN, None)
                if miss:
                    for df in (-1, 1):
                        if 0 <= f + df <= 7:
                            sc = chess.square(f + df, sr)
                            if b.piece_at(sc) is None:
                                for cp in miss: try_p(sc, dst, chess.PAWN, cp)
        else:
            # Generate attack rays on empty squares by placing temporary piece on empty-dst board?
            # Even simpler: b.attacks(dst) gives all squares attacked by piece at dst!
            for src in chess.SquareSet(b.attacks_mask(dst) & ~b.occupied):
                try_p(src, dst, pt, None)
                for cp in miss: try_p(src, dst, pt, cp)
    return out

def verify_vampire_py(name, ucis, expect_mate=False, cap=25000):
    b = chess.Board()
    for u in ucis:
        mv = chess.Move.from_uci(u)
        assert mv in b.legal_moves, f"Illegal move {u} in {name}"
        b.push(mv)
    assert b.castling_rights == chess.BB_CORNERS, f"Lost KQkq in {name}"
    assert b.is_checkmate() == expect_mate, f"Mate mismatch in {name}: {b.is_checkmate()} vs {expect_mate}"
    norm = b.copy(stack=False); norm.ep_square = None
    seen = {norm._transposition_key()}
    q = deque([norm])
    phi0 = phi1 = goe = 0
    while q:
        cur = q.popleft()
        for pb in retro_preds_py(cur):
            info = cext_r1_info(pb)
            if info is not None:
                if not is_cext_r1_reachable(pb):
                    goe += 1; continue
                if info[0] == 0: phi0 += 1
                else: phi1 += 1
                continue
            k = pb._transposition_key()
            if k not in seen:
                assert len(seen) < cap, f"Hit cap on {name}"
                seen.add(k); q.append(pb)
    assert phi0 >= 1 and phi1 == 0, f"FAILED {name}: phi0={phi0}, phi1={phi1}"
    print(f"  [PYTHON-CHESS CERTIFIED] {name:30s} | plies={len(ucis):2d} mate={int(b.is_checkmate())} | vis={len(seen):4d} phi0={phi0} phi1={phi1} goe={goe}")
    return b

def play_py(ucis):
    b = chess.Board()
    for u in ucis:
        mv = chess.Move.from_uci(u)
        assert mv in b.legal_moves, f"Illegal {u} at {b.fen()}"
        b.push(mv)
    return b

print("=== P2-04 INDEPENDENT PYTHON-CHESS CLEAN-ROOM VERIFICATION ===")
print(f"python-chess version: {chess.__version__}\n")

print("--- 1. CHECKMATE VAMPIRES & V_board+stm ROOK-3-CYCLE PAIRING ---")
m_blk = verify_vampire_py("M_KQkq_30 (Black Qg3#)", [
    "b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","b8c6","f3e5","c6a7",
    "e5c4","e4c3","c4a5","c3b5","a5c6","d7c6","f2f3","d8d6","h2h3","d6g3"
], expect_mate=True)
tau_m_blk = play_py([
    "g1f3","b8a6","f3e5","a6c5","e5d3","c5b3","a2b3","g8f6",
    "a1a2","f6e4","a2a3","e4f6","a3a1","f6e4","b1c3","e4f6",
    "c3a2","f6e4","d3b4","e4c3","d2c3","f7f6","d1d3","h7h6","d3g6"
])
assert tau_m_blk.mirror().board_fen() == m_blk.board_fen() and tau_m_blk.mirror().turn == m_blk.turn
assert tau_m_blk.is_checkmate() and tau_m_blk.castling_rights == (chess.BB_H1 | chess.BB_A8 | chess.BB_H8)
print(f"  [VERIFIED] M_KQkq_30 V_board+stm twin in Kkq (25 plies): {tau_m_blk.fen()}")

m_wht = verify_vampire_py("WM_KQkq_30 (White Qg6#)", [
    "g1f3","g8h6","f3e5","h6f5","e5d3","b8a6","b1c3","a6c5",
    "h2h3","c5b3","a2b3","f5d4","c3a2","d4b5","d3b4","b5c3",
    "d2c3","f7f6","d1d3","h7h6","d3g6"
], expect_mate=True)
tau_m_wht = play_py([
    "b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","a8a7",
    "f3g1","a7a6","g1f3","a6a8","f3g1","h7h6","g1f3","b8c6",
    "f3g1","c6a7","g1f3","e4c3","f3e5","c3b5","e5c4","b5d6",
    "c4a5","d6b5","a5c6","d7c6","f2f3","d8d6","h2h3","d6g3"
])
assert tau_m_wht.mirror().board_fen() == m_wht.board_fen() and tau_m_wht.mirror().turn == m_wht.turn
assert tau_m_wht.is_checkmate() and tau_m_wht.castling_rights == (chess.BB_A1 | chess.BB_H1 | chess.BB_H8)
print(f"  [VERIFIED] WM_KQkq_30 V_board+stm twin in KQk (32 plies): {tau_m_wht.fen()}")

print("\n--- 2. ALL 5 KQkq LEAK FAMILIES & 15-PAWN VAMPIRES ---")
verify_vampire_py("L1_KQkq (Reg-I X5b a3-a4)", ["b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","e4c3","f3h4","b8c6","h4g6","h7g6","a2a3","c3a2","a3a4"])
verify_vampire_py("MechF_v_kqkq_alive", ["b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","b8c6","f3e5","c6a7","e5c4","e4c3","c4a5","c3b5","a5c6","d7c6"])
verify_vampire_py("MechF_Kingside_h7xg6+e7xf6", ["g1f3","g8f6","f3e5","b8c6","e5g6","h7g6","b1c3","f6h7","c3e4","c6d4","e4c5","d4e6","c5e4","e6g5","e4f6","e7f6"])
verify_vampire_py("MechF_b7xc6", ["b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","b8c6","f3e5","c6a7","e5c4","e4c3","c4a5","c3b5","a5c6","b7c6"])
verify_vampire_py("MechF_g7xf6", ["g1f3","g8f6","f3e5","b8c6","e5g6","h7g6","b1c3","f6h7","c3e4","c6d4","e4c5","d4e6","c5e4","e6g5","e4f6","g7f6"])
verify_vampire_py("MechF_Center_12p", ["g1f3","g8h6","f3g5","b8c6","g5e6","f7e6","b1c3","h6f7","c3b5","c6e5","b5d6","c7d6"])
verify_vampire_py("L2_KQkq (Alive-slider X3a)", ["b1c3","g8f6","c3e4","f6h5","g1f3","h5g3","h2g3","b8c6","a2a3","c6d4","e4c3","d4b5","c3a2","b5c3","f3h2","c3b1","c2c3"])
verify_vampire_py("L4_KQkq (X10a_NOCHK)", ["b1c3","g8f6","c3d5","f6h5","g1f3","h5f4","f3e5","f4h3","e5f3","h3g1","h2h3","b8c6","f3h2","c6b4","d5b4"])
verify_vampire_py("X6a_KQkq_a_wing (PKC)", ["g1f3","g8f6","b1c3","f6h5","a2a3","h5f4","c3b1","f4h3","b1c3","h3g1","h2h3","b8c6","f3h2","c6b4","a3b4"])
verify_vampire_py("X6a_KQkq_f_wing (PKC)", ["g1f3","g8f6","f3e5","f6h5","e5g4","h5f4","f2f3","f4h3","b1a3","h3g1","h2h3","b8a6","g4h2","a6c5","a3b1","c5e4","f3e4"])
verify_vampire_py("15p_MechF_Bxh3 (29 pieces!)", ["b1a3","g8f6","a3c4","f6e4","c4b6","a7b6","g1f3","b8c6","f3e5","c6a7","e5c4","e4c3","c4a5","c3b5","a5c6","d7c6","h2h3","c8h3"])
verify_vampire_py("15p_Kingside_Bxa3 (29 pieces!)", ["g1f3","g8f6","f3e5","b8c6","e5g6","h7g6","b1c3","f6h7","c3e4","c6d4","e4c5","d4e6","c5e4","e6g5","e4f6","e7f6","a2a3","f8a3"])

print("\n--- 3. V7 1-PLY GHOST BUG VERIFICATION IN KQkq ---")
for label, fen in [
    ("Fam3_X3a_c7c6_bn0_pred_u", "r1b1kb1r/pppppppp/8/8/5P2/6N1/PPPPPPP1/RNBQKB1R b KQkq - 0 1"),
    ("Fam5_D0_bn0_pred_u",       "r1bqkb1r/ppppp1pp/5p2/8/4NP2/6N1/PPPPPPP1/R1BQKB1R w KQkq - 0 1"),
]:
    gb = chess.Board(fen)
    info = cext_r1_info(gb)
    assert info is not None and info[0] == 0
    preds1 = cext_r1_preds(gb)
    rch = is_cext_r1_reachable(gb)
    assert len(preds1) >= 1 and not rch, f"Unexpected ghost result for {label}"
    print(f"  [GHOST CONFIRMED] {label}: 1ply_preds={len(preds1)}, full_Cext_reachable={rch} | FEN={fen}")

print("\n--- 4. UNIQUE MOD-2 V_FEN FIXED-POINT PAIR IN X3a_e7e6_bn2 ---")
# bn={f2,h2}, wn={e4,g4}, qd1=bf1=1, qd8=bf8=0, e7-e6, wf=f3, wh=h3, wa in {a2, a3}
dp_sum = 0
for label, fen in [
    ("wa=a2 (4 double-pushes)", "r1b1k2r/pppp1ppp/4p3/8/4N1N1/5P1P/PPPPPnPn/R1BQKB1R w KQkq - 0 1"),
    ("wa=a3 (3 double-pushes)", "r1b1k2r/pppp1ppp/4p3/8/4N1N1/P4P1P/1PPPPnPn/R1BQKB1R w KQkq - 0 1"),
]:
    fb = chess.Board(fen)
    # Check predecessor before e7-e6 is reachable in C_ext!
    ub = fb.copy(stack=False); ub.turn = chess.BLACK; ub.remove_piece_at(chess.E6); ub.set_piece_at(chess.E7, chess.Piece(chess.PAWN, chess.BLACK))
    info = cext_r1_info(ub)
    assert info is not None and is_cext_r1_reachable(ub), f"Unreachable fixed point {label}!"
    p = fb if info[0] == 0 else fb.mirror()
    dps = [m for m in p.legal_moves if p.piece_type_at(m.from_square) == chess.PAWN and abs(m.to_square - m.from_square) == 16]
    eff = [m for m in dps if (lambda b2: (b2.push(m), b2.has_legal_en_passant())[1])(p.copy(stack=False))]
    assert len(eff) == 0
    dp_sum += len(dps)
    print(f"  [FIXED-POINT VERIFIED] {label}: phi_u={info[0]}, raw_EP={len(dps)}, eff_EP={len(eff)}, moves={[m.uci() for m in dps]}")
assert dp_sum == 7 and (dp_sum % 2 == 1)
print(f"  [CONFIRMED] Unique odd V_FEN fiber sum = {dp_sum} (mod 2 = 1)!")
print("\nALL P2-04 PYTHON-CHESS CLEAN-ROOM CHECKS PASSED 100%!")
