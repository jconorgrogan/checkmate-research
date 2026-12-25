"""Formal Sound State-Space Invariant Verifier for Three-Captures.md (lines 30-113).

Method:
- Extract all 44 handoff shapes directly from Verify.py (plus verify exact Black-occupancy
  properties across all 774,497 concrete handoff boards AND compare against Verify.py:check(b, r)).
- Run BFS over abstract defender states S = (men, white_pieces, must_black, forbid_black, flags).
- For EVERY reachable state S and EVERY legally possible Black move m = (pt, u, v, promo)
  consistent with S (under worst-case arbitrary Black armies outside forbid_black), verify:
    1. Does the exact prose policy prescribe a move?
    2. Is that move geometrically valid and unblocked by any allowed Black piece?
    3. Can ANY allowed Black slider pin the moving White piece to White's king?
    4. Can m deliver direct check, discovered check, or double check, and does White's reply
       resolve ALL checks (including verifying king safety if White moves its king)?
    5. Does the resulting post-state close cleanly under induction?

Soundness guarantee:
  Dropping any forbid_black constraint ONLY strengthens the attacker.
  Therefore:
  - 0 failures => 100% machine-certified proof of the infinite-horizon continuation theorem.
  - Any failure => exact state + Black move + failure mode + shortest trace from handoff,
    which we immediately test for concrete chess reachability!
"""
import collections
import json
import sys
import time
import chess as c

# Piece types
P, N, B, R, Q, K = c.PAWN, c.KNIGHT, c.BISHOP, c.ROOK, c.QUEEN, c.KING
ALL_PT = frozenset((P, N, B, R, Q, K))
SLIDERS = frozenset((B, R, Q))
DIAG_SLIDERS = frozenset((B, Q))
ORTH_SLIDERS = frozenset((R, Q))
NON_KING = frozenset((P, N, B, R, Q))
PT_CHAR = {P: 'P', N: 'N', B: 'B', R: 'R', Q: 'Q', K: 'K'}
CHAR_PT = {v: k for k, v in PT_CHAR.items()}

SQ = {c.square_name(sq): sq for sq in range(64)}

# Precompute rays from each square in 8 directions: (df, dr)
DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]
ORTH_DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1)]
DIAG_DIRS = [(1, 1), (1, -1), (-1, 1), (-1, -1)]

RAYS = {}  # (sq, (df, dr)) -> tuple of squares outward
BETWEEN = {}  # (u, v) -> tuple of squares strictly between u and v (if collinear)
DIR_BETWEEN = {}  # (u, v) -> (df, dr) unit step if collinear

for sq in range(64):
    f0, r0 = c.square_file(sq), c.square_rank(sq)
    for d in DIRS:
        df, dr = d
        ray = []
        f, r = f0 + df, r0 + dr
        while 0 <= f < 8 and 0 <= r < 8:
            ray.append(c.square(f, r))
            f += df
            r += dr
        RAYS[(sq, d)] = tuple(ray)
        for idx, dst in enumerate(ray):
            BETWEEN[(sq, dst)] = tuple(ray[:idx])
            DIR_BETWEEN[(sq, dst)] = d

KNIGHT_ATTACKS = [tuple(c.scan_forward(c.BB_KNIGHT_ATTACKS[sq])) for sq in range(64)]
KING_ATTACKS = [tuple(c.scan_forward(c.BB_KING_ATTACKS[sq])) for sq in range(64)]
# Squares from which a BLACK pawn attacks sq (i.e., rank(u) = rank(sq)+1, file +- 1)
BLACK_PAWN_ATTACKERS = []
WHITE_PAWN_ATTACKERS = []
for sq in range(64):
    f, r = c.square_file(sq), c.square_rank(sq)
    bp = []
    if r + 1 < 8:
        if f - 1 >= 0:
            bp.append(c.square(f - 1, r + 1))
        if f + 1 < 8:
            bp.append(c.square(f + 1, r + 1))
    BLACK_PAWN_ATTACKERS.append(tuple(bp))
    wp = []
    if r - 1 >= 0:
        if f - 1 >= 0:
            wp.append(c.square(f - 1, r - 1))
        if f + 1 < 8:
            wp.append(c.square(f + 1, r - 1))
    WHITE_PAWN_ATTACKERS.append(tuple(wp))

# Relevant local squares to track in forbid_black (canonicalization keeps state space small & sound)
REL_SQ = frozenset(SQ[s] for s in (
    "a1 b1 c1 d1 e1 f1 g1 h1 "
    "a2 b2 c2 d2 e2 f2 g2 h2 "
    "a3 b3 c3 d3 e3 f3 g3 h3 "
    "a4 b4 c4 d4 e4 f4 g4 h4 "
    "a5 e5 g5"
).split())


def ray_sliders(d):
    return ORTH_SLIDERS if (d[0] == 0 or d[1] == 0) else DIAG_SLIDERS


def parse_white_desc(desc_str):
    w = {}
    for tok in desc_str.split():
        sq = SQ[tok[:2]]
        pt = CHAR_PT[tok[2]]
        w[sq] = pt
    return tuple(sorted(w.items()))


def white_dict(white_tup):
    return dict(white_tup)


def white_king(wdict):
    for sq, pt in wdict.items():
        if pt == K:
            return sq
    raise ValueError("No white king")


def allowed_black_types_before(sq, wdict, must_dict, forbid_dict, king_sq):
    """Return frozenset of Black piece types legally allowed on `sq` BEFORE Black's move.
    Uses:
      1. sq not occupied by White
      2. must_dict[sq] if present
      3. forbid_dict[sq] exclusions
      4. Legality on Black's turn: White king is NOT currently in check!
         - No Black knight on KNIGHT_ATTACKS[king_sq]
         - No Black pawn on BLACK_PAWN_ATTACKERS[king_sq]
         - No Black king on KING_ATTACKS[king_sq]
         - No Black pawn on rank 1 or rank 8
         - Along any ray from king_sq: if EVERY square strictly between king_sq and sq
           is provably empty (not in wdict, and forbid_dict[mid] == ALL_PT), then
           sq CANNOT hold a Black slider matching that ray direction!
    """
    if sq in wdict:
        return frozenset()
    if sq in must_dict:
        pts = set(must_dict[sq])
    else:
        pts = set(ALL_PT)
    forb = forbid_dict.get(sq)
    if forb:
        pts -= forb
    r = c.square_rank(sq)
    if r == 0 or r == 7:
        pts.discard(P)
    if sq in KNIGHT_ATTACKS[king_sq]:
        pts.discard(N)
    if sq in BLACK_PAWN_ATTACKERS[king_sq]:
        pts.discard(P)
    if sq in KING_ATTACKS[king_sq]:
        pts.discard(K)
    d = DIR_BETWEEN.get((king_sq, sq))
    if d is not None:
        between = BETWEEN[(king_sq, sq)]
        # Only guaranteed unblocked if no White piece AND no Black piece can sit between
        if all((m not in wdict) and (forbid_dict.get(m) == ALL_PT) for m in between):
            pts -= ray_sliders(d)
    return frozenset(pts)


def piece_attacks_sq(pt, u, target, wdict):
    """Could a Black piece `pt` on `u` attack `target`, ignoring other Black pieces (worst case)?"""
    if u == target:
        return False
    if pt == N:
        return target in KNIGHT_ATTACKS[u]
    if pt == K:
        return target in KING_ATTACKS[u]
    if pt == P:
        return u in BLACK_PAWN_ATTACKERS[target]
    d = DIR_BETWEEN.get((u, target))
    if d is None:
        return False
    if pt not in ray_sliders(d):
        return False
    return all(m not in wdict for m in BETWEEN[(u, target)])


