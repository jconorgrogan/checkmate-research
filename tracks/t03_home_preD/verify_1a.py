"""
Track t03 (SA-3): Exhaustive pre-D Home-Diagonal Case Split & Subcase 1a Verification.

Verifies without -O:
1. All 4 home diagonals (a7xb6, f7xe6, f7xg6, h7xg6) and active tags.
2. Complete enumeration of every geometrically possible 2nd capture before D
   (piece type x origin x destination x color) and exact lower bound on permanently
   blocked pawns (proving ONLY Subcases 1a, 1b, 1c, Case 2, and already-closed Y2xX3
   can yield <= 13 pawns at 30 pieces).
3. Complete verification of all 64 stationary-pawn pre-deletion histories
   (a2..h2 from Checkmate-32-Proof/remove and J-reflected a7..h7), both starters,
   both turns, all 4 castling rights preserved, zero en passant, plus max quiet clock.
4. Exhaustive check that NO pre-D slider position (home bishops/queens and restricted
   wing rooks) lies on any rank, file, or diagonal with e1 or e8 (even on an empty board),
   and NO pre-D rook can capture an enemy pawn while preserving castling reservations.
5. Exhaustive check that Nxf3+ (moved f3-pawn) and Nxf6+ (moved f6-pawn) are never
   checkmate and force a 3rd capture under the required castling reservation.
"""

from pathlib import Path
from collections import Counter, defaultdict
import chess

assert __debug__, "Must run without -O!"

REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
PAWN31_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)

HOME_DIAGS = [
    (chess.A7, chess.B6, "a7xb6"),
    (chess.F7, chess.E6, "f7xe6"),
    (chess.F7, chess.G6, "f7xg6"),
    (chess.H7, chess.G6, "h7xg6"),
]
NONZERO_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]


def active_tags(x_sq):
    if x_sq == chess.F7:
        return [t for t in NONZERO_TAGS if t[0] != "0"]
    return list(NONZERO_TAGS)


def blocked_pawn_count(file_pawns):
    """
    Given file_pawns[f] = list of (rank, color) where color=True (Lower/White),
    False (Upper/Black), returns:
    - min_blocked: exact minimum number of pawns that can NEVER promote without further captures.
    - shape: sorted tuple of blocked counts per file, and (triple_files, empty_files).
    A White (Lower) pawn at rank r is blocked iff there is a Black (Upper) pawn on the same
    file with rank > r. A Black (Upper) pawn at rank r is blocked iff there is a White (Lower)
    pawn on the same file with rank < r.
    (Because no further captures occur at 30 men!)
    """
    per_file = []
    for f in range(8):
        ws = [r for r, col in file_pawns[f] if col]
        bs = [r for r, col in file_pawns[f] if not col]
        cnt = 0
        if ws and bs:
            max_b = max(bs)
            min_w = min(ws)
            cnt += sum(1 for r in ws if r < max_b)
            cnt += sum(1 for r in bs if r > min_w)
        per_file.append(cnt)
    return sum(per_file), tuple(sorted(per_file)), per_file


