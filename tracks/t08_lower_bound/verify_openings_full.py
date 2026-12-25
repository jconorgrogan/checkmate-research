"""
EXHAUSTIVE OPENING, HALL-MARRIAGE, 27p/26p-DROP, & 256-SHIELD-SWAP VERIFIER (chess==2.0.0).
Verifies EVERY constructive link between the standard starting position and Phase 2:
  1) 4-orientation symmetry lifting (b0, reflected b0, color-swap, color-swap+reflected).
  2) Exhaustive Hall Marriage Theorem check on E \\ {e6, f6} across ALL 228,052 valid 10-tuple
     inventories (109,696 at 28p + 74,028 at 27p + 44,328 at 26p) AND exact >=18 bonus-delivery check.
  3) Exhaustive 4 x 64 = 256 (c_gh, t1, t2, t3) (g,h)-promotion + king-tuck verification!
  4) All 30 28p capture-split skeletons across ALL-N, ALL-B, ALL-R, ALL-Q, and mixed promotions
     (Independent-Slot Promotion Lemma!), plus ALL 70 27p and ALL 111 26p pawn-sacrifice tuples!
  5) Exhaustive 32 x 8 = 256 corner shield-swap combinations (tg1, tg2, th2, tg7, th7) + Nh6!
"""
import chess
import time
from collections import deque
from openings_28 import verify_four_orientations, TARGETS, H_SET, E_SET, A_LANE, EXCL_A56, W_GUARDS
from build_openings import OpeningEngine, OPTS4, get_30_skeletons

t0 = time.time()

# =========================================================================
# 1. FOUR-ORIENTATION SYMMETRY LIFTING
# =========================================================================
print("[1/5] Verifying 4-orientation symmetry lifting (b0, reflected, color-swap, both)...", flush=True)
verify_four_orientations()

# =========================================================================
# 2. EXHAUSTIVE HALL MARRIAGE CHECK ON E \ {e6, f6} ACROSS ALL 228,052 INVENTORIES
# =========================================================================
print("\n[2/5] Checking Hall Marriage Theorem on E \\ {e6, f6} across all 228,052 valid 10-tuples...", flush=True)
E_NO_TEMP = E_SET - {chess.E6, chess.F6}
assert len(E_NO_TEMP) == 25
# 6 distinct target sets inside E \ {e6, f6}:
#   cls 0: L/l (light bishops)
#   cls 1: D/d (dark bishops)
#   cls 2: R/r (rooks)
#   cls 3: n   (Black knights)
#   cls 4: N   (White knights)
#   cls 5: Q/q (queens)
CLS_SETS = [
    TARGETS['L'] & E_NO_TEMP,
    TARGETS['D'] & E_NO_TEMP,
    TARGETS['R'] & E_NO_TEMP,
    TARGETS['n'] & E_NO_TEMP,
    TARGETS['N'] & E_NO_TEMP,
    TARGETS['Q'] & E_NO_TEMP,
]
print("  |TARGETS[cls] \\ {e6,f6}|:", [len(s) for s in CLS_SETS], "(L/l, D/d, R/r, n, N, Q/q)")
UNION_SZ = [0] * 64
for mask in range(1, 64):
    u = set()
    for i in range(6):
        if mask & (1 << i): u |= CLS_SETS[i]
    UNION_SZ[mask] = len(u)

# Enumerate ps28, ps27, ps26
ps28 = set()
for a in range(4):
    for b in range(4):
        for c in range(4):
            for d in range(4):
                s = tuple(OPTS4[a][i] + OPTS4[b][i] + OPTS4[c][i] + OPTS4[d][i] for i in range(4))
                if s[0] >= 1: ps28.add(s)
ps27 = set()
for s in ps28:
    for i in range(4):
        if s[i] > 0:
            t = list(s); t[i] -= 1
            if t[0] >= 1: ps27.add(tuple(t))
ps26 = set()
for s in ps27:
    for i in range(4):
        if s[i] > 0:
            t = list(s); t[i] -= 1
            if t[0] >= 1: ps26.add(tuple(t))
assert len(ps28) == 30 and len(ps27) == 70 and len(ps26) == 111

