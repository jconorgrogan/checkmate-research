#!/usr/bin/env python3
"""
Step 1 Diagnostic for SA-25 (32-Piece Unconditional FIDE Quiet-Diameter Closer):
1. Enumerate ALL valid 32-piece boundary pawn configurations (tag, z, E).
2. For each (tag, z, E), determine:
   - exact set of mobile pieces (Upper & Lower),
   - whether Upper can castle during the quiet epoch Q,
   - EVERY square with knight-degree 0 or 1 (trapped squares & sole-exit traps!),
   - whether any piece other than a knight can be trapped in a disconnected component.
3. Also audit ALL 14 dests x 9 tags for exact worst clock_new at s_home(z, E, tag),
   and inspect the 11 failed walks from SA-6's verify_f3_exact.py.
"""
import itertools
from collections import defaultdict, deque
import chess

assert __debug__

# Upper = Black (rank 7->6/5), Lower = White (rank 2->3)
# Tag = (u, l) in {0,1,2}^2: 0=no castle, 1=queenside (a-rook), 2=kingside (h-rook)
DESTS = list(range(32, 40)) + list(range(41, 47))  # a5..h5 (32..39), b6..g6 (41..46)


def make_base_board(u_tag: int, l_tag: int, z: int, e_mask: int) -> chess.Board | None:
    """
    e_mask bits:
      0: a7->a6 (Upper a-pawn)
      1: h7->h6 (Upper h-pawn)
      2: f7->f6 (Upper f-pawn, allowed ONLY if u_tag != 0)
      3: a2->a3 (Lower a-pawn)
      4: h2->h3 (Lower h-pawn)
      5: f2->f3 (Lower f-pawn, allowed ONLY if l_tag != 0)
    z: boundary pawn dest of Upper in DESTS (cannot be f6 if u_tag != 0).
    """
    if z == chess.F6 and u_tag != 0:
        return None
    if (e_mask & 4) and (u_tag == 0 or z in (chess.F5, chess.F6)):
        return None
    if (e_mask & 1) and z == chess.A5:
        return None
    if (e_mask & 2) and z == chess.H5:
        return None
    if (e_mask & 32) and l_tag == 0:
        return None

    b = chess.Board()
    # Move Upper boundary pawn to z
    orig_p = (z % 8) + 48
    p = b.remove_piece_at(orig_p)
    assert p == chess.Piece(chess.PAWN, chess.BLACK)
    b.set_piece_at(z, p)

    # Apply E single steps
    steps = [
        (0, chess.A7, chess.A6, chess.BLACK),
        (1, chess.H7, chess.H6, chess.BLACK),
        (2, chess.F7, chess.F6, chess.BLACK),
        (3, chess.A2, chess.A3, chess.WHITE),
        (4, chess.H2, chess.H3, chess.WHITE),
        (5, chess.F2, chess.F3, chess.WHITE),
    ]
    for bit, fr, to, col in steps:
        if e_mask & (1 << bit):
            pc = b.remove_piece_at(fr)
            assert pc == chess.Piece(chess.PAWN, col)
            b.set_piece_at(to, pc)

    # Set exact castling rights for tag (u_tag, l_tag)
    rights = 0
    if u_tag == 1:
        rights |= chess.BB_A8
    elif u_tag == 2:
        rights |= chess.BB_H8
    if l_tag == 1:
        rights |= chess.BB_A1
    elif l_tag == 2:
        rights |= chess.BB_H1
    b.castling_rights = rights
    return b