def verify_slider_rays_and_rook_captures():
    # Check 1: On an EMPTY board, no pre-D slider square attacks e1 or e8!
    # Lower sliders: Bc1, Qd1, Bf1, Ra1/b1/a2, Rh1/g1/h2
    # Upper sliders: Bc8, Qd8, Bf8, Ra8/b8/a7, Rh8/g8/h7
    lower_bishops = [chess.C1, chess.F1]
    lower_queen = [chess.D1]
    lower_rooks = [chess.A1, chess.B1, chess.A2, chess.H1, chess.G1, chess.H2]
    upper_bishops = [chess.C8, chess.F8]
    upper_queen = [chess.D8]
    upper_rooks = [chess.A8, chess.B8, chess.A7, chess.H8, chess.G8, chess.H7]

    def attacks_empty(piece_type, sq, target):
        b = chess.Board.empty()
        b.set_piece_at(sq, chess.Piece(piece_type, chess.WHITE))
        return bool(b.attacks_mask(sq) & chess.BB_SQUARES[target])

    for sq in lower_bishops:
        assert not attacks_empty(chess.BISHOP, sq, chess.E8)
    for sq in lower_queen:
        assert not attacks_empty(chess.QUEEN, sq, chess.E8)
    for sq in lower_rooks:
        assert not attacks_empty(chess.ROOK, sq, chess.E8)

    for sq in upper_bishops:
        assert not attacks_empty(chess.BISHOP, sq, chess.E1)
    for sq in upper_queen:
        assert not attacks_empty(chess.QUEEN, sq, chess.E1)
    for sq in upper_rooks:
        assert not attacks_empty(chess.ROOK, sq, chess.E1)

    # Check 2: No tag-preserving rook move can capture an enemy pawn before D!
    # Check every home diagonal, tag, and pre-D rook/pawn configuration.
    rook_pawn_caps = 0
    for x_sq, y_sq, name in HOME_DIAGS:
        wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
        for tag in active_tags(x_sq):
            tU, tL = int(tag[0]), int(tag[1])
            corner_x = (wing_x >= 0) and (tU != wing_x + 1)
            # Enumerate all pre-D pawn/rook placements (ignoring knights since adding
            # knights can only BLOCK rook rays, never unblock them!).
            # Wing digit: 0=(R home, P home), 1=(R adj, P home), 2=(R home, P stepped),
            #             3=(R adj, P stepped), 4=(R on P-home, P stepped)
            # For X-wing: if corner_x, knight is on corner, rook on adj (digit 1, no P on X).
            #             if not corner_x (tU == wing_x+1), rook is reserved on corner (digit 0, no P on X).
            H = [chess.A8, chess.H8, chess.A1, chess.H1]
            for d0 in range(5):
                if wing_x == 0 and d0 != (1 if corner_x else 0):
                    continue
                if tU == 1 and d0 not in (0, 2):
                    continue
                for d1 in range(5):
                    if wing_x == 1 and d1 != (1 if corner_x else 0):
                        continue
                    if tU == 2 and d1 not in (0, 2):
                        continue
                    for d2 in range(5):
                        if tL == 1 and d2 not in (0, 2):
                            continue
                        for d3 in range(5):
                            if tL == 2 and d3 not in (0, 2):
                                continue
                            for fU in ([0] if (x_sq == chess.F7 or tU == 0) else [0, 1]):
                                for fL in ([0] if tL == 0 else [0, 1]):
                                    b = chess.Board()
                                    for kn in (chess.B1, chess.G1, chess.B8, chess.G8):
                                        b.remove_piece_at(kn)
                                    # Apply X -> Y
                                    b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                                    ds = [d0, d1, d2, d3]
                                    for j, h in enumerate(H):
                                        d = ds[j]
                                        if j == wing_x:
                                            if d == 1:
                                                b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                                # trapped knight on h
                                                b.set_piece_at(h, chess.Piece(chess.KNIGHT, chess.BLACK))
                                            continue
                                        if d >= 2:
                                            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                                        if d in (1, 3):
                                            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                        if d == 4:
                                            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                                    if fU:
                                        b.set_piece_at(chess.F6, b.remove_piece_at(chess.F7))
                                    if fL:
                                        b.set_piece_at(chess.F3, b.remove_piece_at(chess.F2))
                                    res = 0
                                    if tU == 1: res |= chess.BB_A8
                                    if tU == 2: res |= chess.BB_H8
                                    if tL == 1: res |= chess.BB_A1
                                    if tL == 2: res |= chess.BB_H1
                                    b.castling_rights = res
                                    for turn in (chess.WHITE, chess.BLACK):
                                        b.turn = turn
                                        # Check all legal rook captures of enemy pawns preserving castling rights
                                        for m in b.generate_legal_captures():
                                            if b.piece_type_at(m.from_square) == chess.ROOK and b.piece_type_at(m.to_square) == chess.PAWN:
                                                q = b.copy(stack=False)
                                                q.push(m)
                                                if q.castling_rights == res:
                                                    rook_pawn_caps += 1
                                                    raise AssertionError(f"Unexpected rook pawn cap: {name} {tag} {m}")
                                        # Also verify kings, bishops, queens have ZERO legal tag-preserving moves!
                                        for m in b.legal_moves:
                                            pt = b.piece_type_at(m.from_square)
                                            if pt in (chess.KING, chess.QUEEN, chess.BISHOP):
                                                q = b.copy(stack=False)
                                                q.push(m)
                                                assert q.castling_rights != res, (
                                                    f"Unexpected slider/king move: {name} {tag} {m} {b.fen()}"
                                                )
    assert rook_pawn_caps == 0
    print("[PASS] Zero pre-D slider rays to e1/e8, zero king/Q/B moves, zero tag-preserving rook-takes-pawn captures.")