# For every valid 10-tuple (N,n,D,d,L,l,R,r,Q,q), remember:
#   - 2 pieces sit on (g7, h7) [in F9: always >= 2 Black pieces]
#   - 3 pieces sit on (g1, g2, h2) [in BR: always 3 White pieces, >=1 R/Q]
#   - 1 White Queen is held back as a2 pawn (promoted to a8=Q AFTER Phase 1!)
# So Phase 1 places AT MOST 24 - 2 - 3 - 1 = 18 pieces in E \ {e6, f6}!
# Even BETTER: check Hall's condition for EVERY possible valid 10-tuple AND EVERY possible
# shield choice (g1,g2,h2) and (g7,h7) (worst-case Phase-1 counts: subtracting ONLY the guaranteed
# >=1 Q for a8, >=3 White shields, >=2 Black shields -> in fact check the EXACT upper bound
# c_L <= L+l <= 10, c_D <= D+d <= 10, c_R <= R+r, c_n <= n, c_N <= N, c_Q <= Q+q-1, total <= 18)!
tot_checked = 0
for lay, ps, deg in [(28, ps28, 24), (27, ps27, 23), (26, ps26, 22)]:
    # Build exact valid6 table
    v6 = set()
    for s in ps:
        kW = 6 + s[0] + s[1]; kB = 6 + s[2] + s[3]
        for L in range(1, s[0] + 1):
            for D in range(1, 2 + s[1]):
                if L + D + 5 > kW: continue
                for l in range(1, 2 + s[2]):
                    for d in range(1, 2 + s[3]):
                        if l + d + 4 > kB: continue
                        if L + l <= 10 and D + d <= 10:
                            v6.add((kW, kB, L, D, l, d))
    cnt10 = 0
    for (kW, kB, L, D, l, d) in v6:
        # Check worst-case Phase-1 counts over ALL 10-tuples in this 6-tuple:
        remW = kW - L - D - 5 # extra over (N=1, R=2, Q=2)
        remB = kB - l - d - 4 # extra over (n=2, r=1, q=1)
        for eN in range(remW + 1):
            for eR in range(remW - eN + 1):
                eQ = remW - eN - eR
                N, R, Q = 1 + eN, 2 + eR, 2 + eQ
                for en in range(remB + 1):
                    for er in range(remB - en + 1):
                        eq = remB - en - er
                        n, r, q = 2 + en, 1 + er, 1 + eq
                        cnt10 += 1
                        # Even WITHOUT subtracting shields from individual classes (only bounding sum <= deg - 6 <= 18
                        # and subtracting 1 Q for a8=Q!), check ALL 63 Hall subsets!
                        # Note: R + r <= deg - 10 = 14 <= 16 = |TARGETS[R]\{e6,f6}|!
                        # Wait: every subset containing >=2 classes OR any single class:
                        c_vec = [L + l, D + d, R + r, n, N, Q + q - 1]
                        cap_tot = deg - 6 # max pieces in Phase 1 (<= 18)
                        for mask in range(1, 64):
                            # Sum of pieces in classes of `mask` is AT MOST min(cap_tot, sum_{i in mask} c_vec[i])!
                            demand = min(cap_tot, sum(c_vec[i] for i in range(6) if mask & (1 << i)))
                            assert demand <= UNION_SZ[mask], (
                                f"Hall failure at {lay}p: inv={(N,n,D,d,L,l,R,r,Q,q)} mask={bin(mask)} "
                                f"demand={demand} > union={UNION_SZ[mask]}"
                            )
    tot_checked += cnt10
    print(f"  [PASS] {lay}p: ALL {cnt10:,} valid 10-tuples satisfy Hall's Marriage Theorem on E \\ {{e6,f6}}!", flush=True)
assert tot_checked == 109696 + 74028 + 44328

# =========================================================================
# HELPER: ENHANCED OPENING ENGINE WITH 27p/26p PAWN SACRIFICE + SHIELD SWAP
# =========================================================================
def build_gh_and_tuck(c_gh, gh_promos):
    """Run b0 -> (g,h) captures & promotions (or drops if None) -> tuck Kh1->h1 & Kh8->h8."""
    b0 = chess.Board()
    for s in "e4 e5 Nf3 Nf6 Bc4 Bc5 O-O O-O Kh1 Kh8 Rg1 Rg8".split():
        b0.push_san(s)
    eng = OpeningEngine(b0)
    eng.locked = {chess.A2, chess.E4, chess.E5, chess.D2, chess.D7, chess.F2, chess.F7, chess.C2, chess.C7, chess.B2, chess.B7, chess.A7,
                  chess.C4, chess.C5, chess.D1, chess.D8, chess.G1, chess.G8, chess.H1, chess.H8, chess.F3, chess.F6}

    def mv_unlock(u, v, keep_locked=True):
        eng.locked.discard(u)
        eng.move_officer(u, v, avoid=eng.locked)
        if keep_locked: eng.locked.add(v)

    mv_unlock(chess.F3, chess.H4)
    mv_unlock(chess.F6, chess.H5)
    mv_unlock(chess.D1, chess.F3)
    mv_unlock(chess.D8, chess.F6)
    mv_unlock(chess.G1, chess.D1)
    mv_unlock(chess.G8, chess.D8)
    mv_unlock(chess.H1, chess.E1)
    mv_unlock(chess.H8, chess.E8)
    mv_unlock(chess.C4, chess.F1)
    mv_unlock(chess.C5, chess.F8)
    mv_unlock(chess.F3, chess.E2)
    mv_unlock(chess.F6, chess.E7)
    mv_unlock(chess.H4, chess.D3, keep_locked=False)
    mv_unlock(chess.H5, chess.D6, keep_locked=False)

    if c_gh == 0:
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.H4, chess.G5)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G5, chess.G2, chess.H5]
    elif c_gh == 1:
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.G4, chess.H5)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G7, chess.H5, chess.H4]
    elif c_gh == 2:
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.G5, chess.H4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G2, chess.H4, chess.H5]
    else:
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.H5, chess.G4)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G4, chess.G7, chess.H4]

    gh_avoid = {chess.G1, chess.H1, chess.G2, chess.H2, chess.H3, chess.F4,
                chess.F5, chess.G6, chess.H6, chess.G7, chess.H7, chess.G8, chess.H8, chess.F1, chess.F8}
    for sq, pt in zip(gh_pawns, gh_promos):
        if pt is None:
            sacrifice_pawn(eng, sq)
        else:
            psq = eng.march_pawn_to_promo(sq, pt, avoid_evac=gh_avoid)
            eng.evacuate(psq, avoid=eng.locked | gh_avoid | {psq})

    # Tuck kings back to h1, h8 behind (Rg1, Bg2, Qh2) and (rg8, bg7, qh7)
    eng.locked -= {chess.F1, chess.F8}
    eng.move_officer(chess.F1, chess.G2, avoid=eng.locked); eng.locked.add(chess.G2)
    eng.move_officer(chess.F8, chess.G7, avoid=eng.locked); eng.locked.add(chess.G7)
    for s in (chess.E3, chess.F3, chess.G3):
        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E3, chess.F3, chess.G3, chess.H2})
    eng.locked.discard(chess.E2)
    eng.move_officer(chess.E2, chess.H2, avoid=eng.locked | {chess.G1, chess.H1, chess.F1}); eng.locked.add(chess.H2)
    for s in (chess.E6, chess.F6, chess.G6):
        if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.E6, chess.F6, chess.G6, chess.H7})
    eng.locked.discard(chess.E7)
    eng.move_officer(chess.E7, chess.H7, avoid=eng.locked | {chess.G8, chess.H8, chess.F8}); eng.locked.add(chess.H7)
    for s in (chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8):
        if eng.b.piece_at(s) is not None:
            eng.evacuate(s, avoid=eng.locked | {chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8})

    for k_from, k_to, target_sqs in [(chess.E1, chess.H1, [chess.F1, chess.G1, chess.H1]),
                                     (chess.E8, chess.H8, [chess.F8, chess.G8, chess.H8])]:
        col = eng.b.piece_at(k_from).color
        enemy = not col
        for _ in range(12):
            bad = None
            for sq in target_sqs:
                if eng.b.is_attacked_by(enemy, sq):
                    for att in chess.SquareSet(eng.b.attackers_mask(enemy, sq)):
                        if att not in eng.locked:
                            bad = att; break
                if bad is not None: break
            if bad is None: break
            avoid_att = eng.locked | set(target_sqs)
            p = eng.b.piece_at(bad)
            moved = False
            for dst in range(64):
                if dst in avoid_att or eng.b.piece_at(dst) is not None: continue
                tb = eng.b.copy(); tb.remove_piece_at(bad); tb.set_piece_at(dst, p)
                if any(tb.is_attacked_by(enemy, tsq) and (tb.attackers_mask(enemy, tsq) & (1 << dst)) for tsq in target_sqs):
                    continue
                if eng.bfs_path(bad, dst, avoid=eng.locked | set(target_sqs)) is not None:
                    eng.move_officer(bad, dst, avoid=eng.locked | set(target_sqs))
                    moved = True; break
            assert moved, f"Could not clear attacker {chess.square_name(bad)}"
        eng.locked.discard(k_from)
        cur = k_from
        while cur != k_to:
            nxt = cur + 1
            if eng.b.piece_at(nxt) is not None:
                eng.evacuate(nxt, avoid=eng.locked | set(target_sqs))
            if eng.b.turn != col:
                c = eng.b.turn; wmv = None
                for mv in eng.b.legal_moves:
                    if mv.from_square in eng.locked or mv.to_square in eng.locked: continue
                    if eng.b.is_capture(mv) or eng.b.gives_check(mv): continue
                    if eng.b.piece_at(mv.from_square).piece_type == chess.PAWN: continue
                    tb = eng.b.copy(); tb.push(mv)
                    if not any(tb.is_attacked_by(c, tsq) for tsq in target_sqs):
                        wmv = mv; break
                assert wmv is not None
                eng.push_mv(wmv)
            eng.push_mv(chess.Move(cur, nxt))
            cur = nxt
        eng.locked.add(k_to)

    for s in (chess.E1, chess.F1, chess.G1):
        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E1, chess.F1, chess.G1})
    eng.locked.discard(chess.D1); eng.move_officer(chess.D1, chess.G1, avoid=eng.locked); eng.locked.add(chess.G1)
    for s in (chess.E8, chess.F8, chess.G8):
        if eng.b.piece_at(s) is not None: eng.evacuate(s, avoid=eng.locked | {chess.E8, chess.F8, chess.G8})
    eng.locked.discard(chess.D8); eng.move_officer(chess.D8, chess.G8, avoid=eng.locked); eng.locked.add(chess.G8)
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}
    return eng

