"""
Construct and strictly python-chess-verify BOTH White-first AND Black-first legal
histories from the standard initial array for all 18 Subcase 1b misses!
Uses Checkmate-32-Proof/remove for remove(a7) and remove(h7), then appends an
explicit legal tag-preserving path ending at each of the 18 exact miss states.
"""

from pathlib import Path
from collections import deque
import chess

assert __debug__, "Must run without -O!"

REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
OUT_1B = Path("/Users/computer/checkmate-work/tracks/t03_home_preD/subcase1b.out")
H = [chess.A8, chess.H8, chess.A1, chess.H1]


def load_remove_upper():
    """Return dict[(p_home_sq, start_is_white, end_is_white)] -> list of uci moves."""
    table = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if chess.square_rank(sq) != 1:
            continue
        s, t = int(s_str), int(t_str)
        # Mirror to get Upper (Black) pawn removal on rank 7!
        target_sq = chess.square_mirror(sq)
        start_w = (not bool(s)) ^ True
        end_w = (not bool(t)) ^ True
        m_moves = [
            chess.Move(
                chess.square_mirror(chess.parse_square(u[:2])),
                chess.square_mirror(chess.parse_square(u[2:])),
            ).uci()
            for u in moves
        ]
        table[(target_sq, start_w, end_w)] = m_moves
    return table


def reservation(tag):
    res = 0
    if tag[0] == "1": res |= chess.BB_A8
    if tag[0] == "2": res |= chess.BB_H8
    if tag[1] == "1": res |= chess.BB_A1
    if tag[1] == "2": res |= chess.BB_H1
    return res


def decode_miss(tag, x_sq, y_sq, p_home, r, u1, u2, v_sq):
    b = chess.Board()
    for kn in (chess.B1, chess.G1, chess.B8, chess.G8):
        b.remove_piece_at(kn)
    b.remove_piece_at(p_home)
    b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
    wing_p = H.index(p_home ^ 8)
    wing_x = 0 if x_sq == chess.A7 else 1
    for j, h in enumerate(H):
        d = r // (5 ** j) % 5
        if j == wing_p:
            if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
            elif d == 2: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
        elif j == wing_x:
            if d == 1: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        else:
            if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
            if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
            if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    if r // 625 & 1:
        b.set_piece_at(chess.F6, b.remove_piece_at(chess.F7))
    if r // 625 & 2:
        b.set_piece_at(chess.F3, b.remove_piece_at(chess.F2))
    b.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
    b.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
    b.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    b.turn = False  # Upper to move
    b.castling_rights = reservation(tag)
    assert b.is_valid() and not b.is_check() and b.occupied.bit_count() == 30
    return b


def knight_path(start, goal, forbidden):
    q = deque([[start]])
    seen = {start}
    while q:
        path = q.popleft()
        if path[-1] == goal:
            return [chess.Move(a, b) for a, b in zip(path, path[1:])]
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[path[-1]]):
            if nxt in seen or nxt in forbidden:
                continue
            seen.add(nxt)
            q.append(path + [nxt])
    raise RuntimeError(f"No path {chess.square_name(start)} -> {chess.square_name(goal)}")