def verify_exhaustive_case_split():
    """
    Enumerate EVERY possible Capture 2 before D for each of the 4 home diagonals:
      - Officer takes Officer
      - Officer (=Knight) takes Pawn (every pawn on board, home or stepped)
      - Pawn takes Knight (every pawn on board x every neighbor file)
      (Pawn takes Pawn impossible by rank gap >= 3; Pawn takes non-knight officer impossible
       since non-knight officers stay on ranks 1,2,7,8 and pawns capture onto ranks 3,4,5,6.)
    Classify every branch with min_blocked <= 13!
    """
    summary = defaultdict(list)
    all_checked = 0
    for x_sq, y_sq, name in HOME_DIAGS:
        xf, yf = chess.square_file(x_sq), chess.square_file(y_sq)
        # Base pawn placement after X7 -> Y6 (ignoring single steps on a/f/h, which preserve
        # strict ordering rank(Lower) <= 2 < 5 <= rank(Upper) on EVERY file!)
        def base_pawns():
            fp = [[] for _ in range(8)]
            for f in range(8):
                fp[f].append((1, True))   # Lower pawn on rank 2 (index 1)
                if f != xf:
                    fp[f].append((6, False))  # Upper pawn on rank 7 (index 6)
            fp[yf].append((5, False))  # Displaced Upper pawn on Y6 (index 5)
            return fp

        # 1. Officer takes Officer: pawn placement unchanged
        fp = base_pawns()
        mb, _, _ = blocked_pawn_count(fp)
        all_checked += 1
        assert mb == 15, (name, mb)  # 7 intact pairs + displaced Y6 = 15

        # 2. Knight takes Pawn (for every one of the 16 pawns!)
        for f in range(8):
            for idx, (r, col) in enumerate(base_pawns()[f]):
                fp = base_pawns()
                fp[f].pop(idx)
                mb, shape, per_file = blocked_pawn_count(fp)
                all_checked += 1
                if mb <= 13:
                    # Identify exact subcase
                    if f == yf and col is True:
                        cat = "Subcase 1a (already closed: Officer takes stationary Lower Y2)"
                    elif f not in (xf, yf):
                        # Could this pawn have stepped before D?
                        can_step = (f in (0, 5, 7))
                        cat = "Subcase 1a (stationary)" + (" + Subcase 1b (if stepped)" if can_step else "")
                    else:
                        raise AssertionError(f"Unexpected N x P <= 13: {name} f={f} r={r} col={col} mb={mb}")
                    summary[cat].append((name, f"N x {'L' if col else 'U'}_{'abcdefgh'[f]}", mb, shape))

        # 3. Pawn takes Knight (every pawn x every adjacent file W)
        for f in range(8):
            for idx, (r, col) in enumerate(base_pawns()[f]):
                for df in (-1, 1):
                    w = f + df
                    if not (0 <= w < 8):
                        continue
                    # Note: whether pawn started on home rank or stepped 1 rank,
                    # Lower lands on rank 3 or 4 (index 2 or 3) < 5 (Upper rank 6),
                    # Upper lands on rank 6 or 5 (index 5 or 4) > 2 (Lower rank 3)!
                    # Check BOTH home-rank and (if edge/f) stepped-rank capture!
                    step_ranks = [r]
                    if (f in (0, 5, 7)) and ((col and r == 1) or (not col and r == 6)):
                        step_ranks.append(r + (1 if col else -1))
                    for sr in step_ranks:
                        land_r = sr + (1 if col else -1)
                        # Check rank separation (no pawn-on-pawn possible)
                        fp = base_pawns()
                        fp[f].pop(idx)
                        fp[w].append((land_r, col))
                        mb, shape, per_file = blocked_pawn_count(fp)
                        all_checked += 1
                        if mb <= 13:
                            move_desc = f"{'L' if col else 'U'} {'abcdefgh'[f]}{sr+1}x{'abcdefgh'[w]}{land_r+1}"
                            if f == yf and col is True and w == xf:
                                assert sr == 1 and mb == 12
                                cat = "Already closed by Checkmate-47 (Lower Y2 x X3, 12 blocked)"
                            elif f == yf and col is True and w != xf:
                                assert sr == 1 and mb == 13 and shape == (0, 0, 2, 2, 2, 2, 2, 3)
                                cat = "Case 2 (Lower Y2 x W3, 13 blocked)"
                            elif f not in (xf, yf) and col is True and w == xf:
                                assert sr == 1 and mb == 13 and shape == (0, 0, 2, 2, 2, 2, 2, 3)
                                cat = "Subcase 1c (Lower Z2 x X3, 13 blocked)"
                            else:
                                raise AssertionError(
                                    f"UNEXPECTED P x N <= 13: {name} {move_desc} mb={mb} shape={shape}"
                                )
                            summary[cat].append((name, move_desc, mb, shape))

    print(f"[PASS] Exhaustively checked {all_checked} Capture-2 templates across all 4 home diagonals.")
    for cat, items in sorted(summary.items()):
        print(f"  {cat}: {len(items)} templates")
        for it in items:
            if "Case 2" in cat or "Subcase 1c" in cat or "Checkmate-47" in cat:
                print(f"    {it[0]} -> {it[1]} (min_blocked={it[2]})")
    # Assert exact counts for Subcase 1c and Case 2!
    assert len(summary["Subcase 1c (Lower Z2 x X3, 13 blocked)"]) == 2
    assert len(summary["Case 2 (Lower Y2 x W3, 13 blocked)"]) == 4
    assert len(summary["Already closed by Checkmate-47 (Lower Y2 x X3, 12 blocked)"]) == 4
    assert len(summary["Subcase 1a (already closed: Officer takes stationary Lower Y2)"]) == 4
    # Third-file N x P: 4 home diagonals x 6 third files x 2 colors = 48 templates
    n_1a_only = len(summary["Subcase 1a (stationary)"])
    n_1a_1b = len(summary["Subcase 1a (stationary) + Subcase 1b (if stepped)"])
    assert n_1a_only + n_1a_1b == 48, (n_1a_only, n_1a_1b)
    print(f"  Third-file N x P total: {n_1a_only + n_1a_1b} (stationary-only: {n_1a_only}, step-capable a/f/h: {n_1a_1b})")