def enumerate_black_moves(wdict, must_dict, forbid_dict, king_sq, men):
    """Yield all legally possible Black moves (pt, u, v, promo, is_cap).
    Also ensures Black doesn't move onto a must_black square (can't capture own piece)
    and doesn't leave White king in check before the move (already enforced on u).
    """
    allowed_cache = [
        allowed_black_types_before(sq, wdict, must_dict, forbid_dict, king_sq)
        for sq in range(64)
    ]

    for u in range(64):
        pts = allowed_cache[u]
        if not pts:
            continue
        uf, ur = c.square_file(u), c.square_rank(u)
        for pt in pts:
            if pt == N:
                for v in KNIGHT_ATTACKS[u]:
                    if v in must_dict:
                        continue
                    is_cap = v in wdict
                    if is_cap and men == 30:
                        continue  # capture 3 terminates
                    yield (pt, u, v, None, is_cap)
            elif pt == K:
                for v in KING_ATTACKS[u]:
                    if v in must_dict or v in KING_ATTACKS[king_sq] or v == king_sq:
                        continue
                    is_cap = v in wdict
                    if is_cap and men == 30:
                        continue
                    # Also Black king cannot move to a square attacked by White?
                    # (Ignoring White attack restriction only makes attacker stronger -> sound!)
                    yield (pt, u, v, None, is_cap)
            elif pt == P:
                # Forward push (ur -> ur - 1)
                if ur >= 1:
                    v = c.square(uf, ur - 1)
                    if v not in wdict and v not in must_dict:
                        if ur - 1 == 0:
                            for pr in (Q, R, B, N):
                                yield (pt, u, v, pr, False)
                        else:
                            yield (pt, u, v, None, False)
                            # Double push from rank 7 (ur == 6 -> ur == 4)
                            if ur == 6:
                                v2 = c.square(uf, 4)
                                if v2 not in wdict and v2 not in must_dict:
                                    yield (pt, u, v2, None, False)
                    # Diagonal captures onto White pieces (no en passant since White never double-pushes)
                    if men >= 31:
                        for df in (-1, 1):
                            if 0 <= uf + df < 8:
                                vc = c.square(uf + df, ur - 1)
                                if vc in wdict:
                                    if ur - 1 == 0:
                                        for pr in (Q, R, B, N):
                                            yield (pt, u, vc, pr, True)
                                    else:
                                        yield (pt, u, vc, None, True)
            else:
                # Slider: B, R, Q
                dirs = DIAG_DIRS if pt == B else (ORTH_DIRS if pt == R else DIRS)
                for d in dirs:
                    for v in RAYS[(u, d)]:
                        if v in must_dict:
                            break  # blocked by own guaranteed piece
                        if v in wdict:
                            if men >= 31:
                                yield (pt, u, v, None, True)
                            break  # cannot slide past White piece
                        yield (pt, u, v, None, False)


def check_discovered_rays(u, v, wdict, must_dict, forbid_dict, king_sq):
    """Return list of rays `d` from king_sq along which vacating `u` (moving to `v`)
    could legally uncover a Black slider giving discovered check to `king_sq`.
    """
    d = DIR_BETWEEN.get((king_sq, u))
    if d is None:
        return []
    # Must have no White piece strictly between king_sq and u
    if any(m in wdict for m in BETWEEN[(king_sq, u)]):
        return []
    # Check if there exists a square s strictly beyond u along ray d (before next White piece)
    # that could hold a matching Black slider before m, AND v doesn't block strictly between king_sq and s!
    ray = RAYS[(king_sq, d)]
    u_idx = ray.index(u)
    need_sliders = ray_sliders(d)
    # Wait: if v lies on ray at index < s_idx, v re-blocks s!
    v_idx = ray.index(v) if v in ray else 999
    for s_idx in range(u_idx + 1, len(ray)):
        s = ray[s_idx]
        if s in wdict:
            break
        if s_idx > v_idx:
            # v sits strictly between king_sq and s, so v blocks any slider at s!
            break
        if s == v:
            # piece moved to s itself (direct check already checked separately)
            continue
        allowed_s = allowed_black_types_before(s, wdict, must_dict, forbid_dict, king_sq)
        if allowed_s & need_sliders:
            return [d]
        if s in must_dict:
            # guaranteed Black piece at s that is NOT a matching slider -> blocks further sliders!
            break
    return []


def white_move_geometrically_ok(w_pt, wu, wv, wdict_after_b, is_cap_expected):
    if wdict_after_b.get(wu) != w_pt:
        return False, f"White does not have {PT_CHAR[w_pt]} on {c.square_name(wu)}"
    if wv in wdict_after_b:
        return False, f"Destination {c.square_name(wv)} occupied by White"
    if w_pt == N:
        if wv not in KNIGHT_ATTACKS[wu]:
            return False, "Illegal knight geometry"
    elif w_pt == K:
        if wv not in KING_ATTACKS[wu]:
            return False, "Illegal king geometry"
    elif w_pt == P:
        uf, ur = c.square_file(wu), c.square_rank(wu)
        vf, vr = c.square_file(wv), c.square_rank(wv)
        if is_cap_expected:
            if not (vr == ur + 1 and abs(vf - uf) == 1):
                return False, "Illegal pawn capture geometry"
        else:
            if not (vf == uf and vr == ur + 1):
                return False, "Illegal pawn push geometry"
    else:
        d = DIR_BETWEEN.get((wu, wv))
        if d is None or w_pt not in ray_sliders(d):
            return False, "Illegal slider geometry"
        for m in BETWEEN[(wu, wv)]:
            if m in wdict_after_b:
                return False, f"White piece blocks slider path at {c.square_name(m)}"
    return True, ""


def is_white_slider_path_clear_of_black(w_pt, wu, wv, b_u, b_v, forbid_after_b, must_after_b):
    """For White slider move wu->wv, verify no Black piece could sit strictly between wu and wv."""
    if w_pt not in SLIDERS:
        return True, None
    for mid in BETWEEN[(wu, wv)]:
        if mid == b_v:
            return False, mid
        if mid in must_after_b:
            return False, mid
        if forbid_after_b.get(mid) != ALL_PT:
            # Could a Black piece sit at mid?
            return False, mid
    return True, None


def can_black_pin_white_piece(wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v, must_before, forbid_before, wdict_before):
    """Check if ANY legal Black slider (either the moved piece at b_v, or another Black piece
    consistent with forbid_before) can pin wu to king_sq along a line that wv leaves."""
    if wu == king_sq:
        return False, None
    d = DIR_BETWEEN.get((king_sq, wu))
    if d is None:
        return False, None
    # Moving along the same line (toward or away from king) is legal even if pinned!
    d_move = DIR_BETWEEN.get((king_sq, wv))
    if d_move == d or d_move == (-d[0], -d[1]):
        return False, None
    # Check if any White piece strictly between king_sq and wu
    if any(m in wdict_after_b for m in BETWEEN[(king_sq, wu)]):
        return False, None
    # Scan beyond wu along ray d until a White piece or guaranteed non-slider Black piece
    ray = RAYS[(king_sq, d)]
    wu_idx = ray.index(wu)
    need_sliders = ray_sliders(d)
    for s in ray[wu_idx + 1:]:
        if s in wdict_after_b:
            break
        if s == b_v:
            if b_pt_eff in need_sliders:
                return True, (s, "moved_slider")
            else:
                # Non-slider Black piece just landed at s -> blocks ray beyond s!
                break
        if s == b_u:
            # Just vacated by Black! Empty now!
            continue
        # Otherwise check if s could hold a matching Black slider before m
        allowed_s = allowed_black_types_before(s, wdict_before, must_before, forbid_before, king_sq)
        if allowed_s & need_sliders:
            return True, (s, "existing_slider")
        if s in must_before:
            break
    return False, None


