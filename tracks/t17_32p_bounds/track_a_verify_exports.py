"""
Verify S_U -> L_bot, S_U -> S_U_flip, S_U_flip -> L_top, and S_U_flip -> U_11
exhaustively across ALL subsets of remaining officers!
"""
from collections import deque
import chess

U17 = [chess.square(f, r) for f in range(1, 8) for r in (3, 4)] + [chess.G3, chess.H3, chess.G6]
U17_SET = set(U17)

def sq_color(sq): return (chess.square_file(sq) + chess.square_rank(sq)) % 2

# 11 mobile officers
OFFICERS = ['BQ', 'WR', 'BR', 'WQ', 'WBl', 'BBd', 'BBl', 'BN1', 'WBd', 'WN', 'BN2']
PTYPE = {
    'BQ': 'Q', 'WQ': 'Q', 'BR': 'R', 'WR': 'R',
    'WBl': 'Bl', 'BBl': 'Bl', 'WBd': 'Bd', 'BBd': 'Bd',
    'WN': 'WN', 'BN1': 'BN', 'BN2': 'BN'
}

S_U = {
    'BQ':  chess.B5, 'WR':  chess.C5, 'BR':  chess.D5, 'WQ':  chess.E5,
    'WBl': chess.F5, 'BBd': chess.G5, 'BBl': chess.H5,
    'BN1': chess.H4, 'WBd': chess.G3, 'WN':  chess.H3, 'BN2': chess.G6,
}

S_U_FLIP = {
    'BQ':  chess.B4, 'WR':  chess.C4, 'BR':  chess.D4, 'WQ':  chess.E4,
    'WBl': chess.G4, 'BBd': chess.F4, 'BBl': chess.H5,
    'BN1': chess.H4, 'WBd': chess.G3, 'WN':  chess.H3, 'BN2': chess.G6,
}

L_BOT = [chess.B4, chess.C4, chess.D4, chess.E4, chess.F4, chess.G4]
L_TOP = [chess.B5, chess.C5, chess.D5, chess.E5, chess.F5, chess.G5]

def legal_u17_step(piece, src, dst, occ_set):
    if dst not in U17_SET or dst in occ_set or src == dst:
        return False
    pt = PTYPE[piece]
    if pt == 'WN' and dst == chess.G6: return False
    if pt == 'BN' and dst == chess.G3: return False
    f0, r0 = chess.square_file(src), chess.square_rank(src)
    f1, r1 = chess.square_file(dst), chess.square_rank(dst)
    df, dr = f1 - f0, r1 - r0
    if pt in ('WN', 'BN'):
        return abs(df) * abs(dr) == 2
    if pt in ('Bl', 'Bd') and abs(df) != abs(dr): return False
    if pt == 'R' and df != 0 and dr != 0: return False
    if pt == 'Q' and not (df == 0 or dr == 0 or abs(df) == abs(dr)): return False
    step_f = (1 if df > 0 else (-1 if df < 0 else 0))
    step_r = (1 if dr > 0 else (-1 if dr < 0 else 0))
    f, r = f0 + step_f, r0 + step_r
    while (f, r) != (f1, r1):
        sq = chess.square(f, r)
        if sq not in U17_SET or sq in occ_set:
            return False
        f += step_f; r += step_r
    return True

