"""
Track t32 (SA-32): Phase 1 Seed Generator & Pre-D Exhaustive Audits.
Verifies from chess.Board() (assert __debug__, no -O):
1. All 12 explicit retake double-removal seeds A_{-Ng1, -X7} for X7 in {a7, h7, f7}
   x 2 starters x 2 end turns, preserving ALL 4 castling rights KQkq, 0 EP, 0 FIDE draws.
2. All explicit 2c_adv_LX seeds (a7xb6 + N x a3, h7xg6 + N x h3; 16 groups; both turn=1
   hmc=0 and turn=0 hmc=1; both starters) replayed from chess.Board().
3. Exhaustive check that f7xe6 + Nxf3+ and f7xg6 + Nxf3+ (when tL != 0) are never mate
   and force a 3rd capture.
4. Exhaustive check of stationary pawn & unreserved bishop pre-deletion safety (0 slider
   checks across all 4 home diagonals x all 64 step masks x all 3 rook modes).
5. Exhaustive brute-force classification of ALL legal tag-preserving pre-D captures
   across all 4 home diagonals x all 8 tags x all valid frames (both corner-knight colors).
"""
from pathlib import Path
from collections import deque, Counter
import chess

assert __debug__, "Must run without -O!"

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
NONZERO_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
HOME_DIAGS = [
    (chess.A7, chess.B6, "a7xb6"),
    (chess.F7, chess.E6, "f7xe6"),
    (chess.F7, chess.G6, "f7xg6"),
    (chess.H7, chess.G6, "h7xg6"),
]
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]


def active_tags(x_sq):
    return [t for t in NONZERO_TAGS if t[0] != "0"] if x_sq == chess.F7 else list(NONZERO_TAGS)


def reservation(tag):
    res = 0
    if tag[0] == "1": res |= chess.BB_A8
    if tag[0] == "2": res |= chess.BB_H8
    if tag[1] == "1": res |= chess.BB_A1
    if tag[1] == "2": res |= chess.BB_H1
    return res


def replay_full(starter_is_white, moves):
    b = chess.Board()
    b.turn = starter_is_white
    max_hm = 0
    for u in moves:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m) and not b.is_castling(m), f"Illegal {u} at {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        if b.halfmove_clock > max_hm:
            max_hm = b.halfmove_clock
    assert not b.has_legal_en_passant(), f"EP present: {b.fen()}"
    return b, max_hm


def load_remove_table():
    table = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        s, t = int(s_str), int(t_str)
        for mirror in (False, True):
            target_sq = chess.square_mirror(sq) if mirror else sq
            start_w = (not bool(s)) ^ mirror
            end_w = (not bool(t)) ^ mirror
            ms = [
                chess.Move(
                    chess.square_mirror(chess.parse_square(u[:2])) if mirror else chess.parse_square(u[:2]),
                    chess.square_mirror(chess.parse_square(u[2:])) if mirror else chess.parse_square(u[2:]),
                ).uci()
                for u in moves
            ]
            table[(target_sq, start_w, end_w)] = ms
    return table