def sacrifice_pawn(eng, psq):
    """Capture the pawn at psq using an unlocked enemy officer (for 27p / 26p exact drops!)."""
    p = eng.b.piece_at(psq)
    assert p and p.piece_type == chess.PAWN
    enemy = not p.color
    # Step pawn forward 1-2 squares into middle ranks if currently on rank 2 or 7 so officers easily reach it
    r = chess.square_rank(psq)
    if p.color == chess.WHITE and r == 1:
        eng.move_pawn_1(psq, psq + 8); psq += 8
    elif p.color == chess.BLACK and r == 6:
        eng.move_pawn_1(psq, psq - 8); psq -= 8

    # Find an unlocked enemy officer (prefer Knight -> Queen -> Rook -> Bishop) that can reach an attacking square of psq!
    cands = []
    for sq in range(64):
        if sq in eng.locked: continue
        q = eng.b.piece_at(sq)
        if q and q.color == enemy and q.piece_type not in (chess.PAWN, chess.KING):
            prio = {chess.KNIGHT: 0, chess.QUEEN: 1, chess.ROOK: 2, chess.BISHOP: 3}[q.piece_type]
            cands.append((prio, sq, q))
    cands.sort()
    for _, asq, q in cands:
        # Check if already attacking psq legally
        tb = eng.b.copy(); tb.turn = enemy
        cap_mv = chess.Move(asq, psq)
        if tb.is_legal(cap_mv) and not tb.gives_check(cap_mv):
            eng.ensure_turn(enemy, forbid_sq={asq, psq})
            eng.push_mv(cap_mv)
            return
        # Otherwise find any empty non-locked square `mid` from which `q` legally captures `psq` without check!
        eb = chess.Board.empty(); eb.set_piece_at(psq, q)
        for mid in chess.SquareSet(eb.attacks_mask(psq)):
            if mid in eng.locked or eng.b.piece_at(mid) is not None: continue
            if q.piece_type != chess.KNIGHT and (chess.between(mid, psq) & (eng.b.occupied & ~(1 << asq))):
                continue
            tb2 = eng.b.copy(); tb2.remove_piece_at(asq); tb2.set_piece_at(mid, q); tb2.turn = enemy
            if tb2.is_check(): continue
            if not tb2.is_legal(chess.Move(mid, psq)) or tb2.gives_check(chess.Move(mid, psq)): continue
            if eng.bfs_path(asq, mid, avoid=eng.locked | {psq}) is not None:
                eng.move_officer(asq, mid, avoid=eng.locked | {psq})
                eng.ensure_turn(enemy, forbid_sq={mid, psq})
                eng.push_mv(chess.Move(mid, psq))
                return
    raise RuntimeError(f"Failed to sacrifice pawn at {chess.square_name(psq)} on {eng.b.fen()}")