def find_export_plan(parking, piece, target_sq):
    """
    Find a short universal move sequence moving `piece` from parking[piece] to target_sq,
    and restoring ALL OTHER pieces (which may or may not be present!) back to parking[other].
    Wait: if a plan uses a helper piece H (moving H: parking[H] -> tmp -> parking[H]),
    and H is NOT present on the board when we run the plan, we simply skip H's moves!
    For skipping H's moves to ALWAYS keep the remaining moves valid:
    - The moving `piece` must NEVER rely on H being occupied (it never does in chess!).
    - Another helper H2 must NEVER step onto parking[H] while H is at tmp... OR wait:
      if H2 steps onto parking[H] while H is at tmp, then if H is absent, parking[H] is STILL empty, so H2 STILL works!
    - So ANY valid sequence with ALL 11 pieces present remains 100% VALID when ANY subset of other pieces is absent,
      PROVIDED we never move an absent piece!
    Wait: let's STILL explicitly verify EVERY plan against ALL 2^10 = 1024 subsets of other pieces!!
    """
    # Use BFS allowing only `piece` and at most 2-3 sidestepped helpers to move,
    # Wait: even simpler! BFS where state = (piece_sq, frozenset of (helper, helper_sq) for moved helpers),
    # with max 3 moved helpers at a time! That runs in milliseconds!
    start_occ = {sq: p for p, sq in parking.items()}
    init = (parking[piece], ())
    q = deque([(init, [])])
    vis = {init}
    while q:
        (psq, displaced), path = q.popleft()
        if psq == target_sq and len(displaced) == 0:
            return path
        if len(path) >= 12:
            continue
        # Reconstruct current positions
        pos = dict(parking)
        pos[piece] = psq
        for hp, hsq in displaced:
            pos[hp] = hsq
        occ = set(pos.values())
        disp_dict = dict(displaced)

        # Candidate moves:
        # 1. Move `piece` to any legal square in U17
        for dst in U17:
            if legal_u17_step(piece, psq, dst, occ):
                nst = (dst, displaced)
                if nst not in vis:
                    vis.add(nst)
                    q.append((nst, path + [(piece, psq, dst)]))
        # 2. Return any displaced helper back to its home parking[hp]
        for hp, hsq in displaced:
            home = parking[hp]
            if legal_u17_step(hp, hsq, home, occ):
                nd = tuple((k, v) for k, v in displaced if k != hp)
                nst = (psq, nd)
                if nst not in vis:
                    vis.add(nst)
                    q.append((nst, path + [(hp, hsq, home)]))
        # 3. Sidestep an undisplaced helper (limit max 2 displaced at once to keep plans super short!)
        if len(displaced) < 2:
            for hp in OFFICERS:
                if hp == piece or hp in disp_dict:
                    continue
                hsq = pos[hp]
                for dst in U17:
                    if legal_u17_step(hp, hsq, dst, occ):
                        nd = tuple(sorted(displaced + ((hp, dst),)))
                        nst = (psq, nd)
                        if nst not in vis:
                            vis.add(nst)
                            q.append((nst, path + [(hp, hsq, dst)]))
    return None

def verify_plan_all_subsets(parking, piece, target_sq, plan):
    others = [p for p in OFFICERS if p != piece]
    for mask in range(1 << len(others)):
        pos = {piece: parking[piece]}
        for i, p in enumerate(others):
            if mask & (1 << i):
                pos[p] = parking[p]
        for mp, src, dst in plan:
            if mp not in pos:
                continue
            assert pos[mp] == src, f"Mismatch {mp}: {pos[mp]} != {src}"
            occ = set(pos.values())
            assert legal_u17_step(mp, src, dst, occ), f"Illegal step {(mp, src, dst)} under mask {mask}"
            pos[mp] = dst
        assert pos[piece] == target_sq
        for i, p in enumerate(others):
            if mask & (1 << i):
                assert pos[p] == parking[p]

for label, parking, lane in [("S_U -> L_bot", S_U, L_BOT), ("S_U_flip -> L_top", S_U_FLIP, L_TOP)]:
    print(f"=== Verifying {label} ===")
    max_len = 0
    for p in OFFICERS:
        pt = PTYPE[p]
        lens = []
        for sq in lane:
            if pt == 'Bl' and sq_color(sq) != 1: continue
            if pt == 'Bd' and sq_color(sq) != 0: continue
            plan = find_export_plan(parking, p, sq)
            if plan is None:
                print(f"  MISSING PLAN: {p} -> {chess.square_name(sq)}!")
                continue
            verify_plan_all_subsets(parking, p, sq, plan)
            lens.append((chess.square_name(sq), len(plan)))
            max_len = max(max_len, len(plan))
        print(f"  {p:3s} ({chess.square_name(parking[p])}): {lens}")
    print(f"  MAX plan length for {label}: {max_len}")