def verify_remove_table_64():
    """Verify all 32 White-pawn and 32 J-reflected Black-pawn pre-deletion histories."""
    seen = {}
    max_len = 0
    max_tail_quiet = 0
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if chess.square_rank(sq) != 1:
            continue
        s, t = int(s_str), int(t_str)
        # Convention in remove.py: s=0 means White starts (board.turn=True), t=0 means White to move
        for mirror in (False, True):
            target_sq = chess.square_mirror(sq) if mirror else sq
            b = chess.Board()
            b.turn = (not bool(s)) ^ mirror
            last_reset = -1
            for ply, uci in enumerate(moves):
                m = chess.Move.from_uci(uci)
                if mirror:
                    m = chess.Move(chess.square_mirror(m.from_square), chess.square_mirror(m.to_square))
                assert b.is_legal(m) and not b.is_castling(m), (line, mirror, ply, m)
                if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN:
                    last_reset = ply
                b.push(m)
            ref = chess.Board()
            ref.remove_piece_at(target_sq)
            ref.turn = (not bool(t)) ^ mirror
            assert b.board_fen() == ref.board_fen(), (line, mirror)
            assert b.turn == ref.turn, (line, mirror)
            assert b.castling_rights == chess.BB_CORNERS, (line, mirror, b.castling_rights)
            assert not b.has_legal_en_passant(), (line, mirror)
            k = (target_sq, (not bool(s)) ^ mirror, b.turn)
            assert k not in seen
            seen[k] = len(moves)
            max_len = max(max_len, len(moves))
            max_tail_quiet = max(max_tail_quiet, len(moves) - 1 - last_reset)
    assert len(seen) == 64
    print(f"[PASS] Verified all 64 stationary-pawn removal histories (max len={max_len} plies, max post-capture quiet tail={max_tail_quiet} plies, all 4 castling rights preserved).")