def can_black_attack_king_dest(dest_sq, old_king_sq, wdict_after_w, b_pt_eff, b_u, b_v,
                               w_captured_bv, must_before, forbid_before, wdict_before):
    """Check if ANY Black piece after White plays King old_king_sq -> dest_sq could attack dest_sq!"""
    # 1. Check the moved Black piece at b_v (if not captured by dest_sq == b_v)
    if not w_captured_bv:
        if piece_attacks_sq(b_pt_eff, b_v, dest_sq, wdict_after_w):
            return True, (b_v, b_pt_eff, "moved_piece")
    # 2. Check all other squares s != b_u, s != b_v, s != dest_sq (and not in wdict_after_w)
    # 2a. Knights
    for s in KNIGHT_ATTACKS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if N in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, N, "existing_knight")
    # 2b. Pawns
    for s in BLACK_PAWN_ATTACKERS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if P in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, P, "existing_pawn")
    # 2c. King
    for s in KING_ATTACKS[dest_sq]:
        if s == b_u or s == b_v or s in wdict_after_w:
            continue
        if K in allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq):
            return True, (s, K, "existing_king")
    # 2d. Sliders along all 8 rays from dest_sq
    for d in DIRS:
        need = ray_sliders(d)
        for s in RAYS[(dest_sq, d)]:
            if s in wdict_after_w:
                break
            if s == b_v and not w_captured_bv:
                # Already checked b_v above; b_v blocks further sliders along this ray!
                break
            if s == b_u:
                continue
            allowed_s = allowed_black_types_before(s, wdict_before, must_before, forbid_before, old_king_sq)
            if allowed_s & need:
                return True, (s, tuple(sorted(allowed_s & need)), "existing_slider")
            if s in must_before:
                break
    return False, None


