"""
Generate and python-chess-verify BOTH turn=1 (hmc=0) AND turn=0 (hmc=1) paired seeds
for Subcase 1b (200 seed records total = 400 full White-first/Black-first games from
the standard initial array!).

Every seed starts from Checkmate-32-Proof/remove(p_home) (verified reachable from BOTH
starters at BOTH turns with all 4 castling rights preserved), then plays an explicit
legal tag-preserving sequence:
  - end_turn == 1 (Lower/White to move): ends directly with Black's X7 x Y6 (halfmove_clock = 0).
  - end_turn == 0 (Upper/Black to move): ends with Black's X7 x Y6 followed by 1 quiet
    tag-preserving White move returning a temporarily displaced White knight or unreserved
    White rook to its home square (exact same board as end_turn == 1, halfmove_clock = 1!).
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

HOME_DIAGS = [
    (chess.A7, chess.B6),
    (chess.F7, chess.E6),
    (chess.F7, chess.G6),
    (chess.H7, chess.G6),
]
EDGE_HOMES = [chess.A7, chess.H7, chess.A2, chess.H2]  # a7=48, h7=55, a2=8, h2=15
NONZERO_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
H = [chess.A8, chess.H8, chess.A1, chess.H1]


def active_tags(x_sq):
    return [t for t in NONZERO_TAGS if t[0] != "0"] if x_sq == chess.F7 else list(NONZERO_TAGS)


def reservation(tag):
    res = 0
    if tag[0] == "1": res |= chess.BB_A8
    if tag[0] == "2": res |= chess.BB_H8
    if tag[1] == "1": res |= chess.BB_A1
    if tag[1] == "2": res |= chess.BB_H1
    return res


def load_all_64_remove():
    table = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if chess.square_rank(sq) != 1:
            continue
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
    assert len(table) == 64
    return table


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
    raise RuntimeError(f"No knight path {chess.square_name(start)} -> {chess.square_name(goal)}")


def build_seed_pair(x_sq, y_sq, p_home, tag, corner_mode):
    """
    Construct BOTH:
      - turn=1 seed (ends with X7 x Y6, halfmove_clock=0)
      - turn=0 seed (ends with X7 x Y6 + 1 quiet White move, EXACT SAME board, halfmove_clock=1)
    Returns [(end_turn, hmc, init_turn, moves_uci, end_board), ...].
    """
    wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
    assert (corner_mode == "none") or (wing_x in (0, 1))
    tL = int(tag[1])

    base = chess.Board()
    base.remove_piece_at(p_home)
    occ_static = base.occupied & ~base.knights
    check_w = chess.BB_KNIGHT_ATTACKS[chess.E8]
    check_b = chess.BB_KNIGHT_ATTACKS[chess.E1]
    forb_w = set(chess.scan_forward(occ_static | check_w))
    forb_b = set(chess.scan_forward(occ_static | check_b))

    if corner_mode == "none":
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
            if b_wait:
                break
        assert b_wait is not None
        # Find safe out/back for other_w not colliding with w_path or b_wait!
        used_bw = {b_wait[0].from_square, b_wait[0].to_square}
        w_out = None
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_w]):
            if nxt not in (forb_w | used_w | used_bw | {chess.B8, chess.G8}):
                w_out = (chess.Move(other_w, nxt), chess.Move(nxt, other_w))
                break
        assert w_out is not None

        k = len(w_path)
        if k % 2 == 1:
            # turn=1: White starts (k W, k B)
            init1 = True
            b_moves = list(b_wait) * ((k - 1) // 2) + [chess.Move(x_sq, y_sq)]
            seq1 = []
            for wm, bm in zip(w_path, b_moves):
                seq1.extend([wm, bm])
            # turn=0: Black starts with b_wait[0], W plays w_out[0], B plays b_wait[1], then seq1, then w_out[1]!
            # Total: k+2 B, k+2 W -> Black starts, White ends!
            init0 = False
            seq0 = [b_wait[0], w_out[0], b_wait[1]] + seq1 + [w_out[1]]
        else:
            # turn=1: Black starts (k+1 B, k W)
            init1 = False
            b_moves = list(b_wait) * (k // 2) + [chess.Move(x_sq, y_sq)]
            seq1 = [b_moves[0]]
            for wm, bm in zip(w_path, b_moves[1:]):
                seq1.extend([wm, bm])
            # turn=0: White starts with w_out[0], then seq1 (B..B), then w_out[1]!
            # Total: k+2 W, k+1 B -> White starts, White ends!
            init0 = True
            seq0 = [w_out[0]] + seq1 + [w_out[1]]

    elif corner_mode == "upper":
        c_sq = chess.A8 if wing_x == 0 else chess.H8
        adj_sq = c_sq ^ 1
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

        nB1, nW2 = len(b_pre), len(w_path)
        seq1 = []
        if nB1 % 2 == 1:
            init1 = False
            w_A = list(w_wait) * ((nB1 - 1) // 2)
            seq1.append(b_pre[0])
            for wm, bm in zip(w_A, b_pre[1:]):
                seq1.extend([wm, bm])
        else:
            init1 = True
            w_A = list(w_wait) * (nB1 // 2)
            for wm, bm in zip(w_A, b_pre):
                seq1.extend([wm, bm])
        b_B = list(b_wait) * ((nW2 - 1) // 2) + [chess.Move(x_sq, y_sq)]
        for wm, bm in zip(w_path, b_B):
            seq1.extend([wm, bm])

        # For turn=0: other_w ends at home after Phase A (it only shuttled w_wait in Phase A,
        # and stayed idle throughout Phase B!). So instead of finishing the last w_wait[1] in Phase A
        # (or adding one extra w_wait[0] at the start of Phase A!), we let other_w sit at w_wait[0].to_square
        # during Phase B and play w_wait[1] as the VERY LAST MOVE after X7 x Y6!
        # Let's make sure w_wait[0].to_square doesn't collide with b_wait[0].to_square:
        if w_wait[0].to_square == b_wait[0].to_square:
            # Find another b_wait not touching w_wait[0].to_square
            b_wait2 = None
            for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
                if nxt not in (forb_b | used_b | used_w | {other_w, c_sq, adj_sq, w_wait[0].to_square}):
                    b_wait2 = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                    break
            assert b_wait2 is not None
            b_wait = b_wait2
            b_B = list(b_wait) * ((nW2 - 1) // 2) + [chess.Move(x_sq, y_sq)]
            # Rebuild seq1 with non-colliding b_wait too
            seq1 = seq1[:len(seq1) - 2 * nW2]
            for wm, bm in zip(w_path, b_B):
                seq1.extend([wm, bm])

        # Phase A for turn=0: White plays an ODD number of w_wait half-steps (ending with other_w OUT!),
        # Phase B plays w_path + b_B (ending with X7 x Y6), then White plays w_wait[1] (returning other_w HOME)!
        seq0 = []
        if nB1 % 2 == 1:
            # Black plays nB1 (odd) moves in Phase A. For White to play nB1 (odd!) half-steps
            # ending at Phase A with Black's last move -> White starts Phase A!
            init0 = True
            w_A0 = list(w_wait) * ((nB1 - 1) // 2) + [w_wait[0]]
            for wm, bm in zip(w_A0, b_pre):
                seq0.extend([wm, bm])
        else:
            # Black plays nB1 (even) moves in Phase A. For White to play nB1-1 (odd!) half-steps
            # ending with Black's last move -> Black starts Phase A!
            init0 = False
            w_A0 = list(w_wait) * ((nB1 - 2) // 2) + [w_wait[0]]
            seq0.append(b_pre[0])
            for wm, bm in zip(w_A0, b_pre[1:]):
                seq0.extend([wm, bm])
        for wm, bm in zip(w_path, b_B):
            seq0.extend([wm, bm])
        seq0.append(w_wait[1])

    elif corner_mode == "lower":
        c_sq = chess.A8 if wing_x == 0 else chess.H8
        adj_sq = c_sq ^ 1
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
            if w_wait:
                break
        b_wait = None
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
            if nxt not in (forb_b | used_w | {t1, adj_sq, other_bn, c_sq}):
                b_wait = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                break
        assert w_wait and b_wait

        # turn=1 seed: Black starts Phase A (len 4), then Black starts Phase B (len 2*len(w_all)+1)
        init1 = False
        seq1 = [b_pre[0], w_wait[0], b_pre[1], w_wait[1]]
        b_B = list(b_wait) * (len(w_all) // 2) + [chess.Move(x_sq, y_sq)]
        seq1.append(b_B[0])
        for wm, bm in zip(w_all, b_B[1:]):
            seq1.extend([wm, bm])

        # turn=0 seed: Both b1 and g1 are empty once w1 and w2 finish moving!
        # Pick an UNRESERVED White rook: Ra1<->b1 if tL != 1 else Rh1<->g1.
        r_home, r_adj = (chess.A1, chess.B1) if tL != 1 else (chess.H1, chess.G1)
        # Insert `r_home -> r_adj` at the END of w_all (after both w1 and w2 have vacated b1 and g1!),
        # and play `r_adj -> r_home` as the VERY LAST MOVE after X7 x Y6!
        # Now w_all0 = w_all + [r_home -> r_adj] has ODD length!
        # Phase B0 starts with WHITE (w_all0[0]), alternates with (len(w_all0)-1) b_wait moves + B_cap,
        # then ends with WHITE playing `r_adj -> r_home`!
        # For Phase B0 to start with WHITE, Phase A0 must end with BLACK (b_pre[1])!
        # Since b_pre has length 2 (even), Phase A0 starts with WHITE (`w_wait[0], b_pre[0], w_wait[1], b_pre[1]`)!
        init0 = True
        w_all0 = w_all + [chess.Move(r_home, r_adj)]
        assert len(w_all0) % 2 == 1
        b_B0 = list(b_wait) * ((len(w_all0) - 1) // 2) + [chess.Move(x_sq, y_sq)]
        seq0 = [w_wait[0], b_pre[0], w_wait[1], b_pre[1]]
        for wm, bm in zip(w_all0, b_B0):
            seq0.extend([wm, bm])
        seq0.append(chess.Move(r_adj, r_home))
    else:
        raise ValueError(corner_mode)

    # STRICTLY REPLAY AND VERIFY BOTH SEEDS!
    results = []
    res = reservation(tag)
    for end_turn, exp_hmc, init_turn, seq in [(1, 0, init1, seq1), (0, 1, init0, seq0)]:
        b = chess.Board()
        b.remove_piece_at(p_home)
        b.turn = init_turn
        for idx, m in enumerate(seq):
            assert b.is_legal(m), f"Illegal {m} at ply {idx} for {(x_sq, y_sq, p_home, tag, corner_mode, end_turn)}: {b.fen()}"
            is_cap_ply = (idx == len(seq) - 1) if end_turn == 1 else (idx == len(seq) - 2)
            assert b.is_capture(m) == is_cap_ply, f"Unexpected cap {m} at ply {idx}"
            assert not b.is_castling(m)
            b.push(m)
            assert (b.castling_rights & res) == res, f"Lost reservation at ply {idx}: {m}"
            assert not b.is_fivefold_repetition() and not b.is_seventyfive_moves()
        assert b.turn == bool(end_turn)
        assert b.halfmove_clock == exp_hmc, (end_turn, b.halfmove_clock, exp_hmc)
        assert not b.has_legal_en_passant()
        assert b.occupied.bit_count() == 30
        assert not b.is_check()
        results.append((end_turn, exp_hmc, init_turn, [m.uci() for m in seq], b))
    # Verify BOTH seeds produce the EXACT SAME 30-man board!
    assert results[0][4].board_fen() == results[1][4].board_fen()
    return results


def encode_frame_and_knights(b, x_sq, y_sq, p_home):
    wing_p = H.index(p_home ^ 8)
    wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
    r = 0
    for j, h in enumerate(H):
        if j == wing_p:
            if b.piece_type_at(h) == chess.ROOK: d = 0
            elif b.piece_type_at(h ^ 1) == chess.ROOK: d = 1
            elif b.piece_type_at(h ^ 8) == chess.ROOK: d = 2
            else: raise AssertionError(f"Rook missing on wing_p {j}")
        elif j == wing_x:
            if b.piece_type_at(h) == chess.ROOK: d = 0
            elif b.piece_type_at(h ^ 1) == chess.ROOK: d = 1
            else: raise AssertionError(f"Rook missing on wing_x {j}")
        else:
            step = (b.piece_type_at(h ^ 8) != chess.PAWN)
            if b.piece_type_at(h ^ 8) == chess.ROOK: d = 4
            else: d = 2 * int(step) + int(b.piece_type_at(h ^ 1) == chess.ROOK)
        r += d * (5 ** j)
    if x_sq != chess.F7 and b.piece_type_at(chess.F7) != chess.PAWN:
        r += 625
    if b.piece_type_at(chess.F2) != chess.PAWN:
        r += 1250
    u_mask = int(b.knights & b.occupied_co[chess.BLACK])
    v_set = list(b.pieces(chess.KNIGHT, chess.WHITE))
    assert u_mask.bit_count() == 2 and len(v_set) == 1
    return r, u_mask, v_set[0]


def main():
    rem64 = load_all_64_remove()
    out_lines = []
    max_full_len = 0
    for x_sq, y_sq in HOME_DIAGS:
        xf = chess.square_file(x_sq)
        wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
        for p_home in EDGE_HOMES:
            if chess.square_file(p_home) == xf:
                continue
            for tag in active_tags(x_sq):
                tU = int(tag[0])
                corner = (wing_x >= 0) and (tU != wing_x + 1)
                modes = ["upper", "lower"] if corner else ["none"]
                res = reservation(tag)
                for cm in modes:
                    pair = build_seed_pair(x_sq, y_sq, p_home, tag, cm)
                    for end_turn, hmc, init_turn, moves, b_ref in pair:
                        r, u_mask, v_sq = encode_frame_and_knights(b_ref, x_sq, y_sq, p_home)
                        # Verify BOTH full games (White-first & Black-first) from standard initial array!
                        for start_w in (True, False):
                            full = rem64[(p_home, start_w, init_turn)] + moves
                            b = chess.Board()
                            b.turn = start_w
                            for uci in full:
                                m = chess.Move.from_uci(uci)
                                assert b.is_legal(m) and not b.is_castling(m)
                                b.push(m)
                                assert (b.castling_rights & res) == res
                                assert not b.is_fivefold_repetition() and not b.is_seventyfive_moves()
                            assert b.board_fen() == b_ref.board_fen()
                            assert b.turn == bool(end_turn)
                            assert b.halfmove_clock == hmc
                            assert not b.has_legal_en_passant()
                            max_full_len = max(max_full_len, len(full))
                        # Format: tag x y p_home cm r u_mask v_sq end_turn hmc init_turn moves...
                        out_lines.append(
                            f"{tag} {x_sq} {y_sq} {p_home} {cm} {r} {u_mask} {v_sq} {end_turn} {hmc} {int(init_turn)} {' '.join(moves)}"
                        )
    assert len(out_lines) == 200
    out_path = Path("/Users/computer/checkmate-work/tracks/t03_home_preD/seeds_1b.txt")
    out_path.write_text("\n".join(out_lines) + "\n")
    print(f"[PASS] Generated & python-chess-verified {len(out_lines)} Subcase 1b seeds (100 turn=1 + 100 turn=0 = 400 full games, max full len={max_full_len} plies) -> {out_path}")


if __name__ == "__main__":
    main()