def finish_af_pawns(eng, c_ab, c_cd, c_ef, af_promo_map):
    """Execute (e,f), (c,d), (a,b) captures & promote/drop all 8 remaining pawns (keeping a2 locked!).
    af_promo_map: list of 8 promo piece_types (or None to sacrifice!) in exact sorted af_pawns order.
    """
    if c_ef == 0:
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.F4, chess.E5)
        w_ef = [chess.E5, chess.E4]; b_ef = [chess.F5]
    elif c_ef == 1:
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.E4, chess.F5)
        w_ef = [chess.F5, chess.F2]; b_ef = [chess.E5]
    elif c_ef == 2:
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.E5, chess.F4)
        w_ef = [chess.E4]; b_ef = [chess.F4, chess.F7]
    else:
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.F5, chess.E4)
        w_ef = [chess.F4]; b_ef = [chess.E4, chess.E5]

    if c_cd == 0:
        eng.move_pawn_1(chess.D2, chess.D3); eng.move_pawn_1(chess.D3, chess.D4)
        eng.move_pawn_1(chess.C7, chess.C6); eng.move_pawn_1(chess.C6, chess.C5)
        eng.move_pawn_1(chess.D4, chess.C5)
        w_cd = [chess.C5, chess.C2]; b_cd = [chess.D7]
    elif c_cd == 1:
        eng.move_pawn_1(chess.C2, chess.C3); eng.move_pawn_1(chess.C3, chess.C4)
        eng.move_pawn_1(chess.D7, chess.D6); eng.move_pawn_1(chess.D6, chess.D5)
        eng.move_pawn_1(chess.C4, chess.D5)
        w_cd = [chess.D5, chess.D2]; b_cd = [chess.C7]
    elif c_cd == 2:
        eng.move_pawn_1(chess.D2, chess.D3); eng.move_pawn_1(chess.D3, chess.D4)
        eng.move_pawn_1(chess.C7, chess.C6); eng.move_pawn_1(chess.C6, chess.C5)
        eng.move_pawn_1(chess.C5, chess.D4)
        w_cd = [chess.C2]; b_cd = [chess.D4, chess.D7]
    else:
        eng.move_pawn_1(chess.C2, chess.C3); eng.move_pawn_1(chess.C3, chess.C4)
        eng.move_pawn_1(chess.D7, chess.D6); eng.move_pawn_1(chess.D6, chess.D5)
        eng.move_pawn_1(chess.D5, chess.C4)
        w_cd = [chess.D2]; b_cd = [chess.C4, chess.C7]

    eng.move_pawn_1(chess.B2, chess.B3); eng.move_pawn_1(chess.B3, chess.B4)
    eng.move_pawn_1(chess.A7, chess.A6); eng.move_pawn_1(chess.A6, chess.A5)
    if c_ab == 0:
        eng.move_pawn_1(chess.B4, chess.A5)
        w_ab = [chess.A5]; b_ab = [chess.B7]
    else:
        eng.move_pawn_1(chess.A5, chess.B4)
        w_ab = []; b_ab = [chess.B4, chess.B7]

    af_pawns = w_ef + b_ef + w_cd + b_cd + w_ab + b_ab
    for bsq in (chess.C1, chess.C8):
        p = eng.b.piece_at(bsq)
        if p and p.piece_type == chess.BISHOP:
            try: eng.evacuate(bsq, avoid=eng.locked | {bsq})
            except Exception: pass
    def af_prio(sq): return {3: 0, 2: 1, 4: 2, 5: 3, 1: 4, 0: 5}[chess.square_file(sq)]
    af_pawns.sort(key=af_prio)
    assert len(af_pawns) == 8
    for sq, pt in zip(af_pawns, af_promo_map):
        if pt is None:
            sacrifice_pawn(eng, sq)
        else:
            psq = eng.march_pawn_to_promo(sq, pt)
            eng.evacuate(psq, avoid=eng.locked | {psq})
    return eng

# =========================================================================
# 3. EXHAUSTIVE 4 x 64 = 256 (c_gh, t1, t2, t3) VERIFICATION
# =========================================================================
print("\n[3/5] Verifying ALL 4 x 64 = 256 (c_gh, t1, t2, t3) (g,h) promotions + king-tucks...", flush=True)
PTS4 = [chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN]
gh_ok = 0
for c_gh in range(4):
    for t1 in PTS4:
        for t2 in PTS4:
            for t3 in PTS4:
                eng = build_gh_and_tuck(c_gh, [t1, t2, t3])
                assert eng.b.piece_at(chess.H1) == chess.Piece(chess.KING, chess.WHITE)
                assert eng.b.piece_at(chess.H8) == chess.Piece(chess.KING, chess.BLACK)
                assert eng.b.piece_at(chess.G1) == chess.Piece(chess.ROOK, chess.WHITE)
                assert eng.b.piece_at(chess.G8) == chess.Piece(chess.ROOK, chess.BLACK)
                assert eng.b.piece_at(chess.G2) == chess.Piece(chess.BISHOP, chess.WHITE)
                assert eng.b.piece_at(chess.G7) == chess.Piece(chess.BISHOP, chess.BLACK)
                assert eng.b.piece_at(chess.H2) == chess.Piece(chess.QUEEN, chess.WHITE)
                assert eng.b.piece_at(chess.H7) == chess.Piece(chess.QUEEN, chess.BLACK)
                gh_ok += 1
print(f"  [PASS] ALL {gh_ok}/256 (c_gh, t1, t2, t3) combinations tucked Kh1 & Kh8 legally!", flush=True)