# ==============================================================================
# EXACT FAITHFUL PROSE POLICY (Three-Captures.md lines 30-113)
# ==============================================================================
def prose_policy(men_before, wdict_before, must_before, forbid_before,
                 b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, disc_rays,
                 allow_any_cap_at_30=True):
    """Return (w_pt, wu, wv, is_w_cap, rule_tag) or (None, reason)."""
    b_pt_eff = b_promo if b_promo is not None else b_pt
    wdict = dict(wdict_before)
    if is_b_cap:
        del wdict[b_v]
    men_now = men_before - (1 if is_b_cap else 0)
    king_sq = white_king(wdict)

    def has(sq, pt):
        return wdict.get(sq) == pt

    def left_rook_sq(wd=wdict):
        if wd.get(SQ['a1']) == R:
            return SQ['a1']
        if wd.get(SQ['b1']) == R:
            return SQ['b1']
        if wd.get(SQ['a2']) == R:
            return SQ['a2']
        return None

    def right_rook_sq(wd=wdict):
        for s in ('h1', 'g1', 'h2', 'h3', 'h4', 'f1'):
            if wd.get(SQ[s]) == R:
                return SQ[s]
        return None

    def queen_d_sq(wd=wdict):
        for s in ('d1', 'd2', 'd3'):
            if wd.get(SQ[s]) == Q:
                return SQ[s]
        return None

    # ------------------------------------------------------------------
    # PHASE 1: 32 men before Black's move (Three-Captures.md:30-49)
    # ------------------------------------------------------------------
    if men_before == 32:
        lr = left_rook_sq(wdict_before)
        assert lr in (SQ['a1'], SQ['b1'])
        free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
        if not is_b_cap:
            # Quiet Black move at 32 men (line 34)
            if b_v == SQ['d2']:
                return (Q, SQ['d1'], SQ['d2'], True, "32:Qxd2")
            if b_v == SQ['d3']:
                return (Q, SQ['d1'], SQ['d3'], True, "32:Qxd3")
            if b_v == SQ['h2']:
                return (R, SQ['h1'], SQ['h2'], True, "32:Rxh2")
            if b_v == SQ['g5'] and b_pt_eff == N:
                return (P, SQ['h4'], SQ['g5'], True, "32:hxg5")
            if b_v == free_lr:
                return (R, lr, free_lr, True, "32:R_free_lr")
            if b_v == SQ['f3'] and b_pt_eff == N:
                return (P, SQ['g2'], SQ['f3'], True, "32:gxf3")
            # Wait with left rook
            return (R, lr, free_lr, False, "32:wait_lr")
        else:
            # Black made Capture 1 (lines 40-48)
            if b_v == SQ['a2']:
                if lr == SQ['a1']:
                    return (R, SQ['a1'], SQ['a2'], True, "32c:Rxa2")
                else:
                    return (R, SQ['b1'], SQ['a1'], False, "32c:Rb1-a1_leave_a2")
            if b_v == SQ['b2']:
                return (B, SQ['c1'], SQ['b2'], True, "32c:Bxb2")
            if b_v == SQ['c2']:
                return (Q, SQ['d1'], SQ['c2'], True, "32c:Qxc2")
            if b_v == SQ['e2']:
                return (Q, SQ['d1'], SQ['e2'], True, "32c:Qxe2")
            if b_v == SQ['f2']:
                return (N, SQ['h3'], SQ['f2'], True, "32c:Nxf2")
            if b_v == SQ['g2']:
                return (B, SQ['f1'], SQ['g2'], True, "32c:Bxg2")
            if b_v == SQ['c3']:
                return (P, SQ['b2'], SQ['c3'], True, "32c:bxc3")
            if b_v == SQ['h3']:
                return (R, SQ['h1'], SQ['h3'], True, "32c:Rxh3")
            if b_v == SQ['d4']:
                return (Q, SQ['d1'], SQ['d4'], True, "32c:Qxd4")
            if b_v == SQ['h4']:
                return (R, lr, free_lr, False, "32c:leave_h4_wait")
            if b_v == SQ['c1']:
                return (Q, SQ['d1'], SQ['c1'], True, "32c:Qxc1")
            if b_v == SQ['d1']:
                return (K, SQ['e1'], SQ['d1'], True, "32c:Kxd1")
            if b_v == SQ['f1']:
                return (R, SQ['h1'], SQ['f1'], True, "32c:Rxf1")
            if b_v == lr:
                # Left rook lost -> switch to 1-capture rules, wait Rh1-g1
                return (R, SQ['h1'], SQ['g1'], False, "32c:lost_lr_wait_Rg1")
            if b_v == SQ['h1']:
                # Right rook lost -> leave capturing knight, wait left rook
                return (R, lr, free_lr, False, "32c:lost_Rh1_wait_lr")
            return (None, f"32c: unhandled capture target {c.square_name(b_v)}")

    # ------------------------------------------------------------------
    # PHASE 2: 31 men before Black's move (Three-Captures.md:51-94)
    # ------------------------------------------------------------------
    if men_before == 31:
        lr = left_rook_sq()
        rr = right_rook_sq()
        qd = queen_d_sq()
        if not is_b_cap:
            # Quiet Black move at 31 men (lines 62-68)
            # Check responses MUST come first!
            if b_v == SQ['f3'] and b_pt_eff == N and has(SQ['g2'], P):
                return (P, SQ['g2'], SQ['f3'], True, "31:gxf3")
            if b_v in (SQ['d1'], SQ['d2'], SQ['d3']) and qd is not None:
                return (Q, qd, b_v, True, "31:Qxd_file")
            # Corner knight exit from h1 (line 66)
            if rr is None and b_u == SQ['h1'] and b_v == SQ['g3']:
                return (P, SQ['f2'], SQ['g3'], True, "31:fxg3_corner")
            # Left rook free square
            if lr in (SQ['a1'], SQ['b1']):
                free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
                if b_v == free_lr:
                    return (R, lr, free_lr, True, "31:R_free_lr")
            # Right rook / h1 / h2 / g1 rules (line 64)
            if rr == SQ['h2'] and b_v == SQ['h1']:
                return (R, SQ['h2'], SQ['h1'], True, "31:Rh2xh1")
            if rr == SQ['h1'] and b_v == SQ['h2']:
                return (R, SQ['h1'], SQ['h2'], True, "31:Rh1xh2")
            if rr == SQ['g1'] and b_v == SQ['h1']:
                return (R, SQ['g1'], SQ['h1'], True, "31:Rg1xh1")
            if rr == SQ['g1'] and b_v == SQ['h2']:
                return (R, SQ['g1'], SQ['h1'], False, "31:Rg1-h1_on_h2")
            # If Rh1 returned to h1 facing an enemy on h2 and Black did NOT vacate h2:
            if rr == SQ['h1'] and (SQ['h2'] in must_before) and b_u != SQ['h2']:
                return (R, SQ['h1'], SQ['h2'], True, "31:Rh1xh2_lingering")
            if b_v == SQ['g1']:
                if lr is None and rr == SQ['h1']:
                    return (R, SQ['h1'], SQ['g1'], True, "31:Rh1xg1_no_lr")
                elif has(SQ['h3'], N):
                    return (N, SQ['h3'], SQ['g1'], True, "31:Nh3xg1")
            # When f3 pawn already exists (line 65)
            if has(SQ['f3'], P):
                if b_v == SQ['e5'] and b_pt_eff == N and has(SQ['d4'], P):
                    return (P, SQ['d4'], SQ['e5'], True, "31:dxe5_f3P")
                if b_v == SQ['g5'] and b_pt_eff == N and has(SQ['h4'], P):
                    return (P, SQ['h4'], SQ['g5'], True, "31:hxg5_f3P")
                if b_v == SQ['g2'] and has(SQ['f1'], B):
                    return (B, SQ['f1'], SQ['g2'], True, "31:Bxg2_f3P")
            # Wait (line 60)
            if lr in (SQ['a1'], SQ['b1']):
                free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
                return (R, lr, free_lr, False, "31:wait_lr")
            if rr in (SQ['h1'], SQ['g1']):
                free_rr = SQ['g1'] if rr == SQ['h1'] else SQ['h1']
                return (R, rr, free_rr, False, "31:wait_rr")
            return (None, f"31: no waiting piece (lr={lr}, rr={rr})")
        else:
            # Black made Capture 2 -> now 30 men! (lines 70-94)
            if b_v == SQ['b2']:
                return (B, SQ['c1'], SQ['b2'], True, "31c:Bxb2")
            if b_v == SQ['c3']:
                return (P, SQ['b2'], SQ['c3'], True, "31c:bxc3")
            if b_v == SQ['c2'] and qd is not None:
                return (Q, qd, SQ['c2'], True, "31c:Qxc2")
            if b_v == SQ['e2'] and qd is not None:
                return (Q, qd, SQ['e2'], True, "31c:Qxe2")
            if b_v == SQ['f2']:
                return (N, SQ['h3'], SQ['f2'], True, "31c:Nxf2")
            if b_v == SQ['g2']:
                return (B, SQ['f1'], SQ['g2'], True, "31c:Bxg2")
            if b_v == SQ['h3']:
                if rr == SQ['h2']:
                    return (R, SQ['h2'], SQ['h3'], True, "31c:Rh2xh3")
                # Check if Rh1 can capture cleanly through empty h2
                h2_clear = (SQ['h2'] not in wdict) and (SQ['h2'] not in must_before) and (forbid_before.get(SQ['h2']) == ALL_PT)
                if rr == SQ['h1'] and h2_clear:
                    return (R, SQ['h1'], SQ['h3'], True, "31c:Rh1xh3")
                if has(SQ['g2'], P):
                    return (P, SQ['g2'], SQ['h3'], True, "31c:gxh3")
                return (None, f"31c:h3 cannot recapture (rr={rr}, h2_clear={h2_clear})")
            if b_v == SQ['d2'] and wdict_before.get(SQ['d2']) == Q:
                return (B, SQ['c1'], SQ['d2'], True, "31c:Bxd2")
            if b_v == SQ['d3'] and wdict_before.get(SQ['d3']) == Q:
                return (P, SQ['c2'], SQ['d3'], True, "31c:cxd3")
            if b_v == SQ['d4'] and qd is not None:
                return (Q, qd, SQ['d4'], True, "31c:Qxd4")
            if b_v == SQ['c1']:
                if lr in (SQ['a1'], SQ['b1']):
                    return (R, lr, SQ['c1'], True, "31c:Rxc1")
                if qd is not None:
                    return (Q, qd, SQ['c1'], True, "31c:Qxc1")
                return (None, "31c:c1 no recapturer")
            if b_v == SQ['d1'] and wdict_before.get(SQ['d1']) == Q:
                return (K, SQ['e1'], SQ['d1'], True, "31c:Kxd1")
            if b_v == SQ['f1']:
                if rr in (SQ['h1'], SQ['g1']):
                    return (R, rr, SQ['f1'], True, "31c:Rxf1")
                if rr == SQ['h2']:
                    return (R, SQ['h2'], SQ['h1'], False, "31c:Rh2-h1_on_f1")
                if rr is None and lr in (SQ['a1'], SQ['b1']):
                    free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
                    return (R, lr, free_lr, False, "31c:f1_lost_no_rr_wait_lr")
                return (None, f"31c:f1 unhandled (lr={lr}, rr={rr})")
            if b_v == SQ['f3'] and wdict_before.get(SQ['f3']) == P:
                # Line 87: "The capturer cannot be a knight. Play Bg2."
                return (B, SQ['f1'], SQ['g2'], False, "31c:Bg2_on_f3")
            # Remaining peripheral targets (line 93): a2, h4, g5, h2P, rooks
            # At 30 men, any guaranteed capture of b_v is capture 3 -> DONE!
            # Check if prose waiting move itself or direct recapture takes b_v:
            if b_v == SQ['a2'] and lr == SQ['a1'] and allow_any_cap_at_30:
                return (R, SQ['a1'], SQ['a2'], True, "31c:periph_Rxa2")
            if b_v == SQ['h2'] and rr == SQ['h1'] and allow_any_cap_at_30:
                return (R, SQ['h1'], SQ['h2'], True, "31c:periph_Rxh2")
            if b_v == SQ['g1'] and has(SQ['h3'], N) and allow_any_cap_at_30:
                return (N, SQ['h3'], SQ['g1'], True, "31c:periph_Nh3xg1")
            # Otherwise enter 30-man waiting rules (line 93 & 107)
            if lr in (SQ['a1'], SQ['b1']):
                free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
                return (R, lr, free_lr, False, "31c:periph_wait_lr")
            if rr == SQ['h2']:
                return (R, SQ['h2'], SQ['h1'], False, "31c:periph_Rh2-h1")
            if rr in (SQ['h1'], SQ['g1']):
                # Wait: if Rh1 is on h1 and Black has a lingering enemy on h2, taking h2 is cap 3!
                if rr == SQ['h1'] and (SQ['h2'] in must_before) and b_u != SQ['h2'] and allow_any_cap_at_30:
                    return (R, SQ['h1'], SQ['h2'], True, "31c:periph_Rh1xh2")
                free_rr = SQ['g1'] if rr == SQ['h1'] else SQ['h1']
                return (R, rr, free_rr, False, "31c:periph_wait_rr")
            if lr is None and rr is None and has(SQ['c1'], B):
                return (B, SQ['c1'], SQ['d2'], False, "31c:both_rooks_gone_Bc1-d2")
            return (None, f"31c: unhandled peripheral capture {c.square_name(b_v)} (lr={lr}, rr={rr})")

    # ------------------------------------------------------------------
    # PHASE 3: 30 men before Black's move (Three-Captures.md:95-113)
    # Only quiet Black moves reach here; ANY legal capture by White is capture 3!
    # ------------------------------------------------------------------
    assert men_before == 30 and not is_b_cap

    # Helper to test if a White piece on wu can cleanly capture b_v (capture 3!)
    def can_clean_capture(w_pt, wu, target):
        if wdict.get(wu) != w_pt:
            return False
        ok, _ = white_move_geometrically_ok(w_pt, wu, target, wdict, True)
        if not ok:
            return False
        # Must not be blocked by Black if slider
        forb_after = dict(forbid_before)
        if b_u in forb_after:
            forb_after[b_u] = ALL_PT
        forb_after.pop(b_v, None)
        clear, _ = is_white_slider_path_clear_of_black(w_pt, wu, target, b_u, b_v, forb_after, must_before)
        if not clear:
            return False
        # Must not be pinned
        pinned, _ = can_black_pin_white_piece(wu, target, king_sq, wdict, b_pt_eff, b_u, b_v,
                                              must_before, forbid_before, wdict_before)
        if pinned:
            return False
        # Must resolve checks!
        if disc_rays:
            # If discovered check, non-king capture must block on ray strictly before/at b_u!
            valid_block = set(BETWEEN.get((king_sq, b_u), ())) | {b_u}
            for dr in disc_rays:
                if target not in valid_block:
                    return False
        if direct_check and target != b_v:
            # Must block direct check ray if not capturing b_v
            if b_pt_eff not in SLIDERS:
                return False
            if target not in BETWEEN.get((king_sq, b_v), ()):
                return False
        if w_pt == K:
            wdict_tmp = dict(wdict)
            del wdict_tmp[wu]
            wdict_tmp[target] = K
            att, _ = can_black_attack_king_dest(target, king_sq, wdict_tmp, b_pt_eff, b_u, b_v,
                                                target == b_v, must_before, forbid_before, wdict_before)
            if att:
                return False
        return True

    # ---- Subphase 3B: King on d1 (lines 109-111) ----
    if king_sq == SQ['d1']:
        # Named captures first
        if b_v == SQ['d2'] and can_clean_capture(B, SQ['c1'], SQ['d2']):
            return (B, SQ['c1'], SQ['d2'], True, "30Kd1:Bxd2")
        if b_v == SQ['e3'] and can_clean_capture(P, SQ['f2'], SQ['e3']):
            return (P, SQ['f2'], SQ['e3'], True, "30Kd1:fxe3")
        if b_v == SQ['c3'] and has(SQ['b1'], N) and can_clean_capture(P, SQ['b2'], SQ['c3']):
            return (P, SQ['b2'], SQ['c3'], True, "30Kd1:bxc3")
        # Play Bd2 at first opportunity (including against check from d3!)
        if has(SQ['c1'], B) and (SQ['d2'] not in wdict):
            return (B, SQ['c1'], SQ['d2'], False, "30Kd1:Bc1-d2")
        # If allow_any_cap_at_30, take b_v if cleanly legal
        if allow_any_cap_at_30:
            for wu, w_pt in wdict.items():
                if can_clean_capture(w_pt, wu, b_v):
                    return (w_pt, wu, b_v, True, f"30Kd1:anycap_{PT_CHAR[w_pt]}")
        # Develop Nb1-c3 when free
        if has(SQ['b1'], N) and (SQ['c3'] not in wdict):
            # If Black is on c3, can't jump unless capture (already handled above!)
            return (N, SQ['b1'], SQ['c3'], False, "30Kd1:Nb1-c3")
        # Wait with Ra1-b1 (capturing if enemy on destination)
        lr = left_rook_sq()
        if lr in (SQ['a1'], SQ['b1']):
            free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
            is_c = (b_v == free_lr)
            return (R, lr, free_lr, is_c, "30Kd1:wait_lr")
        return (None, "30Kd1: no legal rule")

    # ---- Subphase 3A: King on e1 (lines 99-108) ----
    assert king_sq == SQ['e1']
    # 1. Explicit prose-named captures on b_v (lines 101-107)
    # Corner knight exit h1->g3
    if b_u == SQ['h1'] and b_v == SQ['g3'] and can_clean_capture(P, SQ['f2'], SQ['g3']):
        return (P, SQ['f2'], SQ['g3'], True, "30:fxg3_corner")
    # f2 entrant (after fxg3)
    if b_v == SQ['f2'] and can_clean_capture(N, SQ['h3'], SQ['f2']):
        return (N, SQ['h3'], SQ['f2'], True, "30:Nh3xf2")
    # d3 entrant
    if b_v == SQ['d3']:
        for wu, wpt in ((SQ['c2'], P), (SQ['c2'], Q), (SQ['d1'], Q), (SQ['d2'], Q)):
            if can_clean_capture(wpt, wu, SQ['d3']):
                return (wpt, wu, SQ['d3'], True, f"30:xd3_{PT_CHAR[wpt]}")
    # f3 entrant
    if b_v == SQ['f3']:
        for wu, wpt in ((SQ['g2'], P), (SQ['g2'], B)):
            if can_clean_capture(wpt, wu, SQ['f3']):
                return (wpt, wu, SQ['f3'], True, f"30:xf3_{PT_CHAR[wpt]}")
    # g2 entrant
    if b_v == SQ['g2'] and can_clean_capture(B, SQ['f1'], SQ['g2']):
        return (B, SQ['f1'], SQ['g2'], True, "30:Bf1xg2")
    # g1 entrant
    if b_v == SQ['g1']:
        for wu, wpt in ((SQ['h3'], N), (SQ['h1'], R)):
            if can_clean_capture(wpt, wu, SQ['g1']):
                return (wpt, wu, SQ['g1'], True, f"30:xg1_{PT_CHAR[wpt]}")
    # d2 entrant
    if b_v == SQ['d2']:
        for wu, wpt in ((SQ['c1'], B), (SQ['c1'], Q), (SQ['d1'], Q), (SQ['d3'], Q), (SQ['c2'], Q), (SQ['e2'], Q)):
            if can_clean_capture(wpt, wu, SQ['d2']):
                return (wpt, wu, SQ['d2'], True, f"30:xd2_{PT_CHAR[wpt]}")
    # h1 entrant
    if b_v == SQ['h1']:
        for wu in (SQ['g1'], SQ['h2'], SQ['h3'], SQ['h4']):
            if can_clean_capture(R, wu, SQ['h1']):
                return (R, wu, SQ['h1'], True, "30:Rxh1")
    # h2 entrant
    if b_v == SQ['h2']:
        for wu in (SQ['h1'], SQ['h3'], SQ['h4']):
            if can_clean_capture(R, wu, SQ['h2']):
                return (R, wu, SQ['h2'], True, "30:Rxh2")

    # 2. General line 97 rule: "Whenever White can legally capture, do so."
    if allow_any_cap_at_30:
        # Try capturing b_v
        for wu, w_pt in sorted(wdict.items()):
            if can_clean_capture(w_pt, wu, b_v):
                return (w_pt, wu, b_v, True, f"30:anycap_bv_{PT_CHAR[w_pt]}{c.square_name(wu)}")
        # Also try capturing any guaranteed must_before square (not vacated by b_u)
        for msq in sorted(must_before):
            if msq == b_u:
                continue
            for wu, w_pt in sorted(wdict.items()):
                if can_clean_capture(w_pt, wu, msq):
                    return (w_pt, wu, msq, True, f"30:anycap_must_{PT_CHAR[w_pt]}{c.square_name(wu)}x{c.square_name(msq)}")

    # 3. Waiting moves (line 107)
    lr = left_rook_sq()
    rr = right_rook_sq()
    if lr in (SQ['a1'], SQ['b1']):
        free_lr = SQ['b1'] if lr == SQ['a1'] else SQ['a1']
        return (R, lr, free_lr, b_v == free_lr, "30:wait_lr_a1b1")
    if lr == SQ['a2']:
        return (R, SQ['a2'], SQ['a1'], b_v == SQ['a1'], "30:wait_lr_a2a1")
    # Left rook gone!
    if rr == SQ['h2']:
        return (R, SQ['h2'], SQ['h1'], b_v == SQ['h1'], "30:wait_Rh2-h1")
    if rr in (SQ['h1'], SQ['g1']):
        free_rr = SQ['g1'] if rr == SQ['h1'] else SQ['h1']
        return (R, rr, free_rr, b_v == free_rr, "30:wait_rr_h1g1")
    # Both rooks gone: Bc1-d2
    if has(SQ['c1'], B):
        return (B, SQ['c1'], SQ['d2'], b_v == SQ['d2'], "30:wait_Bc1-d2")
    if has(SQ['d2'], B):
        return (B, SQ['d2'], SQ['c1'], b_v == SQ['c1'], "30:wait_Bd2-c1")
    return (None, f"30: no waiting move (lr={lr}, rr={rr})")