def verify_f3_f6_force_third_capture():
    """
    Verify that after a7xb6 or h7xg6 before D, if a knight captures a moved f3-pawn (Nxf3+)
    or moved f6-pawn (Nxf6+), it is NEVER checkmate and EVERY legal tag-preserving reply
    is a 3rd capture (reducing material to 29 men).
    """
    checked = 0
    for x_sq, y_sq, name in [(chess.A7, chess.B6, "a7xb6"), (chess.H7, chess.G6, "h7xg6")]:
        for victim_sq, victim_color in [(chess.F3, chess.WHITE), (chess.F6, chess.BLACK)]:
            # Victim f-pawn could only have stepped before D if its side has a castling reservation!
            for tag in active_tags(x_sq):
                tU, tL = int(tag[0]), int(tag[1])
                if victim_color == chess.WHITE and tL == 0:
                    continue
                if victim_color == chess.BLACK and tU == 0:
                    continue
                # Even without knowing exact knight/rook placements, check the worst-case:
                # e-pawn and g-pawn of victim's color are ALWAYS on home rank (e2,g2 or e7,g7)
                # and unpinned (proved above!), and victim's king is RESERVED so cannot move!
                # Verify on a concrete board with ONLY the kings, reserved rook, e/g pawns, and checking knight:
                b = chess.Board.empty()
                b.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
                b.set_piece_at(chess.E8, chess.Piece(chess.KING, chess.BLACK))
                if victim_color == chess.WHITE:
                    b.set_piece_at(chess.E2, chess.Piece(chess.PAWN, chess.WHITE))
                    b.set_piece_at(chess.G2, chess.Piece(chess.PAWN, chess.WHITE))
                    b.set_piece_at(chess.F3, chess.Piece(chess.KNIGHT, chess.BLACK))
                    b.set_piece_at(chess.A1 if tL == 1 else chess.H1, chess.Piece(chess.ROOK, chess.WHITE))
                    b.castling_rights = chess.BB_A1 if tL == 1 else chess.BB_H1
                    b.turn = chess.WHITE
                else:
                    b.set_piece_at(chess.E7, chess.Piece(chess.PAWN, chess.BLACK))
                    b.set_piece_at(chess.G7, chess.Piece(chess.PAWN, chess.BLACK))
                    b.set_piece_at(chess.F6, chess.Piece(chess.KNIGHT, chess.WHITE))
                    b.set_piece_at(chess.A8 if tU == 1 else chess.H8, chess.Piece(chess.ROOK, chess.BLACK))
                    b.castling_rights = chess.BB_A8 if tU == 1 else chess.BB_H8
                    b.turn = chess.BLACK
                assert b.is_check() and not b.is_checkmate()
                # Every legal reply is either a king move (violates reservation!) or captures the knight!
                res = b.castling_rights
                tag_preserving = []
                for m in b.legal_moves:
                    q = b.copy(stack=False)
                    q.push(m)
                    if q.castling_rights == res:
                        tag_preserving.append(m)
                        assert b.is_capture(m) and m.to_square == victim_sq
                assert len(tag_preserving) == 2  # e x f and g x f
                checked += 1
    print(f"[PASS] Verified all {checked} (diagonal, victim f3/f6, tag) cases: Nxf3+/Nxf6+ is never mate and forces a 3rd capture.")


def verify_pawn31_families_for_p2k():
    """Verify that all 5 reversed Capture-1 diagonals for Subcase 1c + Case 2 are in pawn31/full.log for all 9 tags."""
    fams = set()
    for line in (PAWN31_DIR / "full.log").read_text().splitlines():
        t, src, dst, *_ = line.split()
        fams.add((t, int(src), int(dst)))
    needed = [
        (1, chess.C6, "b7xc6 (rev of b2xc3)"),
        (4, chess.D6, "e7xd6 (rev of e2xd3)"),
        (4, chess.F6, "e7xf6 (rev of e2xf3)"),
        (6, chess.F6, "g7xf6 (rev of g2xf3)"),
        (6, chess.H6, "g7xh6 (rev of g2xh3)"),
    ]
    for t in ["00"] + NONZERO_TAGS:
        for src, dst, label in needed:
            assert (t, src, dst) in fams, f"Missing {(t, src, dst)} ({label})"
    # Also check filter.log has ZERO misses for e-pawn (src=4)
    e_misses = [l for l in (PAWN31_DIR / "filter.log").read_text().splitlines()[2:] if l.split()[1].startswith("e")]
    assert len(e_misses) == 0
    print("[PASS] All 5 reversed Capture-1 diagonals present in pawn31/full.log for all 9 tags (0 misses for e-pawn).")


if __name__ == "__main__":
    verify_slider_rays_and_rook_captures()
    verify_exhaustive_case_split()
    verify_remove_table_64()
    verify_f3_f6_force_third_capture()
    verify_pawn31_families_for_p2k()
    print("ALL VERIFY_1A CHECKS PASSED!")
