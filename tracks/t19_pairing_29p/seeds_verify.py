"""
Step 1: Verify all seed histories (both starters, both turns, no castling, no legal ep)
and verify stationary home-pawn / home-bishop pre-removal safety across all Q+Q / Q+C / Q+C+C / Q+Q+C / Q+Q+C+C / left-720 geometries.
"""
import chess as c
from pathlib import Path

assert __debug__, "Must run Python without -O!"

ROOT = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof")
REMOVE_FILE = ROOT / "Checkmate-Layers/Checkmate-31-Proof/remove"
BOTHROOKS_SEEDS = ROOT / "bothrooks/seeds.txt"
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t19_pairing_29p")

def flip_sq(s: str) -> str:
    return s[0] + str(9 - int(s[1]))

def flip_uci(m: str) -> str:
    return flip_sq(m[:2]) + flip_sq(m[2:4]) + m[4:]

def play_seq(start_turn: bool, moves: list[str]) -> c.Board:
    b = c.Board()
    b.turn = start_turn
    for u in moves:
        mv = c.Move.from_uci(u)
        assert b.is_legal(mv), f"Illegal {u} at {b.fen()}"
        assert not b.is_castling(mv), f"Castling used: {u}"
        b.push(mv)
    assert not b.has_legal_en_passant(), f"Legal ep at {b.fen()}"
    return b

def match_board(b: c.Board, removed_sqs: list[str], turn: bool):
    ref = c.Board()
    for sq in removed_sqs:
        ref.remove_piece_at(c.parse_square(sq))
    assert b.board_fen() == ref.board_fen(), f"Mismatch:\n got {b.board_fen()}\n exp {ref.board_fen()}"
    assert b.turn == turn, f"Turn mismatch: got {b.turn}, exp {turn}"
    assert not b.has_legal_en_passant()

# 1. Load & verify all single-piece removals from Checkmate-31-Proof/remove (plus rank reflections)
# Convention in remove file: square start(0=W,1=B) end_turn(0=W,1=B) moves...
# Wait: verify convention empirically!
single_removals = {}
for line in REMOVE_FILE.read_text().splitlines():
    parts = line.split()
    sq, s_raw, t_raw, *moves = parts
    # Test which turn convention works
    for conv_start in (bool(int(s_raw)), not bool(int(s_raw))):
        try:
            b = play_seq(conv_start, moves)
            # check exact removed square
            ref = c.Board()
            ref.remove_piece_at(c.parse_square(sq))
            if b.board_fen() == ref.board_fen():
                single_removals[(sq, conv_start, b.turn)] = moves
                # Also add J-reflection!
                fsq = flip_sq(sq)
                fmoves = [flip_uci(m) for m in moves]
                fb = play_seq(not conv_start, fmoves)
                match_board(fb, [fsq], not b.turn)
                single_removals[(fsq, not conv_start, not b.turn)] = fmoves
                break
        except AssertionError:
            pass

# Check we have all 28 squares (a2..h2, a7..h7, a1,b1,c1,f1,g1,h1, a8,b8,c8,f8,g8,h8) x 2 starts x 2 turns = 112
expected_sqs = [f+r for r in "27" for f in "abcdefgh"] + [f+r for r in "18" for f in "abcfgh"]
for sq in expected_sqs:
    for st in (False, True):
        for et in (False, True):
            assert (sq, st, et) in single_removals, f"Missing single removal {(sq, st, et)}"
print(f"[OK] Verified all {len(single_removals)} single-piece removal histories (28 squares x 2 starts x 2 turns, no castling).")