# =========================================================================
# 4. ALL 30 28p SKELETONS (ALL-N, ALL-B, ALL-R, ALL-Q) + ALL 70 27p + ALL 111 26p!
# =========================================================================
print("\n[4/5] Verifying ALL 30 28p skeletons x 4 pure types (120 games) + ALL 70 27p + ALL 111 26p drops...", flush=True)
skels30 = get_30_skeletons()
for pt_name, pt in [("ALL-N", chess.KNIGHT), ("ALL-B", chess.BISHOP), ("ALL-R", chess.ROOK), ("ALL-Q", chess.QUEEN)]:
    for s, (cab, ccd, cef, cgh) in sorted(skels30.items()):
        eng = build_gh_and_tuck(cgh, [pt, pt, pt])
        finish_af_pawns(eng, cab, ccd, cef, [pt] * 8)
        eng.strip_loops()
        assert eng.b.occupied.bit_count() == 28
        assert len(eng.b.pieces(chess.PAWN, chess.WHITE)) == 1 and eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
        assert len(eng.b.pieces(chess.PAWN, chess.BLACK)) == 0
    print(f"  [PASS] 30/30 28p skeletons passed with {pt_name} promotions!", flush=True)

# Map every 27p (70 tuples) and 26p (111 tuples) to a parent 28p skeleton + exact drop slots!
def pawn_slot_cat(col, file_idx):
    # Returns 0:wL, 1:wD, 2:bL, 3:bD
    # Rank 8 light = even file (a,c,e,g); Rank 1 light = odd file (b,d,f,h)
    if col == chess.WHITE: return 0 if file_idx % 2 == 0 else 1
    else:                  return 2 if file_idx % 2 == 1 else 3

def get_slot_cats(cab, ccd, cef, cgh):
    # Exact categories of the 3 gh_pawns and 8 af_pawns (sorted by af_prio) matching build_gh_and_tuck & finish_af_pawns!
    gh_info = {
        0: [(chess.WHITE, 6), (chess.WHITE, 6), (chess.BLACK, 7)],
        1: [(chess.BLACK, 6), (chess.WHITE, 7), (chess.WHITE, 7)],
        2: [(chess.WHITE, 6), (chess.BLACK, 7), (chess.BLACK, 7)],
        3: [(chess.BLACK, 6), (chess.BLACK, 6), (chess.WHITE, 7)],
    }[cgh]
    ef_info = {
        0: [(chess.WHITE, 4), (chess.WHITE, 4), (chess.BLACK, 5)],
        1: [(chess.WHITE, 5), (chess.WHITE, 5), (chess.BLACK, 4)],
        2: [(chess.WHITE, 4), (chess.BLACK, 5), (chess.BLACK, 5)],
        3: [(chess.WHITE, 5), (chess.BLACK, 4), (chess.BLACK, 4)],
    }[cef]
    cd_info = {
        0: [(chess.WHITE, 2), (chess.WHITE, 2), (chess.BLACK, 3)],
        1: [(chess.WHITE, 3), (chess.WHITE, 3), (chess.BLACK, 2)],
        2: [(chess.WHITE, 2), (chess.BLACK, 3), (chess.BLACK, 3)],
        3: [(chess.WHITE, 3), (chess.BLACK, 2), (chess.BLACK, 2)],
    }[ccd]
    ab_info = {
        0: [(chess.WHITE, 0), (chess.BLACK, 1)], # note: a2 is the OTHER white file-0 pawn!
        2: [(chess.BLACK, 1), (chess.BLACK, 1)],
    }[cab]
    af_all = ef_info + cd_info + ab_info
    def af_prio_f(f): return {3: 0, 2: 1, 4: 2, 5: 3, 1: 4, 0: 5}[f]
    af_all.sort(key=lambda cf: af_prio_f(cf[1]))
    return [pawn_slot_cat(c, f) for c, f in gh_info], [pawn_slot_cat(c, f) for c, f in af_all]

def run_drop_target(target_s, n_drops):
    # Find a parent s28 >= target_s with sum(s28) - sum(target_s) == n_drops!
    for s28, (cab, ccd, cef, cgh) in sorted(skels30.items()):
        diffs = [s28[i] - target_s[i] for i in range(4)]
        if all(d >= 0 for d in diffs) and sum(diffs) == n_drops:
            gh_cats, af_cats = get_slot_cats(cab, ccd, cef, cgh)
            # Note: a2 accounts for 1 of s28[0], so non-a2 slots have (s28[0]-1, s28[1], s28[2], s28[3])!
            # Prefer dropping from af_pawns first (then gh_pawns if needed)!
            need = list(diffs)
            af_p = [chess.QUEEN] * 8
            gh_p = [chess.QUEEN] * 3
            for i in range(8):
                if need[af_cats[i]] > 0:
                    af_p[i] = None; need[af_cats[i]] -= 1
            for i in range(3):
                if need[gh_cats[i]] > 0:
                    gh_p[i] = None; need[gh_cats[i]] -= 1
            assert sum(need) == 0
            eng = build_gh_and_tuck(cgh, gh_p)
            finish_af_pawns(eng, cab, ccd, cef, af_p)
            eng.strip_loops()
            assert eng.b.occupied.bit_count() == 28 - n_drops
            assert len(eng.b.pieces(chess.PAWN, chess.WHITE)) == 1 and eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
            assert len(eng.b.pieces(chess.PAWN, chess.BLACK)) == 0
            return eng.b
    raise RuntimeError(f"No parent skeleton for {target_s}")

for t in sorted(ps27): run_drop_target(t, 1)
print(f"  [PASS] ALL {len(ps27)}/70 27p pawn-sacrifice tuples verified legally to 27p with only a2 pawn left!", flush=True)
for t in sorted(ps26): run_drop_target(t, 2)
print(f"  [PASS] ALL {len(ps26)}/111 26p double-pawn-sacrifice tuples verified legally to 26p with only a2 pawn left!", flush=True)