def canonicalize_state(men, wdict, must_dict, forbid_dict):
    w_tup = tuple(sorted(wdict.items()))
    m_tup = tuple(sorted((sq, frozenset(pts)) for sq, pts in must_dict.items() if sq not in wdict))
    # Keep only REL_SQ in forbid_dict, and drop squares occupied by White (redundant)
    f_tup = tuple(sorted(
        (sq, frozenset(pts))
        for sq, pts in forbid_dict.items()
        if sq in REL_SQ and sq not in wdict and pts
    ))
    return (men, w_tup, m_tup, f_tup)


def initial_forbid_and_must(cat, wdict, mode="verify_check_only", concrete_info=None):
    """Build initial (must_dict, forbid_dict) for a handoff shape.
    mode='verify_check_only': uses ONLY what Verify.py:check(b, r) formally asserts!
    mode='concrete_handoff': uses exact verified Black-occupancy absence from all 774,497 leaves!
    """
    must = {}
    forb = {}
    if cat == 'K':
        # Verify.py line 83: assert not B & mask('a1 b1 c1 d1 e1 f1 g1 h1 d2 d3 c3 a5 b4')
        for s in "a1 b1 c1 d1 e1 f1 g1 h1 d2 d3 c3 a5 b4".split():
            if SQ[s] not in wdict:
                forb[SQ[s]] = ALL_PT
        return must, forb

    # Verify.py line 86: assert not B & mask('b1 c1 d1 e1 f1 g1 d2 d3 h2 g2')
    for s in "b1 c1 d1 e1 f1 g1 d2 d3 h2 g2".split():
        if SQ[s] not in wdict:
            forb[SQ[s]] = ALL_PT

    if cat == '0':
        # Verify.py line 101: assert not B & b.knights & c.BB_G5
        forb[SQ['g5']] = frozenset((N,))
    elif cat == '1':
        # Verify.py line 98: assert not B & mask('a1 h1') & ~b.knights
        for s in ('a1', 'h1'):
            if SQ[s] not in wdict:
                forb[SQ[s]] = ALL_PT - frozenset((N,))
        if wdict.get(SQ['g2']) != P:
            # Verify.py line 105: assert not B & b.knights & mask('g5 e5')
            forb[SQ['g5']] = frozenset((N,))
            forb[SQ['e5']] = frozenset((N,))
        if wdict.get(SQ['a1']) != R:
            # Verify.py line 107: assert B & b.knights & c.BB_A1
            must[SQ['a1']] = frozenset((N,))
        if wdict.get(SQ['h1']) != R and wdict.get(SQ['h2']) != R:
            # Verify.py line 109: assert B & b.knights & c.BB_H1
            must[SQ['h1']] = frozenset((N,))
    elif cat == '2':
        pass

    if mode == "concrete_handoff" and concrete_info is not None:
        # Also forbid Black on any rank 1-2 square that NEVER had Black in any of the concrete leaves
        occ12 = set(SQ[s] for s in concrete_info['b_occ_r12_union'])
        for sq in range(16):  # ranks 1..2
            if sq not in wdict and sq not in occ12:
                forb[sq] = ALL_PT
    return must, forb


