"""
Track t32 (SA-32): Verified Seed Generator for III-preD N x R (all 68 (diag, tag, R) jobs).
Starts from Checkmate-32-Proof/remove(R) (R in {Ra8, Rh8, Ra1, Rh1}, preserving all 3 other
castling rights, both starters, both turns, verified from chess.Board()!).
For every job, constructs explicitly replayed seeds covering BOTH bipartite components
(both starters from chess.Board(), 0 EP, 0 FIDE draws, exact required castling rights!).
"""
from pathlib import Path
from collections import deque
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
    (chess.A7, chess.B6),
    (chess.H7, chess.G6),
    (chess.F7, chess.E6),
    (chess.F7, chess.G6),
]
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]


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


def load_rook_removes():
    table = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if sq not in (chess.A1, chess.H1):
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
    assert len(table) == 16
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
    raise RuntimeError(f"No path {chess.square_name(start)} -> {chess.square_name(goal)}")


def main():
    rem = load_rook_removes()
    out_lines = []
    full_games = 0
    max_len = 0
    max_hm = 0
    job_count = 0

    for x_sq, y_sq in HOME_DIAGS:
        wing_x = 0 if x_sq == chess.A7 else (1 if x_sq == chess.H7 else -1)
        for tag in NONZERO_TAGS:
            tU, tL = int(tag[0]), int(tag[1])
            if x_sq == chess.F7 and tU == 0:
                continue
            corner_x = (wing_x >= 0) and (tU != wing_x + 1)
            for wing_r, r_home in enumerate(H):
                # Rook must be unreserved!
                if (wing_r < 2 and tU == 1 + wing_r) or (wing_r >= 2 and tL == 1 + (wing_r - 2)):
                    continue
                job_count += 1
                modes = ["upper", "lower"] if (corner_x and wing_r != wing_x) else (["upper"] if (corner_x and wing_r == wing_x) else ["none"])
                base = chess.Board()
                base.remove_piece_at(r_home)
                occ_static = base.occupied & ~base.knights
                forb_w = set(chess.scan_forward(occ_static | chess.BB_KNIGHT_ATTACKS[chess.E8]))
                forb_b = set(chess.scan_forward(occ_static | chess.BB_KNIGHT_ATTACKS[chess.E1]))

                for cm in modes:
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
                        assert b_wait and w_out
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
                        pair_seqs = [(1, 0, init1, seq1), (0, 1, init0, seq0)]

                    elif cm == "upper":
                        c_sq = H[wing_x]
                        adj_sq = c_sq ^ 1
                        other_bn = chess.G8 if wing_x == 0 else chess.B8
                        t1 = chess.C6 if wing_x == 0 else chess.F6
                        forb_b_r = (forb_b - {c_sq}) | {adj_sq, other_bn, chess.B1, chess.G1}
                        b_tail = knight_path(t1, c_sq, forb_b_r)
                        if wing_r == wing_x:
                            # Rook on wing_x is ALREADY absent! No rook move c_sq -> adj_sq!
                            b_pre = [chess.Move(adj_sq, t1)] + b_tail
                        else:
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
                            if nxt not in (forb_b | used_b | used_w | {other_w, c_sq, adj_sq, w_wait[0].to_square}):
                                b_wait = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                                break
                        assert w_wait and b_wait
                        k_b = len(b_pre)
                        k_w = len(w_path)
                        if k_b % 2 == 0:
                            init1 = True
                            part1 = [m for pair in zip(list(w_wait) * (k_b // 2), b_pre) for m in pair]
                            init0 = False
                            part1_0 = [b_wait[0]] + part1 + [w_wait[0], b_wait[1]]
                        else:
                            init1 = False
                            part1 = [b_pre[0]] + [m for pair in zip(list(w_wait) * ((k_b - 1) // 2), b_pre[1:]) for m in pair]
                            init0 = True
                            alt_w = [w_wait[1], w_wait[0]] * (k_b // 2)
                            part1_0 = [w_wait[0]] + [m for pair in zip(b_pre[:-1], alt_w) for m in pair] + [b_pre[-1]]
                        b_tail2 = list(b_wait) * ((k_w - 1) // 2) + [chess.Move(x_sq, y_sq)]
                        part2 = [m for pair in zip(w_path, b_tail2) for m in pair]
                        seq1 = part1 + part2
                        seq0 = part1_0 + part2 + [w_wait[1]]
                        pair_seqs = [(1, 0, init1, seq1), (0, 1, init0, seq0)]

                    else:  # cm == "lower": use BOTH parity seeds at end_turn=1 (t1 vs t1->t2, zero White rook needed!)
                        c_sq = H[wing_x]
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
                            if w_wait: break
                        b_wait = None
                        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[other_bn]):
                            if nxt not in (forb_b | used_w | {t1, adj_sq, other_bn, c_sq}):
                                b_wait = (chess.Move(other_bn, nxt), chess.Move(nxt, other_bn))
                                break
                        # Pick t2 adjacent to t1, disjoint from everything, for opposite parity component!
                        t2 = None
                        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[t1]):
                            if nxt not in (forb_b | used_w | {t1, adj_sq, other_bn, c_sq, b_wait[0].to_square, w_wait[0].to_square}):
                                t2 = nxt
                                break
                        assert w_wait and b_wait and t2 is not None
                        # Parity A (init=False, ends with X7xY6 -> end_turn=1, hmc=0, u={t1, other_bn}):
                        initA = False
                        seqA = [b_pre[0], w_wait[0], b_pre[1], w_wait[1]]
                        b_B = list(b_wait) * (len(w_all) // 2) + [chess.Move(x_sq, y_sq)]
                        seqA.append(b_B[0])
                        for wm, bm in zip(w_all, b_B[1:]):
                            seqA.extend([wm, bm])
                        # Parity B (init=True, ends with X7xY6 -> end_turn=1, hmc=0, u={t2, other_bn} -> opposite I!):
                        # Phase A: White w_wait[0], B adj_sq->t1, W w_wait[1], B c_sq->adj_sq
                        # Phase B: W w_all (len even), B [t1->t2] + b_wait*((len-2)//2) + [X7xY6] (len even!)
                        initB = True
                        b_B2 = [chess.Move(t1, t2)] + list(b_wait) * ((len(w_all) - 2) // 2) + [chess.Move(x_sq, y_sq)]
                        assert len(b_B2) == len(w_all)
                        seqB = [w_wait[0], b_pre[0], w_wait[1], b_pre[1]]
                        for wm, bm in zip(w_all, b_B2):
                            seqB.extend([wm, bm])
                        pair_seqs = [(1, 0, initA, seqA), (1, 0, initB, seqB)]

                    for end_turn, exp_hmc, init_w, seq in pair_seqs:
                        seq_uci = [m.uci() for m in seq]
                        end_b = None
                        for starter_w in (False, True):
                            pre = rem[(r_home, starter_w, init_w)]
                            full = pre + seq_uci
                            b, hm = replay_full(starter_w, full)
                            full_games += 1
                            max_len = max(max_len, len(full))
                            max_hm = max(max_hm, hm)
                            assert b.turn == bool(end_turn)
                            assert b.halfmove_clock == exp_hmc
                            req = reservation(tag)
                            assert (b.castling_rights & req) == req
                            assert not b.is_check()
                            if end_b is None:
                                end_b = b
                            else:
                                assert b.board_fen() == end_b.board_fen()
                        r_code = (1 * P5[wing_x]) if (corner_x and wing_r != wing_x) else 0
                        u_mask = int(end_b.pieces_mask(chess.KNIGHT, chess.BLACK))
                        v_mask = int(end_b.pieces_mask(chess.KNIGHT, chess.WHITE))
                        assert u_mask.bit_count() == 2 and v_mask.bit_count() == 1
                        v_sq = v_mask.bit_length() - 1
                        out_lines.append(
                            f"{tag} {x_sq} {y_sq} {r_home} {cm} {r_code} {u_mask} {v_sq} {end_turn} {exp_hmc} {int(init_w)} {' '.join(seq_uci)}"
                        )

    assert job_count == 68
    (OUT_DIR / "seeds_nxr.txt").write_text("\n".join(out_lines) + "\n")
    print(f"[PASS] Verified all {len(out_lines)} N x R seeds across all {job_count} jobs ({full_games} full games from chess.Board(), max_len={max_len}, max_hm={max_hm}).")


if __name__ == "__main__":
    main()