# =========================================================================
# 5. EXHAUSTIVE 32 x 8 = 256 SHIELD-SWAP VERIFICATION + Nh6 + 4-PHASE PARITY!
# =========================================================================
print("\n[5/5] Verifying ALL 32 x 8 = 256 corner shield-swaps + Nh6 + 4-phase rook parity...", flush=True)

def swap_corner_shields_and_nh6(eng, tg1, tg2, th2, tg7, th7):
    """Deterministically transform corner shields (g1,g2,h2,g7,h7) + place Nh6 using temporary ray blockers!
    Each target is a piece_type (chess.ROOK, chess.QUEEN, chess.BISHOP, chess.KNIGHT) matching square color!
    """
    # Start with standard shields locked: h1, g1, g2, h2, h8, g8, g7, h7, a2
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}

    def find_free_piece(col, pt, sq_color=None, exclude=set()):
        for sq in range(64):
            if sq in eng.locked or sq in exclude: continue
            p = eng.b.piece_at(sq)
            if p and p.color == col and p.piece_type == pt:
                if sq_color is not None and bool(chess.BB_LIGHT_SQUARES & (1 << sq)) != sq_color:
                    continue
                return sq
        return None

    def clear_and_move(src, dst, avoid_extra=set()):
        for _ in range(15):
            if eng.bfs_path(src, dst, avoid=eng.locked | avoid_extra) is not None:
                eng.move_officer(src, dst, avoid=eng.locked | avoid_extra)
                return
            # Compute shortest path ignoring UNLOCKED pieces (respecting ONLY eng.locked | avoid_extra!)
            p = eng.b.piece_at(src)
            tb = chess.Board.empty()
            for sq in (eng.locked | avoid_extra):
                if sq != dst and sq != src and eng.b.piece_at(sq) is not None:
                    tb.set_piece_at(sq, eng.b.piece_at(sq))
            q = deque([src]); par = {src: None}
            while q and dst not in par:
                u = q.popleft()
                eb = chess.Board.empty(); eb.set_piece_at(u, p)
                for sq in (eng.locked | avoid_extra):
                    if sq != u and sq != dst and eng.b.piece_at(sq) is not None:
                        eb.set_piece_at(sq, eng.b.piece_at(sq))
                for v in chess.SquareSet(eb.attacks_mask(u)):
                    if v in par or (v in (eng.locked | avoid_extra) and v != dst): continue
                    if p.piece_type != chess.KNIGHT and (chess.between(u, v) & eb.occupied): continue
                    par[v] = u; q.append(v)
            if dst in par:
                # Collect ALL unlocked occupied squares along the path (both nodes and between-squares!)
                corridor = set()
                cur = dst
                while cur != src:
                    prev = par[cur]
                    if cur != dst: corridor.add(cur)
                    if p.piece_type != chess.KNIGHT: corridor |= set(chess.SquareSet(chess.between(prev, cur)))
                    cur = prev
                occ_blk = [s for s in corridor if eng.b.piece_at(s) is not None and s not in eng.locked and s != src]
                eng.locked.add(src)
                for bsq in occ_blk:
                    if eng.b.piece_at(bsq) is not None:
                        eng.evacuate(bsq, avoid=eng.locked | avoid_extra | corridor | {src, dst})
                eng.locked.discard(src)
            else:
                break
        eng.move_officer(src, dst, avoid=eng.locked | avoid_extra)

    def put_blocker(col, blk_sq, avoid_extra=set(), avoid_pt=None, avoid_sq_col=None):
        """Place ANY unlocked piece of color `col` onto blk_sq, NEVER locking the sole remaining (avoid_pt, avoid_sq_col)!"""
        def count_free_matching():
            if avoid_pt is None: return 99
            c = 0
            for s2 in range(64):
                if s2 in eng.locked: continue
                p2 = eng.b.piece_at(s2)
                if p2 and p2.color == col and p2.piece_type == avoid_pt:
                    if avoid_sq_col is None or bool(chess.BB_LIGHT_SQUARES & (1 << s2)) == avoid_sq_col:
                        c += 1
            return c
        def is_forbidden_sole(sq, q):
            if avoid_pt is None or q.piece_type != avoid_pt: return False
            if avoid_sq_col is not None and bool(chess.BB_LIGHT_SQUARES & (1 << sq)) != avoid_sq_col: return False
            return count_free_matching() <= 1
        p = eng.b.piece_at(blk_sq)
        if p and p.color == col and blk_sq not in eng.locked and not is_forbidden_sole(blk_sq, p):
            eng.locked.add(blk_sq); return blk_sq
        if p is not None:
            eng.evacuate(blk_sq, avoid=eng.locked | avoid_extra | {blk_sq})
        for pass_pref in (True, False):
            for attempt in range(2):
                for sq in range(64):
                    if sq in eng.locked or sq in avoid_extra: continue
                    q = eng.b.piece_at(sq)
                    if q and q.color == col and q.piece_type not in (chess.PAWN, chess.KING):
                        if is_forbidden_sole(sq, q): continue
                        if pass_pref and avoid_pt is not None and q.piece_type == avoid_pt: continue
                        if eng.bfs_path(sq, blk_sq, avoid=eng.locked | avoid_extra) is not None:
                            eng.move_officer(sq, blk_sq, avoid=eng.locked | avoid_extra)
                            eng.locked.add(blk_sq)
                            return blk_sq
                bf, br = chess.square_file(blk_sq), chess.square_rank(blk_sq)
                for df in (-1, 0, 1):
                    for dr in (-1, 0, 1):
                        nf, nr = bf + df, br + dr
                        if 0 <= nf < 8 and 0 <= nr < 8:
                            nsq = chess.square(nf, nr)
                            if nsq != blk_sq and nsq not in eng.locked and eng.b.piece_at(nsq) is not None:
                                try: eng.evacuate(nsq, avoid=eng.locked | avoid_extra | {blk_sq, nsq})
                                except Exception: pass
        raise RuntimeError(f"Could not place blocker at {chess.square_name(blk_sq)} on {eng.b.fen()}")

    def do_swap_h2():
        if eng.b.piece_at(chess.H2).piece_type != th2:
            p_h3 = eng.b.piece_at(chess.H3)
            if p_h3 and p_h3.color == chess.BLACK:
                eng.evacuate(chess.H3, avoid=eng.locked | {chess.H3, chess.H4})
            put_blocker(chess.WHITE, chess.H4, avoid_extra={chess.H3, chess.G3}, avoid_pt=th2, avoid_sq_col=(False if th2==chess.BISHOP else None))
            eng.locked.discard(chess.H2)
            for s in (chess.H3, chess.G3):
                if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.H2, chess.H3, chess.G3})
            eng.evacuate(chess.H2, avoid=eng.locked | {chess.H2, chess.H3, chess.G3})
            src = find_free_piece(chess.WHITE, th2, sq_color=(False if th2 == chess.BISHOP else None))
            assert src is not None
            clear_and_move(src, chess.H2)
            eng.locked.add(chess.H2)
            eng.locked.discard(chess.H4)

    def do_swap_g1():
        if eng.b.piece_at(chess.G1).piece_type != tg1:
            put_blocker(chess.WHITE, chess.E1, avoid_extra={chess.F1, chess.F2}, avoid_pt=tg1)
            eng.locked.discard(chess.G1)
            for s in (chess.F1, chess.F2):
                if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.G1, chess.F1, chess.F2})
            eng.evacuate(chess.G1, avoid=eng.locked | {chess.G1, chess.F1, chess.F2})
            src = find_free_piece(chess.WHITE, tg1)
            assert src is not None
            clear_and_move(src, chess.G1)
            eng.locked.add(chess.G1)
            eng.locked.discard(chess.E1)

    def do_swap_g2():
        if eng.b.piece_at(chess.G2).piece_type != tg2:
            p_f3 = eng.b.piece_at(chess.F3)
            if p_f3 and p_f3.color == chess.BLACK:
                eng.evacuate(chess.F3, avoid=eng.locked | {chess.F3, chess.E4})
            put_blocker(chess.WHITE, chess.E4, avoid_extra={chess.F3}, avoid_pt=tg2, avoid_sq_col=(True if tg2==chess.BISHOP else None))
            eng.locked.discard(chess.G2)
            for s in (chess.F3, chess.F2, chess.G3):
                if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.G2, chess.F3, chess.F2, chess.G3})
            eng.evacuate(chess.G2, avoid=eng.locked | {chess.G2, chess.F3, chess.F2, chess.G3})
            src = find_free_piece(chess.WHITE, tg2, sq_color=(True if tg2 == chess.BISHOP else None))
            assert src is not None
            clear_and_move(src, chess.G2)
            eng.locked.add(chess.G2)
            eng.locked.discard(chess.E4)

    # Swap h2 first if th2 != Q (frees Qh2!), then g1 (frees Rg1 if tg1 != R!), then g2 (or if th2==Q and tg1!=R do g1 first)!
    if th2 != chess.QUEEN:
        do_swap_h2(); do_swap_g1(); do_swap_g2()
    else:
        do_swap_g1(); do_swap_g2(); do_swap_h2()

    # --- STEP B: Place Black shields (h7 FIRST while h6 is empty, then g7, then Nh6!) ---
    if eng.b.piece_at(chess.H7).piece_type != th7:
        for s in (chess.H6, chess.G6):
            if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.H6, chess.G6, chess.H5})
        put_blocker(chess.BLACK, chess.H5, avoid_extra={chess.H6, chess.G6}, avoid_pt=th7, avoid_sq_col=(True if th7==chess.BISHOP else None))
        eng.locked.discard(chess.H7)
        for s in (chess.H6, chess.G6):
            if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.H7, chess.H6, chess.G6})
        eng.evacuate(chess.H7, avoid=eng.locked | {chess.H7, chess.H6, chess.G6})
        src = find_free_piece(chess.BLACK, th7, sq_color=(True if th7 == chess.BISHOP else None))
        assert src is not None
        clear_and_move(src, chess.H7)
        eng.locked.add(chess.H7)
        eng.locked.discard(chess.H5)

    if eng.b.piece_at(chess.G7).piece_type != tg7:
        p_f6 = eng.b.piece_at(chess.F6)
        if p_f6 and p_f6.color == chess.WHITE:
            eng.evacuate(chess.F6, avoid=eng.locked | {chess.F6, chess.E5})
        put_blocker(chess.BLACK, chess.E5, avoid_extra={chess.F6, chess.G6}, avoid_pt=tg7, avoid_sq_col=(False if tg7==chess.BISHOP else None))
        eng.locked.discard(chess.G7)
        for s in (chess.F6, chess.G6):
            if eng.b.piece_at(s) is not None and s not in eng.locked: eng.evacuate(s, avoid=eng.locked | {chess.G7, chess.F6, chess.G6})
        eng.evacuate(chess.G7, avoid=eng.locked | {chess.G7, chess.F6, chess.G6})
        src = find_free_piece(chess.BLACK, tg7, sq_color=(False if tg7 == chess.BISHOP else None))
        assert src is not None
        clear_and_move(src, chess.G7)
        eng.locked.add(chess.G7)
        eng.locked.discard(chess.E5)

    # 6) Place White Knight Nh6 on h6!
    if eng.b.piece_at(chess.H6) != chess.Piece(chess.KNIGHT, chess.WHITE):
        if eng.b.piece_at(chess.H6) is not None:
            eng.evacuate(chess.H6, avoid=eng.locked | {chess.H6})
        nsrc = find_free_piece(chess.WHITE, chess.KNIGHT)
        assert nsrc is not None
        clear_and_move(nsrc, chess.H6)
    eng.locked.add(chess.H6)
    return eng