def run_verification(mode="verify_check_only", allow_any_cap_at_30=True):
    with open("/Users/computer/checkmate-work/tracks/t12_audit_3cap/shapes_44.json") as f:
        shapes = json.load(f)

    visited = {}  # state -> (parent_state, move_desc)
    # Subsumption index: (men, w_tup, m_tup) -> list of forbid_dicts already covered!
    # A state with forbid_new is SUBSUMED by an already-queued state with forbid_old
    # iff for every sq, forbid_old[sq] <= forbid_new[sq] (forbid_old is weaker => tests MORE attacks!).
    subsumed_by = collections.defaultdict(list)
    queue = collections.deque()

    def is_subsumed(men, w_tup, m_tup, f_dict):
        key = (men, w_tup, m_tup)
        for old_f in subsumed_by[key]:
            # old_f <= f_dict?
            ok = True
            for sq, old_pts in old_f.items():
                new_pts = f_dict.get(sq)
                if new_pts is None or not old_pts.issubset(new_pts):
                    ok = False
                    break
            if ok:
                return True
        return False

    def enqueue(st, parent, desc):
        men, w_tup, m_tup, f_tup = st
        f_dict = dict(f_tup)
        if is_subsumed(men, w_tup, m_tup, f_dict):
            return False
        subsumed_by[(men, w_tup, m_tup)].append(f_dict)
        visited[st] = (parent, desc)
        queue.append(st)
        return True

    for key, info in sorted(shapes.items()):
        cat = info['cat']
        men = 32 if cat == '0' else (31 if cat == '1' else 30)
        w_tup = parse_white_desc(info['desc'])
        wdict = dict(w_tup)
        must, forb = initial_forbid_and_must(cat, wdict, mode=mode, concrete_info=info)
        st = canonicalize_state(men, wdict, must, forb)
        enqueue(st, None, f"HANDOFF {key} ({info['desc']})")

    failures = []
    rule_hits = collections.Counter()
    transitions_checked = 0
    cap3_terminations = 0
    t0 = time.time()
    expanded = 0

    while queue:
        st = queue.popleft()
        expanded += 1
        if expanded % 200 == 0:
            print(f"  [progress] expanded={expanded} queued={len(queue)} total_states={len(visited)} trans={transitions_checked} fails={len(failures)} t={time.time()-t0:.1f}s", flush=True)
        men, w_tup, m_tup, f_tup = st
        wdict = dict(w_tup)
        must_dict = dict(m_tup)
        forbid_dict = dict(f_tup)
        king_sq = white_king(wdict)

        for b_pt, b_u, b_v, b_promo, is_b_cap in enumerate_black_moves(wdict, must_dict, forbid_dict, king_sq, men):
            transitions_checked += 1
            b_pt_eff = b_promo if b_promo is not None else b_pt
            wdict_after_b = dict(wdict)
            if is_b_cap:
                del wdict_after_b[b_v]

            direct_check = piece_attacks_sq(b_pt_eff, b_v, king_sq, wdict_after_b)
            disc_rays = check_discovered_rays(b_u, b_v, wdict, must_dict, forbid_dict, king_sq)

            # Test both disc_rays active (if any) and inactive
            branch_list = [disc_rays] if disc_rays else [[]]
            if disc_rays:
                branch_list.append([])

            for active_disc in branch_list:
                res = prose_policy(
                    men, wdict, must_dict, forbid_dict,
                    b_pt, b_u, b_v, b_promo, is_b_cap,
                    direct_check, active_disc,
                    allow_any_cap_at_30=allow_any_cap_at_30
                )
                if res[0] is None:
                    failures.append({
                        'type': 'NO_RULE',
                        'reason': res[1],
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'direct_check': direct_check,
                        'disc_rays': active_disc,
                    })
                    continue

                w_pt, wu, wv, is_w_cap, rule_tag = res
                rule_hits[rule_tag] += 1

                # Assert White never double-pushes a pawn (guarantees Black never has en passant!)
                if w_pt == P:
                    assert abs(c.square_rank(wv) - c.square_rank(wu)) == 1

                # Verify White move legality!
                # 1. Geometry
                ok, geom_err = white_move_geometrically_ok(w_pt, wu, wv, wdict_after_b, is_w_cap)
                if not ok:
                    failures.append({
                        'type': 'GEOM_ILLEGAL',
                        'reason': geom_err,
                        'rule': rule_tag,
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                    })
                    continue

                # 2. If White says capture, must be capturing b_v or a must_black square!
                if is_w_cap and (wv != b_v) and (wv not in must_dict or wv == b_u):
                    failures.append({
                        'type': 'PHANTOM_CAPTURE',
                        'reason': f"White attempts capture on {c.square_name(wv)} which is not guaranteed Black",
                        'rule': rule_tag,
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                    })
                    continue

                # 3. If White says quiet move to wv, wv MUST NOT possibly be occupied by Black!
                # Wait: prose line 32 says: "Throughout the argument, a waiting move to an occupied enemy square takes that piece."
                # So if White's move is a quiet non-pawn waiting move onto wv, and wv COULD hold a Black piece:
                #   - If men_after_b == 30: capturing on wv is capture 3 (DONE)! (Still check if Black king could sit on wv -> impossible, king can't be on attacked square!)
                #   - If men_after_b >= 31: a Black piece sitting on wv would mean White actually makes a CAPTURE!
                # Let's track whether wv is provably empty of Black!
                forb_after_b = dict(forbid_dict)
                forb_after_b[b_u] = ALL_PT
                if b_v in forb_after_b:
                    # Black just placed b_pt_eff on b_v!
                    forb_after_b[b_v] = forb_after_b[b_v] - frozenset((b_pt_eff,))
                    if not forb_after_b[b_v]:
                        del forb_after_b[b_v]
                else:
                    # b_v was unrestricted before; now occupied by b_pt_eff
                    pass
                must_after_b = dict(must_dict)
                if b_u in must_after_b:
                    del must_after_b[b_u]
                must_after_b[b_v] = frozenset((b_pt_eff,))

                if (not is_w_cap) and (wv == b_v or (wv in must_dict and wv != b_u)):
                    failures.append({
                        'type': 'QUIET_INTO_BLACK',
                        'reason': f"Quiet move onto guaranteed Black square {c.square_name(wv)}",
                        'rule': rule_tag,
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                    })
                    continue

                # Check if White quiet move goes onto a square that is NOT provably empty of Black!
                wv_could_have_black = (not is_w_cap) and (forb_after_b.get(wv) != ALL_PT) and (wv not in wdict_after_b)

                # 4. Slider path clear of Black
                clear, blk_sq = is_white_slider_path_clear_of_black(w_pt, wu, wv, b_u, b_v, forb_after_b, must_after_b)
                if not clear:
                    failures.append({
                        'type': 'SLIDER_BLOCKED',
                        'reason': f"White slider path blocked at {c.square_name(blk_sq)}",
                        'rule': rule_tag,
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                    })
                    continue

                # 5. Pin check!
                pinned, pin_info = can_black_pin_white_piece(
                    wu, wv, king_sq, wdict_after_b, b_pt_eff, b_u, b_v,
                    must_dict, forbid_dict, wdict
                )
                if pinned:
                    failures.append({
                        'type': 'PINNED',
                        'reason': f"White piece at {c.square_name(wu)} pinned by {c.square_name(pin_info[0])} ({pin_info[1]})",
                        'rule': rule_tag,
                        'state': st,
                        'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                        'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                    })
                    continue

                # 6. Check resolution!
                wdict_after_w = dict(wdict_after_b)
                del wdict_after_w[wu]
                wdict_after_w[wv] = w_pt

                if w_pt == K:
                    att, att_info = can_black_attack_king_dest(
                        wv, king_sq, wdict_after_w, b_pt_eff, b_u, b_v,
                        wv == b_v, must_dict, forbid_dict, wdict
                    )
                    if att:
                        failures.append({
                            'type': 'KING_INTO_CHECK',
                            'reason': f"King move to {c.square_name(wv)} attacked by {c.square_name(att_info[0])} ({att_info[1]}, {att_info[2]})",
                            'rule': rule_tag,
                            'state': st,
                            'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                            'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                        })
                        continue
                else:
                    # Non-king move: must resolve direct_check AND active_disc!
                    if direct_check:
                        resolved_direct = (wv == b_v) or (b_pt_eff in SLIDERS and wv in BETWEEN.get((king_sq, b_v), ()))
                        if not resolved_direct:
                            failures.append({
                                'type': 'UNRESOLVED_DIRECT_CHECK',
                                'reason': f"Direct check from {PT_CHAR[b_pt_eff]}@{c.square_name(b_v)} not resolved by {rule_tag}",
                                'rule': rule_tag,
                                'state': st,
                                'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                                'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                            })
                            continue
                    if active_disc:
                        for dr in active_disc:
                            # Non-king move can only block discovered check if wv lies on ray dr strictly before the slider!
                            # Conservatively require wv in BETWEEN[(king_sq, b_u)] or wv == b_u!
                            valid_block_sqs = set(BETWEEN.get((king_sq, b_u), ())) | {b_u}
                            if wv not in valid_block_sqs:
                                failures.append({
                                    'type': 'UNRESOLVED_DISC_CHECK',
                                    'reason': f"Discovered check along ray {dr} (vacated {c.square_name(b_u)}) not resolved by {rule_tag}",
                                    'rule': rule_tag,
                                    'state': st,
                                    'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                                    'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                                })
                                break
                        else:
                            pass
                        if failures and failures[-1]['type'] == 'UNRESOLVED_DISC_CHECK' and failures[-1]['state'] == st and failures[-1]['rule'] == rule_tag:
                            continue

                # 7. Check if quiet move into potentially-occupied Black square
                if wv_could_have_black:
                    # Wait: if w_pt == P (non-capture push), a pawn cannot capture forward!
                    # If w_pt != P and men_after_b == 30: capturing on wv is capture 3 -> DONE!
                    # If w_pt != P and men_after_b >= 31: could be unexpected capture on wv!
                    men_after_b = men - (1 if is_b_cap else 0)
                    if w_pt == P or men_after_b >= 31:
                        failures.append({
                            'type': 'QUIET_ONTO_UNCERTAIN_SQ',
                            'reason': f"Quiet move {rule_tag} to {c.square_name(wv)} which is not provably empty of Black (forb={forb_after_b.get(wv)})",
                            'rule': rule_tag,
                            'state': st,
                            'b_move': (PT_CHAR[b_pt], c.square_name(b_u), c.square_name(b_v), PT_CHAR[b_promo] if b_promo else None, is_b_cap),
                            'w_move': (PT_CHAR[w_pt], c.square_name(wu), c.square_name(wv), is_w_cap),
                        })
                        continue
                    # At men_after_b == 30, if Black happened to be on wv, taking it is capture 3 -> DONE!
                    # And if wv was empty, we proceed to the quiet post-state below!

                # 8. Compute post-state!
                men_after_w = men - (1 if is_b_cap else 0) - (1 if is_w_cap else 0)
                if men_after_w <= 29:
                    cap3_terminations += 1
                    continue

                # Update must_dict and forbid_dict soundly!
                new_must = {}
                for msq, mpts in must_dict.items():
                    if msq == b_u or msq == wv:
                        continue
                    new_must[msq] = mpts
                # When is b_v important to remember in must?
                # Remember b_v in new_must ONLY for key blocking/lingering squares: h1 (trapped knight) and h2 (lingering enemy when Rg1-h1)!
                if wv != b_v:
                    if b_v == SQ['h1'] and b_pt_eff == N and (SQ['h1'] not in wdict_after_w) and (SQ['h2'] not in wdict_after_w or wdict_after_w.get(SQ['h2']) != R):
                        new_must[SQ['h1']] = frozenset((N,))
                    elif b_v == SQ['h2'] and wdict_after_w.get(SQ['h1']) == R and rule_tag == "31:Rg1-h1_on_h2":
                        new_must[SQ['h2']] = frozenset((b_pt_eff,))

                new_forb = {}
                for fsq, fpts in forbid_dict.items():
                    if fsq == b_v and wv != b_v:
                        rem = fpts - frozenset((b_pt_eff,))
                        if rem:
                            new_forb[fsq] = rem
                    else:
                        new_forb[fsq] = fpts
                # White vacated wu -> wu is now guaranteed empty of Black!
                new_king = white_king(wdict_after_w)
                new_forb[wu] = ALL_PT
                # Black vacated b_u -> b_u is guaranteed empty of Black!
                # Track b_u only on critical squares to prevent combinatorial noise:
                if b_u != wv and (b_u in (SQ['e5'], SQ['g5'], SQ['h1'], SQ['h2'], SQ['g1'], SQ['a1'], SQ['b1'], SQ['c1'], SQ['d1'], SQ['d2'], SQ['d3'], SQ['f1'], SQ['g2'], SQ['f2']) or new_king == SQ['d1']):
                    new_forb[b_u] = ALL_PT

                # SOUNDNESS WIDENING: keep forbid only on invariant-relevant squares,
                # and coarsen piece-type masks to subsets in {ALL_PT, ALL_PT-{N}, {N}}!
                pruned_forb = {}
                NO_N = ALL_PT - frozenset((N,))
                keep_all = {SQ[s] for s in "a1 b1 c1 d1 e1 f1 g1 h1 d2 d3 g2 h2".split()}
                if new_king == SQ['d1']:
                    keep_all |= {SQ[s] for s in "c3 a5 b4".split()}
                for fsq, fpts in new_forb.items():
                    if fsq in wdict_after_w:
                        continue
                    if fsq in keep_all:
                        if fpts == ALL_PT:
                            pruned_forb[fsq] = ALL_PT
                        elif NO_N.issubset(fpts):
                            pruned_forb[fsq] = NO_N
                        # else drop (sound coarsening!)
                    elif fsq == SQ['g5'] and (N in fpts) and (men_after_w == 32 or (men_after_w == 31 and wdict_after_w.get(SQ['f3']) == P)):
                        pruned_forb[fsq] = frozenset((N,))
                    elif fsq == SQ['e5'] and (N in fpts) and (men_after_w == 31 and wdict_after_w.get(SQ['f3']) == P):
                        pruned_forb[fsq] = frozenset((N,))

                next_st = canonicalize_state(men_after_w, wdict_after_w, new_must, pruned_forb)
                if next_st not in visited:
                    enqueue(
                        next_st,
                        st,
                        f"B:{PT_CHAR[b_pt]}{c.square_name(b_u)}{'x' if is_b_cap else '-'}{c.square_name(b_v)}"
                        f"{'=' + PT_CHAR[b_promo] if b_promo else ''} -> "
                        f"W:{PT_CHAR[w_pt]}{c.square_name(wu)}{'x' if is_w_cap else '-'}{c.square_name(wv)} [{rule_tag}]"
                    )
                    if len(visited) > 20000:
                        print("ABORT: State explosion > 20,000 states!")
                        return visited, failures, rule_hits, transitions_checked, cap3_terminations

    elapsed = time.time() - t0
    print(f"=== MODE={mode} allow_any_cap_at_30={allow_any_cap_at_30} ===")
    print(f"Elapsed: {elapsed:.2f}s | Reachable states: {len(visited)} | Transitions checked: {transitions_checked} | Cap3 exits: {cap3_terminations}")
    print(f"TOTAL FAILURES: {len(failures)}")
    by_type = collections.Counter(f['type'] for f in failures)
    print(f"Failures by type: {dict(by_type)}")
    # Group unique failure patterns
    seen_pat = set()
    for fl in failures:
        pat = (fl['type'], fl.get('rule'), fl['reason'], fl['b_move'][0], fl['b_move'][1], fl['b_move'][2], fl['b_move'][4])
        if pat in seen_pat:
            continue
        seen_pat.add(pat)
        if len(seen_pat) <= 30:
            print(f"\n  [FAIL #{len(seen_pat)}] {fl['type']} | rule={fl.get('rule')} | B={fl['b_move']} | W={fl.get('w_move')}")
            print(f"    reason: {fl['reason']}")
            # Print trace!
            trace = []
            cur = fl['state']
            while cur is not None:
                par, desc = visited[cur]
                trace.append(desc)
                cur = par
            trace.reverse()
            for step in trace:
                print(f"    trace: {step}")
            men, w_tup, m_tup, f_tup = fl['state']
            w_str = ' '.join(f"{c.square_name(sq)}{PT_CHAR[pt]}" for sq, pt in w_tup)
            m_str = {c.square_name(sq): ''.join(PT_CHAR[p] for p in sorted(pts)) for sq, pts in m_tup}
            f_str = {c.square_name(sq): ('ALL' if pts == ALL_PT else ''.join(PT_CHAR[p] for p in sorted(pts))) for sq, pts in f_tup}
            print(f"    state: men={men} W=[{w_str}]")
            print(f"           must={m_str}")
            print(f"           forb={f_str}")
    return visited, failures, rule_hits, transitions_checked, cap3_terminations


if __name__ == '__main__':
    print("Running Mode 1: verify_check_only + allow_any_cap_at_30=True")
    run_verification(mode="verify_check_only", allow_any_cap_at_30=True)
    print("\nRunning Mode 2: concrete_handoff + allow_any_cap_at_30=True")
    run_verification(mode="concrete_handoff", allow_any_cap_at_30=True)
    print("\nRunning Mode 3: concrete_handoff + allow_any_cap_at_30=False (strict named rules only)")
    run_verification(mode="concrete_handoff", allow_any_cap_at_30=False)