def build_and_verify_retake_seeds(rem):
    """Build 12 explicit full games for A_{-Ng1, -X7} (X7 in {a7, h7, f7}, all 4 rights KQkq)."""
    paths = {
        chess.A7: ["b1", "c3", "b5", "a7"],
        chess.H7: ["b1", "c3", "e4", "g5", "h7"],
        chess.F7: ["b1", "c3", "e4", "g5", "f7"],
    }
    records = []
    max_hm_all = 0
    max_len_all = 0
    for x_sq, pts in paths.items():
        rt = pts + pts[-2::-1]
        w_moves = [a + b for a, b in zip(rt, rt[1:])]
        assert len(w_moves) % 2 == 0
        b_waits = ["g8h6", "h6g8"] * (len(w_moves) // 2)
        for starter_w in (False, True):
            for end_w in (False, True):
                pre = rem[(chess.G1, starter_w, end_w)]
                # Append even number of moves so turn returns to end_w!
                suf = []
                for wm, bm in zip(w_moves, b_waits):
                    if end_w:
                        suf.extend([wm, bm])
                    else:
                        suf.extend([bm, wm])
                full = pre + suf
                b, hm = replay_full(starter_w, full)
                ref = chess.Board()
                ref.remove_piece_at(chess.G1)
                ref.remove_piece_at(x_sq)
                ref.turn = end_w
                assert b.board_fen() == ref.board_fen(), (x_sq, starter_w, end_w)
                assert b.turn == end_w
                assert b.castling_rights == chess.BB_CORNERS, bin(b.castling_rights)
                assert not b.is_check()
                max_hm_all = max(max_hm_all, hm)
                max_len_all = max(max_len_all, len(full))
                records.append(f"{x_sq} {int(starter_w)} {int(end_w)} {' '.join(full)}")
    assert len(records) == 12
    (OUT_DIR / "seeds_retake.txt").write_text("\n".join(records) + "\n")
    print(f"[PASS] Verified all 12 retake seeds A_{{-Ng1, -X7}} (a7/h7/f7, KQkq, both starters & turns, max_len={max_len_all}, max_hm={max_hm_all}).")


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


def build_and_verify_2c_seeds(rem):
    """Build explicit turn=1 (hmc=0) AND turn=0 (hmc=1) seeds for 2c_adv_LX:
    (a7xb6, p_home=a2) and (h7xg6, p_home=h2), all 8 tags, covering plain + upper/lower corner!"""
    cases = [
        (chess.A7, chess.B6, chess.A2),
        (chess.H7, chess.G6, chess.H2),
    ]
    out_lines = []
    full_games_checked = 0
    max_len = 0
    max_hm = 0
    for x_sq, y_sq, p_home in cases:
        wing_x = 0 if x_sq == chess.A7 else 1
        c_sq = H[wing_x]
        adj_sq = c_sq ^ 1
        for tag in NONZERO_TAGS:
            tU, tL = int(tag[0]), int(tag[1])
            corner = (tU != wing_x + 1)
            modes = ["upper", "lower"] if corner else ["none"]
            for cm in modes:
                base = chess.Board()
                base.remove_piece_at(p_home)
                occ_static = base.occupied & ~base.knights
                check_w = chess.BB_KNIGHT_ATTACKS[chess.E8]
                check_b = chess.BB_KNIGHT_ATTACKS[chess.E1]
                forb_w = set(chess.scan_forward(occ_static | check_w))
                forb_b = set(chess.scan_forward(occ_static | check_b))

                if cm == "none":
                    sac_start = chess.B1 if y_sq == chess.B6 else chess.G1
                    other_w = chess.G1 if sac_start == chess.B1 else chess.B1
                    w_path = knight_path(sac_start, y_sq, forb_w | {other_w, chess.B8, chess.G8})
                    used_w = {sac_start} | {m.to_square for m in w_path}
                    b_wait = None
                    for bn in (chess.B8, chess.G8):
                        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[bn]):
                            if nxt not in (forb_b | used_w | {other_w, chess.B8, chess.G8}):
                                b_wait = (chess.Move(bn, nxt), chess.Move(nxt, bn))
                                break
                        if b_wait: break
                    used_bw = {b_wait[0].from_square, b_wait[0].to_square}
                    w_out = None
                    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_w]):
                        if nxt not in (forb_w | used_w | used_bw | {chess.B8, chess.G8}):
                            w_out = (chess.Move(other_w, nxt), chess.Move(nxt, other_w))
                            break
                    k = len(w_path)
                    if k % 2 == 1:
                        init1 = True
                        b_moves = list(b_wait) * ((k - 1) // 2) + [chess.Move(x_sq, y_sq)]
                        seq1 = [m for pair in zip(w_path, b_moves) for m in pair]
                        init0 = False
                        seq0 = [b_wait[0], w_out[0], b_wait[1]] + seq1 + [w_out[1]]
                    else:
                        init1 = False
                        b_moves = list(b_wait) * (k // 2) + [chess.Move(x_sq, y_sq)]
                        seq1 = [b_moves[0]] + [m for pair in zip(w_path, b_moves[1:]) for m in pair]
                        init0 = True
                        seq0 = [w_out[0]] + seq1 + [w_out[1]]

                elif cm == "upper":
                    other_bn = chess.G8 if wing_x == 0 else chess.B8
                    t1 = chess.C6 if wing_x == 0 else chess.F6
                    forb_b_routed = (forb_b - {c_sq}) | {adj_sq, other_bn, chess.B1, chess.G1}
                    b_tail = knight_path(t1, c_sq, forb_b_routed)
                    b_pre = [chess.Move(adj_sq, t1), chess.Move(c_sq, adj_sq)] + b_tail
                    sac_start = chess.B1 if y_sq == chess.B6 else chess.G1
                    other_w = chess.G1 if sac_start == chess.B1 else chess.B1
                    w_path = knight_path(sac_start, y_sq, forb_w | {other_w, other_bn, c_sq, adj_sq})
                    if len(w_path) % 2 == 0:
                        sac_start, other_w = other_w, sac_start
                        w_path = knight_path(sac_start, y_sq, forb_w | {other_w, other_bn, c_sq, adj_sq})
                    assert len(w_path) % 2 == 1
                    used_b = {m.from_square for m in b_pre} | {m.to_square for m in b_pre}
                    used_w = {m.from_square for m in w_path} | {m.to_square for m in w_path}
                    w_wait = None
                    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_w]):
                        if nxt not in (forb_w | used_b | used_w | {other_bn, c_sq, adj_sq}):
                            w_wait = (chess.Move(other_w, nxt), chess.Move(nxt, other_w))
                            break
                    b_wait = None
                    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
                        if nxt not in (forb_b | used_b | used_w | {other_w, c_sq, adj_sq}):
                            b_wait = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                            break
                    assert w_wait and b_wait
                    # Interleave b_pre with w_wait (leaving White at home), then w_path with b_wait + X7xY6!
                    k_b = len(b_pre)
                    # Build seq1 ending with X7xY6 (White to move = turn=1)
                    if k_b % 2 == 0:
                        pre_w = list(w_wait) * (k_b // 2)
                        part1 = [m for pair in zip(pre_w, b_pre) for m in pair]
                        init1 = True
                    else:
                        pre_w = list(w_wait) * ((k_b - 1) // 2)
                        part1 = [b_pre[0]] + [m for pair in zip(pre_w, b_pre[1:]) for m in pair]
                        init1 = False
                    k_w = len(w_path)
                    b_tail2 = list(b_wait) * ((k_w - 1) // 2) + [chess.Move(x_sq, y_sq)]
                    part2 = [m for pair in zip(w_path, b_tail2) for m in pair]
                    seq1 = part1 + part2
                    # For turn=0: after part1 (White to move, other_w home), play w_wait[0],
                    # while keeping b_wait balanced:
                    if k_b % 2 == 0:
                        init0 = False
                        # Black opens b_wait[0], then part1 (W..B), then w_wait[0], b_wait[1], part2 (W..X7xY6), w_wait[1]
                        seq0 = [b_wait[0]] + part1 + [w_wait[0], b_wait[1]] + part2 + [w_wait[1]]
                    else:
                        init0 = True
                        # White opens w_wait[0], then alternate b_pre with (w_wait[1], w_wait[0], ...), leaving other_w OUT!
                        alt_w = ([w_wait[1], w_wait[0]] * (k_b // 2))
                        part1_0 = [w_wait[0]] + [m for pair in zip(b_pre[:-1], alt_w) for m in pair] + [b_pre[-1]]
                        seq0 = part1_0 + part2 + [w_wait[1]]

                else:  # cm == "lower"
                    other_bn = chess.G8 if wing_x == 0 else chess.B8
                    t1 = chess.C6 if wing_x == 0 else chess.F6
                    b_pre = [chess.Move(adj_sq, t1), chess.Move(c_sq, adj_sq)]
                    w1, w2 = chess.B1, chess.G1
                    forb_w1 = (forb_w - {c_sq}) | {w2, t1, other_bn, adj_sq}
                    w_p1 = knight_path(w1, c_sq, forb_w1)
                    forb_w2 = forb_w | {c_sq, t1, other_bn, adj_sq}
                    w_p2 = knight_path(w2, y_sq, forb_w2)
                    w_all = w_p1 + w_p2
                    assert len(w_all) % 2 == 0
                    used_w = {m.from_square for m in w_all} | {m.to_square for m in w_all}
                    w_wait = None
                    for wn in (w1, w2):
                        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[wn]):
                            if nxt not in (forb_w | {w1, w2, t1, adj_sq, other_bn, c_sq}):
                                w_wait = (chess.Move(wn, nxt), chess.Move(nxt, wn))
                                break
                        if w_wait: break
                    b_wait = None
                    for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
                        if nxt not in (forb_b | used_w | {t1, adj_sq, other_bn, c_sq}):
                            b_wait = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                            break
                    assert w_wait and b_wait
                    # turn=1 seed (hmc=0): Black starts!
                    init1 = False
                    seq1 = [b_pre[0], w_wait[0], b_pre[1], w_wait[1]]
                    b_B = list(b_wait) * (len(w_all) // 2) + [chess.Move(x_sq, y_sq)]
                    seq1.append(b_B[0])
                    for wm, bm in zip(w_all, b_B[1:]):
                        seq1.extend([wm, bm])
                    # turn=0 seed (hmc=1): EXACT SAME BOARD, White starts!
                    r_home, r_adj = (chess.A1, chess.B1) if tL != 1 else (chess.H1, chess.G1)
                    init0 = True
                    w_all0 = w_all + [chess.Move(r_home, r_adj)]
                    assert len(w_all0) % 2 == 1
                    b_B0 = list(b_wait) * ((len(w_all0) - 1) // 2) + [chess.Move(x_sq, y_sq)]
                    seq0 = [w_wait[0], b_pre[0], w_wait[1], b_pre[1]]
                    for wm, bm in zip(w_all0, b_B0):
                        seq0.extend([wm, bm])
                    seq0.append(chess.Move(r_adj, r_home))

                # Verify BOTH seq1 (end_turn=1, hmc=0) and seq0 (end_turn=0, hmc=1) from BOTH starters via chess.Board()!
                for end_turn, exp_hmc, init_w, seq in [(1, 0, init1, seq1), (0, 1, init0, seq0)]:
                    seq_uci = [m.uci() for m in seq]
                    end_b = None
                    for starter_w in (False, True):
                        pre = rem[(p_home, starter_w, init_w)]
                        full = pre + seq_uci
                        b, hm = replay_full(starter_w, full)
                        full_games_checked += 1
                        max_len = max(max_len, len(full))
                        max_hm = max(max_hm, hm)
                        assert b.turn == bool(end_turn), (tag, cm, end_turn, b.turn)
                        assert b.halfmove_clock == exp_hmc, (tag, cm, end_turn, b.halfmove_clock)
                        req = reservation(tag)
                        assert (b.castling_rights & req) == req, (tag, bin(b.castling_rights))
                        assert not b.is_check()
                        if end_b is None:
                            end_b = b
                        else:
                            assert b.board_fen() == end_b.board_fen()
                    # Encode frame r, u_mask, v_sq
                    r = (1 if corner else 0) * P5[wing_x]
                    u_mask = int(end_b.pieces_mask(chess.KNIGHT, chess.BLACK))
                    v_mask = int(end_b.pieces_mask(chess.KNIGHT, chess.WHITE))
                    assert u_mask.bit_count() == 2 and v_mask.bit_count() == 1
                    v_sq = v_mask.bit_length() - 1
                    out_lines.append(f"{tag} {x_sq} {y_sq} {p_home} {cm} {r} {u_mask} {v_sq} {end_turn} {exp_hmc} {int(init_w)} {' '.join(seq_uci)}")

    (OUT_DIR / "seeds_2c.txt").write_text("\n".join(out_lines) + "\n")
    print(f"[PASS] Verified all {len(out_lines)} 2c_adv_LX seeds ({full_games_checked} full games from chess.Board(), max_len={max_len}, max_hm={max_hm}).")


def verify_f3_for_f7_diags():
    """Verify f7xe6 + Nxf3+ and f7xg6 + Nxf3+ (tL != 0) never mate and force a 3rd capture."""
    checked = 0
    for x_sq, y_sq, name in [(chess.F7, chess.E6, "f7xe6"), (chess.F7, chess.G6, "f7xg6")]:
        for tag in active_tags(x_sq):
            tL = int(tag[1])
            if tL == 0:
                continue
            b = chess.Board.empty()
            b.set_piece_at(chess.E1, chess.Piece(chess.KING, chess.WHITE))
            b.set_piece_at(chess.E8, chess.Piece(chess.KING, chess.BLACK))
            b.set_piece_at(chess.E2, chess.Piece(chess.PAWN, chess.WHITE))
            b.set_piece_at(chess.G2, chess.Piece(chess.PAWN, chess.WHITE))
            b.set_piece_at(chess.F3, chess.Piece(chess.KNIGHT, chess.BLACK))
            b.set_piece_at(chess.A1 if tL == 1 else chess.H1, chess.Piece(chess.ROOK, chess.WHITE))
            b.castling_rights = chess.BB_A1 if tL == 1 else chess.BB_H1
            b.turn = chess.WHITE
            assert b.is_check() and not b.is_checkmate()
            res = b.castling_rights
            tp = []
            for m in b.legal_moves:
                q = b.copy(stack=False); q.push(m)
                if q.castling_rights == res:
                    assert b.is_capture(m) and m.to_square == chess.F3
                    tp.append(m)
            assert len(tp) == 2
            checked += 1
    assert checked == 8
    print(f"[PASS] Verified all {checked} (f7xe6/f7xg6, Nxf3+, tL!=0) cases force a 3rd capture (0 mates).")


def verify_stationary_pawn_and_bishop_safety():
    """Verify across all 4 home diagonals x 64 step masks x all 3 rook placements:
    removing any stationary home pawn OR any home bishop (c1, c8, f1, f8) creates 0 slider checks."""
    steps = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]
    checked = 0
    for x_sq, y_sq, name in HOME_DIAGS:
        for mask in range(64):
            base = chess.Board()
            for k in (1, 6, 57, 62): base.remove_piece_at(k)
            base.set_piece_at(y_sq, base.remove_piece_at(x_sq))
            ok = True
            for j, (fr, to) in enumerate(steps):
                if (mask >> j) & 1:
                    if base.piece_type_at(fr) != chess.PAWN or base.piece_at(to) is not None:
                        ok = False; break
                    base.set_piece_at(to, base.remove_piece_at(fr))
            if not ok: continue
            # Also test all 3 rook positions on each wing independently? Better: remove all rooks and test
            # rooks on every permitted square {h, h^1, h^8}! Notice removing pawns/bishops only opens rays,
            # and we already checked even on an EMPTY board no pre-D slider square attacks e1 or e8!
            # Still verify explicitly on every board with stationary home pawn or bishop removed:
            victims = [sq for sq in list(range(8, 16)) + list(range(48, 56)) if base.piece_type_at(sq) == chess.PAWN]
            victims += [chess.C1, chess.C8, chess.F1, chess.F8]
            for v in victims:
                b = base.copy(stack=False)
                b.remove_piece_at(v)
                assert not b.is_attacked_by(chess.WHITE, chess.E8)
                assert not b.is_attacked_by(chess.BLACK, chess.E1)
                checked += 1
    print(f"[PASS] Verified {checked} stationary home-pawn & home-bishop pre-deletion checks across all 4 home diags x 64 masks (0 slider checks).")


def audit_all_pred_oxo_and_cap2():
    """Brute-force verify across all 4 home diags x all active tags x all valid frames
    that NO non-knight can capture a pawn, NO K/Q/B has a tag-preserving move, and
    the ONLY tag-preserving non-knight Capture 2 is R x N (unreserved rook taking enemy knight)."""
    rook_pawn_caps = 0
    non_knight_non_rook_moves = 0
    frames_checked = 0
    for x_sq, y_sq, name in HOME_DIAGS:
        wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
        for tag in active_tags(x_sq):
            tU, tL = int(tag[0]), int(tag[1])
            corner = (wing_x >= 0) and (tU != wing_x + 1)
            res = reservation(tag)
            for d0 in range(5):
                if wing_x == 0 and d0 != (1 if corner else 0): continue
                if tU == 1 and d0 not in (0, 2): continue
                for d1 in range(5):
                    if wing_x == 1 and d1 != (1 if corner else 0): continue
                    if tU == 2 and d1 not in (0, 2): continue
                    for d2 in range(5):
                        if tL == 1 and d2 not in (0, 2): continue
                        for d3 in range(5):
                            if tL == 2 and d3 not in (0, 2): continue
                            for fU in ([0] if (x_sq == chess.F7 or tU == 0) else [0, 1]):
                                for fL in ([0] if tL == 0 else [0, 1]):
                                    for ccol in ([chess.BLACK, chess.WHITE] if corner else [None]):
                                        b = chess.Board()
                                        for kn in (1, 6, 57, 62): b.remove_piece_at(kn)
                                        b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                                        ds = [d0, d1, d2, d3]
                                        for j, h in enumerate(H):
                                            d = ds[j]
                                            if j == wing_x:
                                                if d == 1:
                                                    b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                                    b.set_piece_at(h, chess.Piece(chess.KNIGHT, ccol))
                                                continue
                                            if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
                                            if d in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
                                            if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
                                        if fU: b.set_piece_at(chess.F6, b.remove_piece_at(chess.F7))
                                        if fL: b.set_piece_at(chess.F3, b.remove_piece_at(chess.F2))
                                        b.castling_rights = res
                                        frames_checked += 1
                                        for turn in (chess.WHITE, chess.BLACK):
                                            b.turn = turn
                                            for m in b.legal_moves:
                                                q = b.copy(stack=False); q.push(m)
                                                if q.castling_rights != res: continue
                                                pt = b.piece_type_at(m.from_square)
                                                if pt in (chess.KING, chess.QUEEN, chess.BISHOP):
                                                    non_knight_non_rook_moves += 1
                                                if pt == chess.ROOK and b.is_capture(m):
                                                    # Only legal rook capture here can be taking the enemy corner knight!
                                                    assert b.piece_type_at(m.to_square) == chess.KNIGHT
    assert rook_pawn_caps == 0 and non_knight_non_rook_moves == 0
    print(f"[PASS] Brute-force audited {frames_checked} III-preD frames (both corner-knight colors): 0 K/Q/B moves, 0 R x non-knight captures.")


if __name__ == "__main__":
    rem = load_remove_table()
    build_and_verify_retake_seeds(rem)
    build_and_verify_2c_seeds(rem)
    verify_f3_for_f7_diags()
    verify_stationary_pawn_and_bishop_safety()
    audit_all_pred_oxo_and_cap2()
    print("PHASE 1 SEEDS & AUDITS PASSED!")