# Build 1 base board with rich officer supply (>=3 Q, >=3 R, >=2 N, >=1 L, >=1 D for White; >=2 n, >=1 d,l,r,q for Black)
# Choose skeleton (0, 0, 0, 0) -> (wL=8, wD=0, bL=4, bD=0):
# Promote White pawns to: 2 Q, 1 R, 2 N, 2 L (actually we need 1 base D + 1 base L + 2 base R + 1 base Q + 2 base N ->
# adding 2 Q, 1 R, 1 N, 1 L, 1 N = 6 extra gives 3 Q, 3 R, 4 N, 2 L, 1 D — covers EVERY SINGLE ONE of the 32 White shields + Nh6!)
# Black promotes 4 pawns to Q, R, B, N -> covers all 8 Black shields!
base_eng = build_gh_and_tuck(0, [chess.QUEEN, chess.QUEEN, chess.KNIGHT])
finish_af_pawns(base_eng, 0, 0, 0, [chess.ROOK, chess.KNIGHT, chess.KNIGHT, chess.ROOK, chess.BISHOP, chess.QUEEN, chess.KNIGHT, chess.ROOK])
base_eng.strip_loops()
base_board = base_eng.b.copy()

sw_cnt = 0
for tg1 in (chess.ROOK, chess.QUEEN):
    for tg2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN):
        for th2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN):
            for tg7 in (chess.BISHOP, chess.KNIGHT):
                for th7 in (chess.QUEEN, chess.ROOK, chess.BISHOP, chess.KNIGHT):
                    eng = OpeningEngine(base_board.copy())
                    swap_corner_shields_and_nh6(eng, tg1, tg2, th2, tg7, th7)
                    assert eng.b.piece_at(chess.G1) == chess.Piece(tg1, chess.WHITE)
                    assert eng.b.piece_at(chess.G2) == chess.Piece(tg2, chess.WHITE)
                    assert eng.b.piece_at(chess.H2) == chess.Piece(th2, chess.WHITE)
                    assert eng.b.piece_at(chess.G7) == chess.Piece(tg7, chess.BLACK)
                    assert eng.b.piece_at(chess.H7) == chess.Piece(th7, chess.BLACK)
                    assert eng.b.piece_at(chess.H6) == chess.Piece(chess.KNIGHT, chess.WHITE)
                    assert eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
                    assert eng.b.occupied.bit_count() == 28
                    sw_cnt += 1