def build_suffix_from_remove(tag, x_sq, y_sq, p_home, r, u1, u2, v_sq):
    """
    Construct a legal tag-preserving suffix from remove(p_home) (for some starting turn)
    to the exact miss state!
    All 18 misses have:
      - either (x=h7, y=g6, p_home=a7, u1=h8, u2=g1, v=a6)
      - or     (x=a7, y=b6, p_home=h7, u1=a8, u2=g1, v=h6)
      - d3 = 4 (h2->h3, Rh1->h2), d2 in {0..4}, fL in {0,1}, fU = 0.
    Strategy:
      We run a simple phase-by-phase constructor using White/Black move lists where one
      free knight shuttles to absorb tempo, ending with the 4-ply lock:
        ... -> u2 jumps h3->g1 (Black) -> h2-h3 (White) -> x_sq->y_sq (Black) -> Rh1-h2 (White)!
    """
    assert u2 == chess.G1
    d2 = (r // 25) % 5
    d3 = (r // 125) % 5
    fU = (r // 625) & 1
    fL = (r // 1250) & 1
    assert d3 == 4 and fU == 0
    wing_x = 0 if x_sq == chess.A7 else 1
    c_sq = chess.A8 if wing_x == 0 else chess.H8
    adj_sq = c_sq ^ 1  # b8 or g8
    other_bn = chess.G8 if wing_x == 0 else chess.B8  # this knight will become u2 on g1!
    assert u1 == c_sq

    # Let's build the prefix on a real chess.Board step by step!
    # Helper: play a Black task list while White shuttles a safe White knight (or vice versa),
    # then adjust initial turn at the very end!
    # Wait: even simpler! Keep separate ordered queues of (side, move) where whenever the same
    # side needs to move twice in a row we insert a 2-ply wait? No, you can't insert a 2-ply wait
    # for the opponent between two consecutive moves of the same side — you insert 1 move of the
    # opponent (half a shuttle!) between two moves of the same side!
    # So if we construct:
    #   Phase 1 (Black moves adj_sq -> c_sq via rook switch): Black plays b_phase1, White shuttles w_wait!
    #   Phase 2 (White moves w1 -> v_sq, w2 -> y_sq, sets d2 & fL): White plays w_phase2, Black shuttles other_bn!
    #   Phase 3 (Black moves other_bn -> h3 -> g1): Black plays b_phase3, White shuttles w_wait? Wait, both White knights
    #            are at v_sq and y_sq! So move w2 to y_sq AFTER other_bn is on h3 (or shuttle w2 one jump off y_sq)!
    # EVEN CLEANER:
    #   1. First (Black moves): put adj_sq knight on c_sq (after rook c_sq -> adj_sq), while White shuttles g1-f3? No, f3 is safe for White (checks e8? no, f3 doesn't check e8! Wait: h3 is safe for White!).
    #   2. Second (White moves): set d2 (a1-wing: a2-a3 / Ra1-b1 / Ra1-a2) and fL (f2-f3), move b1-knight to v_sq,
    #      AND move g1-knight to a square `w_pre` ONE jump from y_sq! While White does this, Black shuttles `other_bn`!
    #   3. Third (Black moves): move `other_bn` to `h3` (avoiding v_sq, w_pre, y_sq, g1)! While Black does this,
    #      White shuttles `w_pre <-> w_alt` (wait: check if w_pre has a safe neighbor!).
    #   4. Fourth: Make sure `w2` lands on `y_sq` right BEFORE Black plays `other_bn: h3 -> g1`!
    #      Wait:
    #        White plays `w_pre -> y_sq`
    #        Black plays `h3 -> g1`
    #        White plays `h2 -> h3`
    #        Black plays `x_sq -> y_sq` (Capture 1!)
    #        White plays `Rh1 -> h2`!
    #      OH!! LOOK AT THOSE LAST 5 PLIES:
    #        W: w_pre -> y_sq
    #        B: Nh3 -> g1
    #        W: h2 -> h3
    #        B: X7 x Y6
    #        W: Rh1 -> h2
    #      Every single one is ALTERNATING W, B, W, B, W!!
    #      AND before `W: w_pre -> y_sq`, `other_bn` is sitting on `h3` (waiting!), `w2` is on `w_pre`, `w1` is on `v_sq`,
    #      `d2` and `fL` are set, `u1` is on `c_sq`, `R` is on `adj_sq`!

    base = chess.Board()
    base.remove_piece_at(p_home)
    occ_static = base.occupied & ~base.knights
    check_w = chess.BB_KNIGHT_ATTACKS[chess.E8]
    check_b = chess.BB_KNIGHT_ATTACKS[chess.E1]
    forb_w = set(chess.scan_forward(occ_static | check_w))
    forb_b = set(chess.scan_forward(occ_static | check_b))

    # Build Phase 1 (Black): adj_sq -> t1, R c_sq -> adj_sq, t1 -> ... -> c_sq
    t1 = chess.C6 if wing_x == 0 else chess.F6
    b1_tail = knight_path(t1, c_sq, (forb_b - {c_sq}) | {adj_sq, other_bn, chess.B1, chess.G1, chess.H3})
    b_p1 = [chess.Move(adj_sq, t1), chess.Move(c_sq, adj_sq)] + b1_tail

    # Build Phase 2 (White):
    # First move b1 -> v_sq (so b1 is free for Ra1-b1 if d2 in (1,3)!), then set d2 & fL,
    # then move g1 -> w_pre (one jump from y_sq, avoiding h3, g1, v_sq, c_sq, adj_sq, other_bn, etc.).
    # Wait: let's pick w_pre first so we know its safe shuttle neighbor w_alt!
    # Let's check board after d2 & fL:
    extra_occ = set()
    if d2 >= 2: extra_occ.add(chess.A3)
    if d2 in (1, 3): extra_occ.add(chess.B1)
    if d2 == 4: extra_occ.add(chess.A2)
    if fL: extra_occ.add(chess.F3)
    # Note: after Phase 2, a2 might be empty if d2 in (2,3), a1 empty if d2 in (1,3,4), f2 empty if fL.
    # For simplicity avoid ALL of {a1, b1, a2, a3, f2, f3, g1, h1, h2, h3, c_sq, adj_sq, y_sq, v_sq}!
    forb_mid = forb_w | extra_occ | {chess.B1, chess.G1, chess.H3, c_sq, adj_sq, v_sq, other_bn}

    # Find w_pre (adjacent to y_sq) and w_alt (adjacent to w_pre) both safe and free!
    w_pre, w_alt = None, None
    for cand in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y_sq]):
        if cand in forb_mid or cand in (y_sq, chess.C6, chess.F6):
            continue
        for alt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[cand]):
            if alt not in forb_mid and alt != y_sq:
                w_pre, w_alt = cand, alt
                break
        if w_pre is not None:
            break
    assert w_pre is not None and w_alt is not None

    # Now compute b_p3 (Black: other_bn -> h3) avoiding w_pre, w_alt, v_sq, y_sq, extra_occ, etc.
    forb_b3 = forb_b | extra_occ | {c_sq, adj_sq, v_sq, w_pre, w_alt, y_sq, chess.G1}
    b_p3 = knight_path(other_bn, chess.H3, forb_b3)
    # Make sure b_p3 doesn't step on h3 before the end; it's shortest path so OK!

    # Compute w_p2: b1 -> v_sq, then d2 moves, then fL move, then g1 -> w_pre!
    w_p2 = []
    # Path b1 -> v_sq (avoiding g1, other_bn, c_sq, adj_sq, h3, and b_p3[0].from_square=other_bn)
    w_to_v = knight_path(chess.B1, v_sq, forb_w | {chess.G1, other_bn, c_sq, adj_sq, chess.H3})
    w_p2.extend(w_to_v)
    if d2 == 1:
        w_p2.append(chess.Move(chess.A1, chess.B1))
    elif d2 == 2:
        w_p2.append(chess.Move(chess.A2, chess.A3))
    elif d2 == 3:
        w_p2.extend([chess.Move(chess.A2, chess.A3), chess.Move(chess.A1, chess.B1)])
    elif d2 == 4:
        w_p2.extend([chess.Move(chess.A2, chess.A3), chess.Move(chess.A1, chess.A2)])
    # Path g1 -> w_pre BEFORE playing f2-f3 (otherwise f3 blocks g1!)
    w_to_pre = knight_path(chess.G1, w_pre, forb_w | (extra_occ - {chess.F3}) | {v_sq, other_bn, c_sq, adj_sq, chess.H3, y_sq})
    w_p2.extend(w_to_pre)
    if fL:
        w_p2.append(chess.Move(chess.F2, chess.F3))

    # Pick Black shuttle during Phase 2 using `other_bn`!
    used_w2 = {m.from_square for m in w_p2} | {m.to_square for m in w_p2}
    b_wait2 = None
    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
        if nxt not in (forb_b | extra_occ | used_w2 | {c_sq, adj_sq, v_sq, w_pre, w_alt, chess.G1}):
            b_wait2 = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
            break
    assert b_wait2 is not None

    # Pick White shuttle during Phase 1 using `g1` (`g1 -> h3 -> g1`? Check collision with b_p1!)
    used_b1 = {m.from_square for m in b_p1} | {m.to_square for m in b_p1}
    w_wait1 = None
    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.G1]):
        if nxt not in (forb_w | used_b1 | {chess.B1, other_bn, c_sq, adj_sq}):
            w_wait1 = (chess.Move(chess.G1, nxt), chess.Move(nxt, chess.G1))
            break
    assert w_wait1 is not None

    # White shuttle during Phase 3: (w_pre -> w_alt, w_alt -> w_pre)!
    w_wait3 = (chess.Move(w_pre, w_alt), chess.Move(w_alt, w_pre))

    # NOW ASSEMBLE THE EXACT ALTERNATING MOVE SEQUENCE WORKING BACKWARDS FROM PHASE 3!
    # Final 5 plies (starts with White, ends with White):
    tail = [
        chess.Move(w_pre, y_sq),
        chess.Move(chess.H3, chess.G1),
        chess.Move(chess.H2, chess.H3),
        chess.Move(x_sq, y_sq),
        chess.Move(chess.H1, chess.H2),
    ]
    # Before `tail`, it is White's turn, so Phase 3 MUST end with Black's last move b_p3[-1]!
    # Phase 3 has `len(b_p3)` Black moves.
    #   - If len(b_p3) is ODD: Phase 3 starts with Black, uses (len(b_p3)-1) White moves = EVEN number of w_wait3!
    #   - If len(b_p3) is EVEN: Phase 3 starts with White, uses len(b_p3) White moves = EVEN number of w_wait3!
    p3 = []
    if len(b_p3) % 2 == 1:
        p3_start_w = False
        w3 = list(w_wait3) * ((len(b_p3) - 1) // 2)
        p3.append(b_p3[0])
        for wm, bm in zip(w3, b_p3[1:]):
            p3.extend([wm, bm])
    else:
        p3_start_w = True
        w3 = list(w_wait3) * (len(b_p3) // 2)
        for wm, bm in zip(w3, b_p3):
            p3.extend([wm, bm])

    # Before Phase 3, turn must be `p3_start_w`!
    # Phase 2 consists of `len(w_p2)` White moves and an EVEN number of Black `b_wait2` moves!
    # If p3_start_w is False (Phase 2 must end with WHITE's move):
    #   - len(w_p2) ODD -> Phase 2 starts with White, Black plays len(w_p2)-1 (even!) waits.
    #   - len(w_p2) EVEN -> Phase 2 starts with Black, Black plays len(w_p2) (even!) waits.
    # If p3_start_w is True (Phase 2 must end with BLACK's move):
    #   - len(w_p2) EVEN -> Phase 2 starts with White, Black plays len(w_p2) (even!) waits.
    #   - len(w_p2) ODD -> Phase 2 starts with Black, Black plays len(w_p2)+1 (even!) waits!
    p2 = []
    nw2 = len(w_p2)
    if not p3_start_w:
        if nw2 % 2 == 1:
            p2_start_w = True
            b2 = list(b_wait2) * ((nw2 - 1) // 2)
            p2.append(w_p2[0])
            for bm, wm in zip(b2, w_p2[1:]):
                p2.extend([bm, wm])
        else:
            p2_start_w = False
            b2 = list(b_wait2) * (nw2 // 2)
            for bm, wm in zip(b2, w_p2):
                p2.extend([bm, wm])
    else:
        if nw2 % 2 == 0:
            p2_start_w = True
            b2 = list(b_wait2) * (nw2 // 2)
            for wm, bm in zip(w_p2, b2):
                p2.extend([wm, bm])
        else:
            p2_start_w = False
            b2 = list(b_wait2) * ((nw2 + 1) // 2)
            p2.append(b2[0])
            for wm, bm in zip(w_p2, b2[1:]):
                p2.extend([wm, bm])

    # Before Phase 2, turn must be `p2_start_w`!
    # Phase 1 consists of `len(b_p1)` Black moves and an EVEN number of White `w_wait1` moves!
    p1 = []
    nb1 = len(b_p1)
    if p2_start_w:
        # Phase 1 must end with Black's move
        if nb1 % 2 == 1:
            init_w = False
            w1 = list(w_wait1) * ((nb1 - 1) // 2)
            p1.append(b_p1[0])
            for wm, bm in zip(w1, b_p1[1:]):
                p1.extend([wm, bm])
        else:
            init_w = True
            w1 = list(w_wait1) * (nb1 // 2)
            for wm, bm in zip(w1, b_p1):
                p1.extend([wm, bm])
    else:
        # Phase 1 must end with White's move
        if nb1 % 2 == 0:
            init_w = False
            w1 = list(w_wait1) * (nb1 // 2)
            for bm, wm in zip(b_p1, w1):
                p1.extend([bm, wm])
        else:
            init_w = True
            w1 = list(w_wait1) * ((nb1 + 1) // 2)
            p1.append(w1[0])
            for bm, wm in zip(b_p1, w1[1:]):
                p1.extend([bm, wm])

    return init_w, [m.uci() for m in (p1 + p2 + p3 + tail)]


def main():
    rem = load_remove_upper()
    misses = []
    for line in OUT_1B.read_text().splitlines():
        if not line.startswith("MISS "):
            continue
        parts = line.split()
        tag = parts[1]
        x_sq, y_sq, p_home = int(parts[2]), int(parts[3]), int(parts[4])
        r = int(parts[5].split("=")[1])
        u_pair = parts[6].split("=")[1].strip("()").split(",")
        u1, u2 = int(u_pair[0]), int(u_pair[1])
        v_sq = int(parts[7].split("=")[1])
        misses.append((tag, x_sq, y_sq, p_home, r, u1, u2, v_sq))
    assert len(misses) == 18, len(misses)

    cert_lines = []
    max_full_len = 0
    max_quiet_after_cap1 = 0
    for tag, x_sq, y_sq, p_home, r, u1, u2, v_sq in misses:
        target = decode_miss(tag, x_sq, y_sq, p_home, r, u1, u2, v_sq)
        init_w, suffix = build_suffix_from_remove(tag, x_sq, y_sq, p_home, r, u1, u2, v_sq)
        res = reservation(tag)
        # Replay BOTH full games (White-first AND Black-first) from standard initial array!
        for start_w in (True, False):
            prefix = rem[(p_home, start_w, init_w)]
            full = prefix + suffix
            b = chess.Board()
            b.turn = start_w
            for idx, uci in enumerate(full):
                m = chess.Move.from_uci(uci)
                assert b.is_legal(m) and not b.is_castling(m), (tag, r, start_w, idx, uci, b.fen())
                b.push(m)
                assert (b.castling_rights & res) == res, (tag, r, start_w, idx, uci)
            assert b.board_fen() == target.board_fen(), (tag, r, b.board_fen(), target.board_fen())
            assert b.turn == target.turn
            assert not b.has_legal_en_passant()
            max_full_len = max(max_full_len, len(full))
            # Check halfmove clock at end!
            max_quiet_after_cap1 = max(max_quiet_after_cap1, b.halfmove_clock)
        cert_lines.append(f"{tag} {x_sq} {y_sq} {p_home} {r} {u1} {u2} {v_sq} {int(init_w)} {' '.join(suffix)}")

    cert_path = Path("/Users/computer/checkmate-work/tracks/t03_home_preD/certs_1b_18.txt")
    cert_path.write_text("\n".join(cert_lines) + "\n")
    print(f"[PASS] Closed ALL 18/18 Subcase 1b misses with full White-first & Black-first verified histories!")
    print(f"       Max full history length = {max_full_len} plies; max terminal halfmove_clock = {max_quiet_after_cap1} (cap1 is 2nd-to-last ply!)")
    print(f"       Saved certificates -> {cert_path}")


if __name__ == "__main__":
    main()