# Helper: append a round-trip knight capture of Qd1 or Qd8 (without disturbing knights/rooks/pawns)
# Upper knight g8 captures Qd1: g8-f6-e4-c3-d1-c3-e4-f6-g8 (8 half-moves by Upper = 8 moves)
# Waiter for Lower: b1-a3-b1 or g1-h3-g1 (choose one that is present!)
def append_capture_trip(b: c.Board, victim: str, attacker_sq: str, waiter_sq: str) -> list[str]:
    trips = {
        ("d1", "g8"): ["g8", "f6", "e4", "c3", "d1"],
        ("d1", "b8"): ["b8", "c6", "e5", "f3", "d1"],  # wait: f3->d1 is not a knight move! Let's check b8->c6->d4->c2? no, b8-c6-b4-c2? no!
        ("d8", "g1"): ["g1", "f3", "e5", "c6", "d8"],
        ("d8", "b1"): ["b1", "c3", "e4", "f6", "d8"], # f6->d8 is not a knight move!
        ("a7", "b1"): ["b1", "c3", "b5", "a7"],
        ("h7", "b1"): ["b1", "c3", "e4", "g5", "h7"],
        ("a2", "b8"): ["b8", "c6", "b4", "a2"],
        ("h2", "b8"): ["b8", "c6", "e5", "g4", "h2"],
        ("a7", "g1"): ["g1", "f3", "d4", "b5", "a7"],
        ("h7", "g1"): ["g1", "f3", "e5", "g6", "h7"], # wait g6->h7 is not a knight move!
    }
    # Let's compute shortest knight path cleanly avoiding occupied squares (except victim)!
    src = c.parse_square(attacker_sq)
    dst = c.parse_square(victim)
    # BFS on empty squares + {src, dst}
    from collections import deque
    occ = b.occupied & ~(1 << src) & ~(1 << dst)
    # Also avoid checking opponent king!
    attacker_color = b.color_at(src)
    enemy_king = b.king(not attacker_color)
    king_attackers = c.BB_KNIGHT_ATTACKS[enemy_king]
    q = deque([(src, [src])])
    seen = {src}
    path = None
    while q:
        u, p = q.popleft()
        if u == dst:
            path = p
            break
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen:
                continue
            if (occ >> v) & 1:
                continue
            if (king_attackers >> v) & 1:
                continue
            seen.add(v)
            q.append((v, p + [v]))
    assert path is not None, f"No knight path from {attacker_sq} to {victim}"
    full_path = path + path[-2::-1]
    amoves = [c.square_name(u) + c.square_name(v) for u, v in zip(full_path, full_path[1:])]
    # Waiter square must have a free non-checking jump!
    wsrc = c.parse_square(waiter_sq)
    wcolor = b.color_at(wsrc)
    w_ek = b.king(not wcolor)
    w_dest = None
    for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[wsrc]):
        if not ((b.occupied >> v) & 1) and not ((c.BB_KNIGHT_ATTACKS[w_ek] >> v) & 1):
            # Also don't collide with attacker's path!
            if v not in path:
                w_dest = v
                break
    assert w_dest is not None, f"No waiter dest from {waiter_sq}"
    wmoves = [waiter_sq + c.square_name(w_dest), c.square_name(w_dest) + waiter_sq] * (len(amoves) // 2)
    out = []
    # Note: len(amoves) is even (2*(len(path)-1)). So turn after full sequence equals turn before!
    if b.turn == attacker_color:
        for am, wm in zip(amoves, wmoves):
            out.extend([am, wm])
    else:
        for am, wm in zip(amoves, wmoves):
            out.extend([wm, am])
    for u in out:
        mv = c.Move.from_uci(u)
        assert b.is_legal(mv) and not b.is_castling(mv), f"Illegal {u} at {b.fen()}"
        b.push(mv)
    return out

# Build & verify ALL multi-piece removal seeds needed:
# Each entry: (name, [first_removed_sq, extra_victims_list])
# Notice: after removing first_removed_sq, we append capture trips for each extra victim!
multi_specs = [
    # Module 2: Q + Q + X
    ("qq_a2", ["a2", "d1", "d8"]),
    ("qq_h2", ["h2", "d1", "d8"]),
    ("qq_a1", ["a1", "d1", "d8"]),
    ("qq_h1", ["h1", "d1", "d8"]),
    ("qq_b1", ["b1", "d1", "d8"]),
    # Module 3: Q + C retake (Qd1 + edge pawn + enemy knight)
    ("qc_a7_g1", ["g1", "a7", "d1"]),
    ("qc_h7_g1", ["g1", "h7", "d1"]),
    ("qc_a2_b8", ["b8", "a2", "d1"]),
    ("qc_h2_b8", ["b8", "h2", "d1"]),
    # Module 5: Q + Q + C retake (Qd1 + Qd8 + edge pawn + enemy knight)
    ("qqc_a7_g1", ["g1", "a7", "d1", "d8"]),
    ("qqc_h7_g1", ["g1", "h7", "d1", "d8"]),
]

seed_records = []
for name, victims in multi_specs:
    first = victims[0]
    rest = victims[1:]
    for st in (False, True):
        for et in (False, True):
            moves = list(single_removals[(first, st, et)])
            b = play_seq(st, moves)
            match_board(b, [first], et)
            removed = [first]
            for v in rest:
                vcolor = b.color_at(c.parse_square(v))
                # Pick an available attacker knight of opposite color and waiter knight of vcolor
                ak_cands = ["g8", "b8"] if vcolor == c.WHITE else ["g1", "b1"]
                wk_cands = ["b1", "g1"] if vcolor == c.WHITE else ["b8", "g8"]
                ak = next(sq for sq in ak_cands if b.piece_at(c.parse_square(sq)) == c.Piece(c.KNIGHT, not vcolor))
                wk = next(sq for sq in wk_cands if b.piece_at(c.parse_square(sq)) == c.Piece(c.KNIGHT, vcolor))
                extra = append_capture_trip(b, v, ak, wk)
                moves.extend(extra)
                removed.append(v)
                match_board(b, removed, et)
            # Re-verify entire sequence from scratch!
            b2 = play_seq(st, moves)
            match_board(b2, victims, et)
            seed_records.append((name, int(st), int(et), moves))

with (OUT_DIR / "verified_seeds.txt").open("w") as f:
    for name, st, et, moves in seed_records:
        f.write(f"{name} {st} {et} {' '.join(moves)}\n")
print(f"[OK] Verified and saved {len(seed_records)} multi-piece removal seed histories ({len(multi_specs)} specs x 4).")

# 2. Verify stationary home pawn / home bishop pre-removal slider safety!
# Check EVERY possible configuration of kings in {d1,e1} x {d8,e8}, queens subset of {d1,d8},
# bishops on {c1,f1,c8,f8}, rooks on wing squares {a1,b1,a2, g1,h1,h2, a8,b8,a7, g8,h8,h7},
# with ANY ONE stationary home pawn (a2..h2, a7..h7) OR ANY ONE stationary home bishop (c1,f1,c8,f8) removed,
# and optional edge pawn advances / corner captures (up to 2 corners)!
# Wait: Check directly whether ANY enemy slider (Q, R, B) on its allowed squares has an UNBLOCKED attack ray
# onto Kd1/Ke1/Kd8/Ke8 when at most ONE home pawn or home bishop is removed!
def ray_clear(sq1, sq2, occ):
    """Return True if sq1 and sq2 are on a queen/rook/bishop line and all strictly between squares are empty in occ."""
    r1, f1 = divmod(sq1, 8)
    r2, f2 = divmod(sq2, 8)
    dr = r2 - r1
    df = f2 - f1
    if dr == 0 and df == 0:
        return False
    if not (dr == 0 or df == 0 or abs(dr) == abs(df)):
        return False
    sr = (dr > 0) - (dr < 0)
    sf = (df > 0) - (df < 0)
    r, f = r1 + sr, f1 + sf
    while (r, f) != (r2, f2):
        if (occ >> (r * 8 + f)) & 1:
            return False
        r += sr
        f += sf
    return True

# Check all central pawns (b..g on ranks 2 & 7) EXCEPT ONE deleted pawn, against ALL slider positions!
# Note: in Q+Q, Q+C, Q+C+C, Q+Q+C, Q+Q+C+C before D, ALL b..g pawns on BOTH ranks 2 and 7 are present (except possibly 1 deleted).
# Wait: what about edge pawns a2,h2,a7,h7? They may be home, +1 step, or captured diagonally to b3/g3/b6/g6.
# Conservative check: assume ALL edge squares (a2,h2,a3,h3,a7,h7,a6,h6) AND ALL knights are EMPTY!
# Only keep the remaining 11 central pawns (b2..g2, b7..g7 minus 1 deleted pawn)!
central_pawns = [8 + f for f in range(1, 7)] + [48 + f for f in range(1, 7)]
home_bishops = [c.C1, c.F1, c.C8, c.F8]
lower_rooks_allowed = [c.A1, c.B1, c.A2, c.G1, c.H1, c.H2]
upper_rooks_allowed = [c.A8, c.B8, c.A7, c.G8, c.H8, c.H7]

# Check enemy slider attacks on Lower king (d1 or e1) and Upper king (d8 or e8)
slider_violations = []
for deleted in [None] + list(range(8, 16)) + list(range(48, 56)) + home_bishops:
    # Conservative blocker mask: only the remaining central pawns!
    occ = 0
    for sq in central_pawns:
        if sq != deleted:
            occ |= (1 << sq)
    # Enemy sliders attacking Lower king (d1=3, e1=4):
    # Upper Q on d8=59 (only if Qd8 alive, which also means Kd8 is NOT on d8; if Qd8 alive, Upper Q is on d8)
    # Upper B on c8=58, f8=61
    # Upper R on upper_rooks_allowed
    for lk in (c.D1, c.E1):
        # Upper queen on d8:
        if ray_clear(c.D8, lk, occ):
            slider_violations.append(("Qd8->LK", deleted, lk))
        # Upper bishops on c8, f8:
        for ub in (c.C8, c.F8):
            if ub != deleted and abs(ub // 8 - lk // 8) == abs(ub % 8 - lk % 8) and ray_clear(ub, lk, occ):
                slider_violations.append((f"B{c.square_name(ub)}->LK", deleted, lk))
        # Upper rooks:
        for ur in upper_rooks_allowed:
            if (ur // 8 == lk // 8 or ur % 8 == lk % 8) and ray_clear(ur, lk, occ):
                slider_violations.append((f"R{c.square_name(ur)}->LK", deleted, lk))
    # Enemy sliders attacking Upper king (d8=59, e8=60):
    for uk in (c.D8, c.E8):
        if ray_clear(c.D1, uk, occ):
            slider_violations.append(("Qd1->UK", deleted, uk))
        for lb in (c.C1, c.F1):
            if lb != deleted and abs(lb // 8 - uk // 8) == abs(lb % 8 - uk % 8) and ray_clear(lb, uk, occ):
                slider_violations.append((f"B{c.square_name(lb)}->UK", deleted, uk))
        for lr in lower_rooks_allowed:
            if (lr // 8 == uk // 8 or lr % 8 == uk % 8) and ray_clear(lr, uk, occ):
                slider_violations.append((f"R{c.square_name(lr)}->UK", deleted, uk))

assert not slider_violations, f"SLIDER VIOLATIONS FOUND: {slider_violations}"
print("[OK] Stationary home-pawn / home-bishop pre-removal creates ZERO slider checks to Kd1/Ke1/Kd8/Ke8 in all pre-D geometries!")

# 3. Also check stationary pawn safety in the 720 cases of erasure/left (where D in {a5, f5, h5, f6} was pushed)!
left_file = ROOT / "erasure/left"
import sys
sys.path.insert(0, str(ROOT / "erasure"))
from finish import state as left_state

left_cap_stats = {}
for line in left_file.read_text().splitlines():
    i = tuple(map(int, line.split()))
    b = left_state(*i)
    for m in b.legal_moves:
        if not b.is_capture(m):
            continue
        dst = m.to_square
        pt = b.piece_type_at(dst)
        key = (pt, c.square_name(dst), c.square_name(i[1]))
        left_cap_stats[key] = left_cap_stats.get(key, 0) + 1
        if pt == c.PAWN:
            # Verify removing dst at start creates NO slider check in b (or before D)
            # Check b with dst removed and capture replaced by quiet move:
            q = b.copy(stack=False)
            q.remove_piece_at(dst)
            assert q.is_valid() and not q.is_check(), f"Check after removing {c.square_name(dst)} in {i}"
            # Also check pre-D board (restore D pawn to rank 7)
            d_sq = i[1]
            p = q.copy(stack=False)
            p.set_piece_at(48 + d_sq % 8, p.remove_piece_at(d_sq))
            p.turn = False
            assert p.is_valid() and not p.is_check(), f"Pre-D check after removing {c.square_name(dst)} in {i}"

print("[OK] 720 erasure/left captures breakdown:")
for k, v in sorted(left_cap_stats.items()):
    print(f"  victim_type={k[0]} dst={k[1]} D={k[2]}: {v}")