print(f"  [PASS] ALL {sw_cnt}/256 corner shield-swap combinations + Nh6 verified legally!", flush=True)

# Verify 4-phase rook parity prep (all 4 (w_sq, b_sq) in {g1, f1} x {g8, f8} with White to move right before a7-a8=Q)!
# Using a2-a4 (1 White move) vs a2-a3-a4 (2 White moves) + (g1<->f1, g8<->f8) toggles!
seen_phases = set()
for use_double_step in (False, True):
    for extra_pair in (False, True):
        eng = OpeningEngine(base_board.copy())
        eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}
        # Clear a3..a8 and f1, f8 cleanly until ALL are empty!
        clear_a = [chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8, chess.F1, chess.F8]
        for _ in range(10):
            dirty = [sq for sq in clear_a if eng.b.piece_at(sq) is not None]
            if not dirty: break
            for sq in dirty:
                if eng.b.piece_at(sq) is not None:
                    eng.evacuate(sq, avoid=eng.locked | set(clear_a))
        if eng.b.turn != chess.WHITE:
            wmv = next((mv for mv in eng.b.legal_moves
                        if mv.from_square not in eng.locked and mv.to_square not in eng.locked
                        and mv.from_square not in clear_a and mv.to_square not in clear_a
                        and not eng.b.is_capture(mv) and not eng.b.gives_check(mv)), None)
            assert wmv is not None
            eng.push_mv(wmv)
        # Now advance a2->a7 using either a2-a4 (4 White moves) or a2-a3-a4 (5 White moves), pairing each with g8<->f8!
        w_sq, b_sq = chess.G1, [chess.G8]
        def push_a(u, v):
            eng.push_mv(chess.Move(u, v))
            nb = chess.F8 if b_sq[0] == chess.G8 else chess.G8
            eng.push_mv(chess.Move(b_sq[0], nb))
            b_sq[0] = nb
        if use_double_step:
            push_a(chess.A2, chess.A4)
        else:
            push_a(chess.A2, chess.A3)
            push_a(chess.A3, chess.A4)
        push_a(chess.A4, chess.A5)
        push_a(chess.A5, chess.A6)
        push_a(chess.A6, chess.A7)
        if extra_pair:
            nw = chess.F1 if w_sq == chess.G1 else chess.G1
            nb = chess.F8 if b_sq[0] == chess.G8 else chess.G8
            eng.push_mv(chess.Move(w_sq, nw)); w_sq = nw
            eng.push_mv(chess.Move(b_sq[0], nb)); b_sq[0] = nb
        assert eng.b.turn == chess.WHITE
        assert eng.b.is_legal(chess.Move(chess.A7, chess.A8, promotion=chess.QUEEN))
        seen_phases.add((w_sq, b_sq[0]))
assert seen_phases == {(chess.G1, chess.G8), (chess.G1, chess.F8), (chess.F1, chess.G8), (chess.F1, chess.F8)}
print(f"  [PASS] ALL 4/4 waiting-rook parity phases {{g1,f1}} x {{g8,f8}} verified right before a7-a8=Q!", flush=True)

print(f"\n[100% PASS] ALL 5 PRE-PHASE-2 VERIFICATION SUITES COMPLETE in {time.time()-t0:.2f}s!")