def analyze_static_geometry():
    print("=" * 78)
    print("1. EXHAUSTIVE GEOMETRY OF ALL 32-PIECE BOUNDARY CONFIGURATIONS (tag, z, E)")
    print("=" * 78)
    total_configs = 0
    trapped_knight_summary = defaultdict(set)
    deg1_knight_summary = defaultdict(set)
    mobile_summary = defaultdict(set)
    castle_during_q = defaultdict(set)

    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    total_configs += 1
                    pawns_bb = b.pawns

                    # Determine immovable Lower pieces: always Qd1, Bc1, Ke1, Bf1; plus reserved rook if l_tag in {1,2}
                    fixed_sqs = set(chess.scan_forward(pawns_bb))
                    fixed_sqs |= {chess.D1, chess.C1, chess.E1, chess.F1}
                    if l_tag == 1:
                        fixed_sqs.add(chess.A1)
                    elif l_tag == 2:
                        fixed_sqs.add(chess.H1)

                    # Determine immovable Upper pieces (assuming castling may happen if unlocked!)
                    # Which Upper back-rank pieces can EVER move?
                    # Start with fixed_u = {c8, d8, e8, f8} + reserved rook if u_tag != 0 (unless castling unlocks it!)
                    z_name = chess.square_name(z)
                    # Check if Upper can castle during Q:
                    # O-O-O (u_tag==1): needs b8, c8, d8 empty -> needs Bc8 AND Qd8 mobile!
                    # Bc8 needs b7 or d7 empty; Qd8 needs c7, d7, or e7 empty.
                    # With only ONE non-{a,h,f} Upper pawn moved (z), BOTH Bc8 and Qd8 move iff z in {d6, d5}!
                    # O-O (u_tag==2): needs f8, g8 empty -> needs Bf8 mobile!
                    # Bf8 needs e7 or g7 empty -> z in {e6, e5, g6, g5}!
                    can_castle_u = False
                    if u_tag == 1 and z in (chess.D6, chess.D5):
                        can_castle_u = True
                        castle_during_q[z_name].add((u_tag, "O-O-O"))
                    if u_tag == 2 and z in (chess.E6, chess.E5, chess.G6, chess.G5):
                        can_castle_u = True
                        castle_during_q[z_name].add((u_tag, "O-O"))

                    # Determine fixed Upper pieces (never leave home square during Q):
                    # Bc8 fixed unless b7 or d7 empty (z in {b6,b5,d6,d5})
                    bc8_mob = z in (chess.B6, chess.B5, chess.D6, chess.D5)
                    # Bf8 fixed unless e7 or g7 empty (z in {e6,e5,g6,g5})
                    bf8_mob = z in (chess.E6, chess.E5, chess.G6, chess.G5)
                    # Ke8 mobile iff (u_tag == 0 and z in {d6,d5,e6,e5,f6,f5}) OR can_castle_u!
                    ke8_mob = (u_tag == 0 and z in (chess.D6, chess.D5, chess.E6, chess.E5, chess.F6, chess.F5)) or can_castle_u
                    # Qd8 mobile iff z in {c6,c5,d6,d5,e6,e5} OR (ke8_mob and z in {f6,f5})!
                    # Wait: what if u_tag == 2 and z in {g6, g5} and Ke8 castles O-O -> e8 becomes empty -> Qd8 can move d8-e8-f8!!
                    # YES!! CHECK THAT! If Upper plays O-O on g6/g5, e8 vacates, so Qd8 can move to e8 (and f8 once Rf8 leaves)!
                    # Wait: does Qd8 escape the back rank on g6/g5 + O-O?
                    # e7 and f7 are pawns (unless f7->f6! Wait: if u_tag==2, f7->f6 IS ALLOWED in E!!).
                    # WHOA!! GATE 1 CATCH!! If u_tag==2, z in {g6, g5}, AND f7->f6 is in E, THEN:
                    #   1. Bf8 moves out via g7
                    #   2. Ng8 moves out
                    #   3. Upper castles O-O (Ke8->g8, Rh8->f8)!
                    #   4. NOW e8 IS EMPTY, f7 IS EMPTY, AND Ke8 IS NO LONGER RESERVED!!
                    #   5. So Qd8 slides d8-e8-f7-e6-... AND Rf8 slides f8-f7-e6... AND Kg8 walks g8-g7-f7-... INTO THE ENTIRE ARENA!!
                    qd8_mob = (z in (chess.C6, chess.C5, chess.D6, chess.D5, chess.E6, chess.E5)) or (
                        ke8_mob and (z in (chess.F6, chess.F5) or can_castle_u)
                    )
                    ra8_mob = (u_tag != 1) or can_castle_u
                    rh8_mob = (u_tag != 2) or can_castle_u

                    if not bc8_mob:
                        fixed_sqs.add(chess.C8)
                    if not bf8_mob:
                        fixed_sqs.add(chess.F8)
                    if not ke8_mob:
                        fixed_sqs.add(chess.E8)
                    if not qd8_mob:
                        fixed_sqs.add(chess.D8)
                    if not ra8_mob:
                        fixed_sqs.add(chess.A8)
                    if not rh8_mob:
                        fixed_sqs.add(chess.H8)

                    mob_tuple = (
                        "K" if ke8_mob else "",
                        "Q" if qd8_mob else "",
                        "Bc" if bc8_mob else "",
                        "Bf" if bf8_mob else "",
                        "O" if can_castle_u else "",
                        "f6" if (e_mask & 4) else "",
                        "f3" if (e_mask & 32) else "",
                    )
                    mobile_summary[z_name].add("".join(mob_tuple))

                    # Build knight graph on non-fixed squares!
                    open_sqs = set(range(64)) - fixed_sqs
                    # Check connected components of knight graph on open_sqs!
                    visited = set()
                    comps = []
                    for sq in open_sqs:
                        if sq not in visited:
                            comp = set()
                            q = deque([sq])
                            visited.add(sq)
                            while q:
                                u = q.popleft()
                                comp.add(u)
                                for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u]):
                                    if v in open_sqs and v not in visited:
                                        visited.add(v)
                                        q.append(v)
                            comps.append(comp)
                    comps.sort(key=len, reverse=True)
                    if len(comps) > 1:
                        small = tuple(sorted(chess.square_name(s) for c in comps[1:] for s in c))
                        trapped_knight_summary[z_name].add(small)

                    # Also check degree-1 squares in the main knight component!
                    main_comp = comps[0]
                    deg1 = []
                    for sq in main_comp:
                        deg = sum(1 for v in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[sq]) if v in main_comp)
                        if deg == 1:
                            deg1.append(chess.square_name(sq))
                    if deg1:
                        deg1_knight_summary[z_name].add(tuple(sorted(deg1)))

    print(f"Total valid (u_tag, l_tag, z, E) configurations: {total_configs}")
    print("\nCastle-during-Q possibilities by z:")
    for z_name in sorted(castle_during_q):
        print(f"  {z_name}: {sorted(castle_during_q[z_name])}")

    print("\nDisconnected knight-graph components (TRAPPED SQUARES!) by z:")
    for z_name in sorted(trapped_knight_summary):
        print(f"  {z_name}: {sorted(trapped_knight_summary[z_name])}")

    print("\nDegree-1 knight squares (sole-exit pockets) by z (union across all E, tag):")
    for z_name in sorted(deg1_knight_summary):
        u = sorted(set(s for tup in deg1_knight_summary[z_name] for s in tup))
        print(f"  {z_name}: {u}")

    print("\nMobile Upper slider/king sets by z:")
    for z_name in sorted(mobile_summary):
        print(f"  {z_name}: {sorted(mobile_summary[z_name])}")


if __name__ == "__main__":
    analyze_static_geometry()
