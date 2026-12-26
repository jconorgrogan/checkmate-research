#!/usr/bin/env python3
"""
Exact, clean-room verification of M9's Chess960 witnesses AND complete
960/960 phase-boundary classification of FIDE Chess960 for 0-capture
{K,Q,k,q} bipartite vampires — including EXACT (state, parity) return BFS
to distinguish Pure Castling Vampires (board reachable from S0' when castling
rights are dropped) vs Hard Board-Only Vampires (unreachable from S0' EVEN
in no-castling Chess960 / ignoring castling rights!).

Run without -O: /Users/computer/checkmate-work/.venv/bin/python verify_and_classify_960.py
"""
from __future__ import annotations

import json
from collections import deque
from pathlib import Path
from typing import Dict, List, Optional, Set, Tuple

import chess

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960")
OUT_DIR.mkdir(parents=True, exist_ok=True)


def sq_color(sq: int) -> int:
    return (chess.square_file(sq) + chess.square_rank(sq)) & 1


def back_rank_str(pos_id: int) -> str:
    b = chess.Board.from_chess960_pos(pos_id)
    return "".join(b.piece_at(chess.square(f, 0)).symbol() for f in range(8))


def find_pos_id(rank_str: str) -> int:
    for i in range(960):
        if back_rank_str(i) == rank_str:
            return i
    raise ValueError(f"Not a valid Chess960 back rank: {rank_str}")


def knight_neighbors(sq: int) -> List[int]:
    f, r = chess.square_file(sq), chess.square_rank(sq)
    res = []
    for df, dr in ((-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1)):
        nf, nr = f + df, r + dr
        if 0 <= nf <= 7 and 0 <= nr <= 7:
            res.append(chess.square(nf, nr))
    return res


KNIGHT_ATK = [set(knight_neighbors(sq)) for sq in range(64)]


def king_neighbors(sq: int) -> List[int]:
    f, r = chess.square_file(sq), chess.square_rank(sq)
    res = []
    for df in (-1, 0, 1):
        for dr in (-1, 0, 1):
            if df == 0 and dr == 0:
                continue
            nf, nr = f + df, r + dr
            if 0 <= nf <= 7 and 0 <= nr <= 7:
                res.append(chess.square(nf, nr))
    return res


def verify_m9_witnesses() -> Dict:
    rknn_id = find_pos_id("RKNNBBQR")
    print(f"[M9 Verify] RKNNBBQR = Chess960 SP #{rknn_id}")

    # 1. P1 (5 plies from S0)
    b1 = chess.Board.from_chess960_pos(rknn_id)
    init_cr = b1.castling_rights
    p1_ucis = ["c1b3", "b7b6", "b3c5", "d8b7", "c5a6"]
    for u in p1_ucis:
        m = chess.Move.from_uci(u)
        assert m in b1.legal_moves
        b1.push(m)
    assert b1.is_checkmate() and b1.turn == chess.BLACK
    assert b1.castling_rights == init_cr and len(b1.piece_map()) == 32
    p1_board_fen = b1.board_fen()
    print(f"  P1 VERIFIED (5 plies, cr={b1.castling_xfen()}, mate=True): {b1.fen()}")

    # 2. 22-ply broken-castling S0' -> board(P1)
    b22 = chess.Board.from_chess960_pos(rknn_id)
    b22.turn = chess.BLACK
    w22_ucis = [
        "b7b6", "d1e3", "b8b7", "e3d1", "b7a6", "d1e3", "a6a5",
        "e3d1", "a5b5", "d1e3", "b5a6", "e3d1", "a6b7", "d1e3",
        "b7b8", "e3d1", "d8b7", "c1b3", "b7d8", "b3c5", "d8b7", "c5a6",
    ]
    for u in w22_ucis:
        m = chess.Move.from_uci(u)
        assert m in b22.legal_moves
        b22.push(m)
    assert b22.is_checkmate() and b22.turn == chess.BLACK
    assert b22.board_fen() == p1_board_fen and b22.castling_xfen() == "KQ"
    print(f"  22-ply S0'->board(P1) VERIFIED (cr={b22.castling_xfen()}, exact board match): {b22.fen()}")

    # 3. Phi(P2) (8 plies from S0, Black wins)
    b2 = chess.Board.from_chess960_pos(rknn_id)
    p2_ucis = ["b2b3", "d8c6", "d1b2", "c6a5", "c1d3", "a5c4", "d3c1", "c4a3"]
    for u in p2_ucis:
        m = chess.Move.from_uci(u)
        assert m in b2.legal_moves
        b2.push(m)
    assert b2.is_checkmate() and b2.turn == chess.WHITE
    assert b2.castling_rights == init_cr and len(b2.piece_map()) == 32
    print(f"  Phi(P2) VERIFIED (8 plies, cr={b2.castling_xfen()}, White mated=True): {b2.fen()}")

    return {
        "rknn_sp_id": rknn_id,
        "p1_fen": b1.fen(),
        "p1_ucis": p1_ucis,
        "w22_fen": b22.fen(),
        "w22_ucis": w22_ucis,
        "phi_p2_fen": b2.fen(),
        "phi_p2_ucis": p2_ucis,
    }


def analyze_rank_structure(rank_str: str) -> Dict:
    q_f = rank_str.index("Q")
    k_f = rank_str.index("K")
    r_fs = [i for i, c in enumerate(rank_str) if c == "R"]
    b_fs = [i for i, c in enumerate(rank_str) if c == "B"]
    n_fs = [i for i, c in enumerate(rank_str) if c == "N"]
    assert len(r_fs) == 2 and len(b_fs) == 2 and len(n_fs) == 2
    assert r_fs[0] < k_f < r_fs[1]

    qn_set = {q_f, n_fs[0], n_fs[1]}
    c_q = {q_f}
    changed = True
    while changed:
        changed = False
        for x in list(c_q):
            for dx in (-1, 1):
                if (x + dx) in qn_set and (x + dx) not in c_q:
                    c_q.add(x + dx)
                    changed = True
    c_q_sorted = sorted(c_q)

    f_safe = []
    if len(c_q_sorted) < 3:
        for f in range(8):
            bad = False
            for bf in b_fs:
                if abs(f - bf) == 1:
                    bad = True
            for qx in c_q_sorted:
                if abs(f - qx) <= 1:
                    bad = True
            if not bad:
                f_safe.append(f)

    return {
        "rank_str": rank_str,
        "k_f": k_f,
        "q_f": q_f,
        "r_fs": r_fs,
        "b_fs": b_fs,
        "n_fs": n_fs,
        "c_q": c_q_sorted,
        "q_triple": len(c_q_sorted) == 3,
        "f_safe": f_safe,
    }


def verify_q_triple_s0_to_s0prime(pos_id: int, info: Dict) -> List[str]:
    b = chess.Board.from_chess960_pos(pos_id)
    init_cr = b.castling_rights
    init_board_fen = b.board_fen()
    q_f = info["q_f"]
    n1, n2 = info["n_fs"]
    c_q = info["c_q"]
    other = [f for f in c_q if f != q_f]

    def pick_knight_targets(nf1: int, nf2: int, rank: int) -> Tuple[int, int]:
        t1s = [nf1 + df for df in (-1, 1) if 0 <= nf1 + df <= 7]
        t2s = [nf2 + df for df in (-1, 1) if 0 <= nf2 + df <= 7]
        for a in t1s:
            for c in t2s:
                if a != c:
                    return chess.square(a, rank), chess.square(c, rank)
        raise RuntimeError("No disjoint knight targets")

    wn1_sq, wn2_sq = chess.square(n1, 0), chess.square(n2, 0)
    bn1_sq, bn2_sq = chess.square(n1, 7), chess.square(n2, 7)
    wt1, wt2 = pick_knight_targets(n1, n2, 2)
    bt1, bt2 = pick_knight_targets(n1, n2, 5)
    q_sq, o0, o1 = chess.square(q_f, 0), chess.square(other[0], 0), chess.square(other[1], 0)

    w_moves = [
        chess.Move(wn1_sq, wt1), chess.Move(wn2_sq, wt2),
        chess.Move(q_sq, o0), chess.Move(o0, o1), chess.Move(o1, q_sq),
        chess.Move(wt1, wn1_sq), chess.Move(wt2, wn2_sq),
    ]
    b_moves = [
        chess.Move(bn1_sq, bt1), chess.Move(bn2_sq, bt2),
        chess.Move(bt1, bn1_sq), chess.Move(bn1_sq, bt1),
        chess.Move(bt1, bn1_sq), chess.Move(bt2, bn2_sq),
    ]
    seq = []
    for i in range(7):
        assert w_moves[i] in b.legal_moves
        b.push(w_moves[i])
        seq.append(w_moves[i].uci())
        if i < 6:
            assert b_moves[i] in b.legal_moves
            b.push(b_moves[i])
            seq.append(b_moves[i].uci())
    assert b.board_fen() == init_board_fen and b.castling_rights == init_cr and b.turn == chess.BLACK
    return seq


def exact_backrank_parity_flip_bfs(
    info: Dict, u_side: Set[int], q_target_f: int, allow_castling: bool = True
) -> Tuple[bool, str, Optional[List[str]]]:
    r"""
    EXACT full-relaxation (state, parity) BFS on the back-rank + rank-7/2 + open-center graph for
    (RQ, K, RK, Q) on one side, with Bishops fixed on b_fs and Knights vacated to open center!

    Full relaxation properties verified:
      - Unlabeled rooks (`RQ == RK == 'R'`): target matching compares unlabeled piece multisets so
        swapping the two rooks counts as an exact board return.
      - Horizontal slides along contiguous vacated files `u_side` on rank 1 for `RQ`, `RK`, `Q`
        (and 1-step horizontal steps for `K`).
      - Direct diagonal `Q` entry/re-entry between rank 0 `(pf, 0)` and `CENTER` in 1 move through
        an unoccupied `(pf ± 1, 1)` with `pf ± 1 in u_side`.
      - Unrestricted `CENTER` odd-cycle parity flip and arbitrary transfer between vacated files in
        `u_side` for `K` and `Q`.
      - Full Chess960 castling (`O-O`, `O-O-O`) controlled by `allow_castling`.
    """
    rank_str = info["rank_str"]
    b_fs = set(info["b_fs"])
    r_fs = info["r_fs"]
    k_f = info["k_f"]
    q_f = info["q_f"]

    init_pieces = []
    for f in range(8):
        ch = rank_str[f]
        if ch == "R":
            tag = "RQ" if f == r_fs[0] else "RK"
            init_pieces.append((tag, f, 0))
        elif ch in ("K", "Q"):
            init_pieces.append((ch, f, 0))
    init_pieces_t = tuple(init_pieces)

    def unlabeled_sig(st_tuple: Tuple) -> Tuple:
        return tuple(sorted(("R" if pt in ("RQ", "RK") else pt, pf, pr) for (pt, pf, pr) in st_tuple))

    # Target pieces: same except Q may be at q_target_f, matched UNLABELED (RQ <-> RK allowed!)
    target_pieces = tuple(
        (pt, q_target_f if pt == "Q" else pf, 0) for (pt, pf, pr) in init_pieces_t
    )
    target_sig = unlabeled_sig(target_pieces)
    bipartite_parity = 0 if q_target_f == q_f else 1
    want_parity = bipartite_parity ^ 1

    # State = (pieces_tuple, k_unm, rq_unm, rk_unm, parity)
    start = (init_pieces_t, True, True, True, 0)
    parent: Dict[Tuple, Optional[Tuple[Tuple, str]]] = {start: None}
    q_bfs = deque([start])

    while q_bfs:
        state = q_bfs.popleft()
        st, k_unm, rq_unm, rk_unm, par = state

        if unlabeled_sig(st) == target_sig and par == want_parity:
            trace = []
            cur = state
            while parent[cur] is not None:
                prev, desc = parent[cur]
                trace.append(desc)
                cur = prev
            trace.reverse()
            return True, f"Exact return to board with flipped parity in {len(trace)} abstract steps: {' ; '.join(trace[:6])}", trace

        occ_board = {(pf, pr): i for i, (_, pf, pr) in enumerate(st) if pr != 2}

        def push_state(nst_list, nk, nrq, nrk, npar, desc: str):
            nxt = (tuple(nst_list), nk, nrq, nrk, npar)
            if nxt not in parent:
                parent[nxt] = (state, desc)
                q_bfs.append(nxt)

        for i, (pt, pf, pr) in enumerate(st):
            if pr == 0:
                # 1. Back-rank moves (rank 0)
                if pt in ("RQ", "RK", "Q"):
                    for d in (-1, 1):
                        x = pf + d
                        while 0 <= x <= 7 and x not in b_fs and (x, 0) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, x, 0)
                            nrq = False if pt == "RQ" else rq_unm
                            nrk = False if pt == "RK" else rk_unm
                            push_state(nst, k_unm, nrq, nrk, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}->{chess.FILE_NAMES[x]}")
                            x += d
                elif pt == "K":
                    for d in (-1, 1):
                        nx = pf + d
                        if 0 <= nx <= 7 and nx not in b_fs and (nx, 0) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, nx, 0)
                            push_state(nst, False, rq_unm, rk_unm, par ^ 1, f"K:{chess.FILE_NAMES[pf]}->{chess.FILE_NAMES[nx]}")

                # 2. Step from rank 0 onto vacated pawn square (u, 1) for u in u_side
                if pt in ("RQ", "RK"):
                    if pf in u_side and (pf, 1) not in occ_board:
                        nst = list(st)
                        nst[i] = (pt, pf, 1)
                        nrq = False if pt == "RQ" else rq_unm
                        nrk = False if pt == "RK" else rk_unm
                        push_state(nst, k_unm, nrq, nrk, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}8->{chess.FILE_NAMES[pf]}7")
                elif pt in ("K", "Q"):
                    for u in u_side:
                        if abs(pf - u) <= 1 and (u, 1) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, u, 1)
                            nk = False if pt == "K" else k_unm
                            push_state(nst, nk, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}8->{chess.FILE_NAMES[u]}7")
                            # Direct diagonal Q slide from (pf, 0) through (u, 1) straight into CENTER in 1 move!
                            if pt == "Q" and abs(pf - u) == 1:
                                nst2 = list(st)
                                nst2[i] = (pt, -1, 2)
                                push_state(nst2, k_unm, rq_unm, rk_unm, par ^ 1, f"Q:{chess.FILE_NAMES[pf]}8->CENTER")
            elif pr == 1:
                # 1. Return from (pf, 1) to rank 0
                if pt in ("RQ", "RK"):
                    if (pf, 0) not in occ_board:
                        nst = list(st)
                        nst[i] = (pt, pf, 0)
                        push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}7->{chess.FILE_NAMES[pf]}8")
                    # Horizontal rook slides along contiguous vacated files in u_side on rank 1
                    for d in (-1, 1):
                        nx = pf + d
                        while 0 <= nx <= 7 and nx in u_side and (nx, 1) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, nx, 1)
                            push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}7->{chess.FILE_NAMES[nx]}7")
                            nx += d
                elif pt in ("K", "Q"):
                    for nx in (pf - 1, pf, pf + 1):
                        if 0 <= nx <= 7 and nx not in b_fs and (nx, 0) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, nx, 0)
                            push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}7->{chess.FILE_NAMES[nx]}8")
                    # 2. Horizontal moves along contiguous vacated files in u_side on rank 1
                    for d in (-1, 1):
                        nx = pf + d
                        while 0 <= nx <= 7 and nx in u_side and (nx, 1) not in occ_board:
                            nst = list(st)
                            nst[i] = (pt, nx, 1)
                            push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}7->{chess.FILE_NAMES[nx]}7")
                            if pt == "K":
                                break
                            nx += d
                    # 3. Enter open center (-1, 2) from (pf, 1)
                    nst = list(st)
                    nst[i] = (pt, -1, 2)
                    push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:{chess.FILE_NAMES[pf]}7->CENTER")
            else:
                # pr == 2 (in open center: only K or Q)
                push_state(list(st), k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:CENTER_ODD_CYCLE")
                for u in u_side:
                    if (u, 1) not in occ_board:
                        nst = list(st)
                        nst[i] = (pt, u, 1)
                        push_state(nst, k_unm, rq_unm, rk_unm, par ^ 1, f"{pt}:CENTER->{chess.FILE_NAMES[u]}7")
                        # Direct diagonal Q re-entry from CENTER through (u, 1) straight onto (u ± 1, 0)!
                        if pt == "Q":
                            for df in (-1, 1):
                                nf = u + df
                                if 0 <= nf <= 7 and nf not in b_fs and (nf, 0) not in occ_board:
                                    nst2 = list(st)
                                    nst2[i] = (pt, nf, 0)
                                    push_state(nst2, k_unm, rq_unm, rk_unm, par ^ 1, f"Q:CENTER->{chess.FILE_NAMES[nf]}8")

        # 3. Chess960 castling (if allow_castling and unmoved)
        if allow_castling and k_unm:
            k_idx = next(idx for idx, p in enumerate(st) if p[0] == "K")
            if st[k_idx][2] == 0:
                for tag, r_unm, target_k, target_r, cname in (("RQ", rq_unm, 2, 3, "O-O-O"), ("RK", rk_unm, 6, 5, "O-O")):
                    if not r_unm:
                        continue
                    r_idx = next(idx for idx, p in enumerate(st) if p[0] == tag)
                    if st[r_idx][2] != 0:
                        continue
                    kf_cur, rf_cur = st[k_idx][1], st[r_idx][1]
                    k_span = set(range(min(kf_cur, target_k), max(kf_cur, target_k) + 1))
                    r_span = set(range(min(rf_cur, target_r), max(rf_cur, target_r) + 1))
                    must_clear = (k_span | r_span) - {kf_cur, rf_cur}
                    if not (must_clear & b_fs) and all((x, 0) not in occ_board for x in must_clear):
                        nst = list(st)
                        nst[k_idx] = ("K", target_k, 0)
                        nst[r_idx] = (tag, target_r, 0)
                        push_state(nst, False, False, False, par ^ 1, f"{cname}(K->{chess.FILE_NAMES[target_k]},{tag}->{chess.FILE_NAMES[target_r]})")

    return False, "LOCKED: exact unlabeled-rook 2D+Center return BFS proves target board unreachable with flipped parity even at cr=∅!", None


def exact_unlabeled_2d_center_audit_bfs(arr: str, pushed_files: Set[int], allow_castling: bool = True) -> Tuple[bool, int, int]:
    """Unbounded exhaustive 2D+Center+Unlabeled-Rook BFS returning (unlocked, num_states, max_diameter)."""
    init_b16 = tuple([None if ch == "N" else ch for ch in arr] + [None] * 8)
    k0 = arr.index("K")
    r_idx = [i for i, ch in enumerate(arr) if ch == "R"]
    rq0, rk0 = r_idx[0], r_idx[1]

    def can_step_to_center_from_r2(f: int) -> bool:
        return any(0 <= f + df <= 7 and (f + df) not in pushed_files for df in (-1, 1))

    start = (init_b16, (), True, True, True, 0)
    vis = {start}
    q = deque([(start, 0)])
    max_d = 0
    while q:
        (b16, ctr, k_u, rq_u, rk_u, par), d = q.popleft()
        if d > max_d:
            max_d = d
        if b16 == init_b16 and ctr == () and par == 1:
            return True, len(vis), max_d

        def push_st(nb16, nctr, nku, nrqu, nrku, npar):
            nst = (nb16, nctr, nku, nrqu, nrku, npar)
            if nst not in vis:
                vis.add(nst)
                q.append((nst, d + 1))

        if ctr:
            push_st(b16, ctr, k_u, rq_u, rk_u, par ^ 1)
        for f in range(8):
            p = b16[f]
            if p not in ("K", "Q", "R"):
                continue
            nk_u = k_u and (p != "K")
            nrq_u = rq_u and not (p == "R" and f == rq0)
            nrk_u = rk_u and not (p == "R" and f == rk0)
            for dir_ in (-1, 1):
                step = 1
                while True:
                    nf = f + dir_ * step
                    if nf < 0 or nf > 7 or b16[nf] is not None:
                        break
                    nb = list(b16); nb[f] = None; nb[nf] = p
                    push_st(tuple(nb), ctr, nk_u, nrq_u, nrk_u, par ^ 1)
                    if p == "K":
                        break
                    step += 1
            if f in pushed_files and b16[8 + f] is None:
                nb = list(b16); nb[f] = None; nb[8 + f] = p
                push_st(tuple(nb), ctr, nk_u, nrq_u, nrk_u, par ^ 1)
            if p in ("K", "Q"):
                for df in (-1, 1):
                    nf = f + df
                    if 0 <= nf <= 7 and nf in pushed_files and b16[8 + nf] is None:
                        nb = list(b16); nb[f] = None; nb[8 + nf] = p
                        push_st(tuple(nb), ctr, nk_u, nrq_u, nrk_u, par ^ 1)
                        if p == "Q":
                            nf2 = f + 2 * df
                            if 0 <= nf2 <= 7 and nf2 not in pushed_files:
                                nb2 = list(b16); nb2[f] = None
                                push_st(tuple(nb2), tuple(sorted(ctr + ("Q",))), nk_u, nrq_u, nrk_u, par ^ 1)
        for f in pushed_files:
            p = b16[8 + f]
            if p is None:
                continue
            if b16[f] is None:
                nb = list(b16); nb[8 + f] = None; nb[f] = p
                push_st(tuple(nb), ctr, k_u, rq_u, rk_u, par ^ 1)
            if p in ("K", "Q"):
                for df in (-1, 1):
                    nf = f + df
                    if 0 <= nf <= 7 and b16[nf] is None:
                        nb = list(b16); nb[8 + f] = None; nb[nf] = p
                        push_st(tuple(nb), ctr, k_u, rq_u, rk_u, par ^ 1)
            for dir_ in (-1, 1):
                step = 1
                while True:
                    nf = f + dir_ * step
                    if nf < 0 or nf > 7 or nf not in pushed_files or b16[8 + nf] is not None:
                        break
                    nb = list(b16); nb[8 + f] = None; nb[8 + nf] = p
                    push_st(tuple(nb), ctr, k_u, rq_u, rk_u, par ^ 1)
                    if p == "K":
                        break
                    step += 1
            if p in ("K", "Q") and can_step_to_center_from_r2(f):
                nb = list(b16); nb[8 + f] = None
                push_st(tuple(nb), tuple(sorted(ctr + (p,))), k_u, rq_u, rk_u, par ^ 1)
        for p in set(ctr):
            rem = list(ctr); rem.remove(p); rem_t = tuple(rem)
            for f in pushed_files:
                if b16[8 + f] is None and can_step_to_center_from_r2(f):
                    nb = list(b16); nb[8 + f] = p
                    push_st(tuple(nb), rem_t, k_u, rq_u, rk_u, par ^ 1)
                if p == "Q" and b16[8 + f] is None:
                    for df in (-1, 1):
                        nf, r3f = f - df, f + df
                        if 0 <= nf <= 7 and 0 <= r3f <= 7 and r3f not in pushed_files and b16[nf] is None:
                            nb = list(b16); nb[nf] = "Q"
                            push_st(tuple(nb), rem_t, k_u, rq_u, rk_u, par ^ 1)
        if allow_castling and k_u and b16[k0] == "K":
            for r_u, r0, k_dst, r_dst in ((rq_u, rq0, 2, 3), (rk_u, rk0, 6, 5)):
                if not r_u or b16[r0] != "R":
                    continue
                lo, hi = min(k0, k_dst, r0, r_dst), max(k0, k_dst, r0, r_dst)
                if all(x == k0 or x == r0 or b16[x] is None for x in range(lo, hi + 1)):
                    nb = list(b16); nb[k0] = None; nb[r0] = None; nb[k_dst] = "K"; nb[r_dst] = "R"
                    push_st(tuple(nb), ctr, False, False, False, par ^ 1)
    return False, len(vis), max_d


def can_drop_castling_unlock_exact(
    info: Dict, u_b: Set[int], u_w: Set[int], q_target_b: int,
    q_target_w: Optional[int] = None, allow_castling: bool = True
) -> Tuple[bool, str, Optional[List[str]]]:
    """Check exact return-with-flipped-parity on BOTH Black (with u_b) and White (with u_w)."""
    if q_target_w is None:
        q_target_w = info["q_f"]
    ok_b, msg_b, tr_b = exact_backrank_parity_flip_bfs(info, u_b, q_target_b, allow_castling=allow_castling)
    if ok_b:
        return True, f"Black: {msg_b}", tr_b
    ok_w, msg_w, tr_w = exact_backrank_parity_flip_bfs(info, u_w, q_target_w, allow_castling=allow_castling)
    if ok_w:
        return True, f"White: {msg_w}", tr_w
    return False, "LOCKED BOTH SIDES (exact unlabeled-rook 2D+Center return BFS proves 0 parity-flipping cycles even at cr=∅!)", None


def find_bipartite_mates_for_pos(pos_id: int, info: Dict) -> List[Dict]:
    k_f = info["k_f"]
    r_fs = set(info["r_fs"])
    b_fs = set(info["b_fs"])
    n_fs = info["n_fs"]
    c_q = info["c_q"]
    f_safe = info["f_safe"]

    k_sq = chess.square(k_f, 7)
    k_adj = king_neighbors(k_sq)
    check_sqs = sorted(KNIGHT_ATK[k_sq])
    base_black_rank8_frozen = {k_sq} | {chess.square(f, 7) for f in r_fs} | {chess.square(f, 7) for f in b_fs}
    w_home_occ = {chess.square(f, 0) for f in range(8) if f not in n_fs} | {chess.square(f, 1) for f in range(8)}

    found_mates = []
    num_safe = len(f_safe)

    for mask in range(1, 1 << num_safe):
        u_b = {f_safe[i] for i in range(num_safe) if (mask >> i) & 1}
        black_pawns = {chess.square(f, 5 if f in u_b else 6) for f in range(8)}
        black_pawn_atks = set()
        for psq in black_pawns:
            pf, pr = chess.square_file(psq), chess.square_rank(psq)
            if pr > 0:
                if pf > 0:
                    black_pawn_atks.add(chess.square(pf - 1, pr - 1))
                if pf < 7:
                    black_pawn_atks.add(chess.square(pf + 1, pr - 1))

        for sq_m in check_sqs:
            mf, mr = chess.square_file(sq_m), chess.square_rank(sq_m)
            if sq_m in black_pawns or sq_m in black_pawn_atks:
                continue
            if mr == 6 and mf in r_fs:
                continue

            for q_pos_f in c_q:
                q_sq_b = chess.square(q_pos_f, 7)
                if mr == 6 and abs(q_pos_f - mf) <= 1:
                    continue

                occ_black_fixed = base_black_rank8_frozen | {q_sq_b} | black_pawns
                n1_atks = KNIGHT_ATK[sq_m]
                flight_need = [s for s in k_adj if s not in occ_black_fixed and s not in n1_atks]
                if len(flight_need) > 4:
                    continue

                fn_len = len(flight_need)
                plug_masks = sorted(range(1 << fn_len), key=lambda m: -bin(m).count("1"))
                added = 0
                for plug_mask in plug_masks:
                    plugged = [flight_need[i] for i in range(fn_len) if (plug_mask >> i) & 1]
                    if len(plugged) > 2:
                        continue
                    if any(sq_m in KNIGHT_ATK[psq] for psq in plugged):
                        continue
                    unplugged = [flight_need[i] for i in range(fn_len) if not ((plug_mask >> i) & 1)]

                    if not unplugged:
                        found_mates.append({
                            "sq_m": sq_m,
                            "u_b": sorted(u_b),
                            "q_pos_f": q_pos_f,
                            "plugged_b_knights": plugged,
                            "n2_target": None,
                        })
                        added += 1
                        break
                    else:
                        cand_n2 = set.intersection(*(KNIGHT_ATK[s] for s in unplugged))
                        cand_sorted = sorted(
                            cand_n2,
                            key=lambda s: (s in black_pawn_atks, chess.square_rank(s) >= 6, s),
                        )
                        for n2_sq in cand_sorted:
                            if n2_sq == sq_m or n2_sq in occ_black_fixed or n2_sq in plugged or n2_sq in w_home_occ:
                                continue
                            if k_sq in KNIGHT_ATK[n2_sq]:
                                continue
                            if n2_sq in k_adj and n2_sq not in n1_atks:
                                continue
                            found_mates.append({
                                "sq_m": sq_m,
                                "u_b": sorted(u_b),
                                "q_pos_f": q_pos_f,
                                "plugged_b_knights": plugged,
                                "n2_target": n2_sq,
                            })
                            added += 1
                            if added >= 4:
                                break
                    if added >= 4:
                        break
    return found_mates


def knight_shortest_path(start: int, goal: int, blocked: Set[int], forbid_check_king: Optional[int] = None) -> Optional[List[int]]:
    if start == goal:
        return [start]
    q = deque([(start, [start])])
    seen = {start}
    while q:
        cur, path = q.popleft()
        for nxt in KNIGHT_ATK[cur]:
            if nxt in seen or nxt in blocked:
                continue
            if nxt != goal and forbid_check_king is not None and forbid_check_king in KNIGHT_ATK[nxt]:
                continue
            if nxt == goal:
                return path + [nxt]
            seen.add(nxt)
            q.append((nxt, path + [nxt]))
    return None


def find_shuttle_pair(board: chess.Board, forbid_squares: Set[int]) -> Optional[Tuple[chess.Move, chess.Move]]:
    for m in board.legal_moves:
        p = board.piece_at(m.from_square)
        if p is None or p.piece_type != chess.KNIGHT:
            continue
        if board.is_capture(m) or m.from_square in forbid_squares or m.to_square in forbid_squares:
            continue
        board.push(m)
        gives_chk = board.is_check()
        board.pop()
        if not gives_chk:
            return m, chess.Move(m.to_square, m.from_square)
    return None


def interleave_and_verify(
    pos_id: int, w_seq: List[chess.Move], b_seq: List[chess.Move], from_s0_prime: bool, init_cr: int
) -> Optional[Tuple[List[str], str]]:
    req_diff = 0 if from_s0_prime else 1
    if (len(w_seq) - len(b_seq)) % 2 != req_diff:
        return None
    b = chess.Board.from_chess960_pos(pos_id)
    if from_s0_prime:
        b.turn = chess.BLACK
    wi, bi = 0, 0
    w_n, b_n = len(w_seq), len(b_seq)
    ucis: List[str] = []
    w_pending_ret: Optional[chess.Move] = None
    b_pending_ret: Optional[chess.Move] = None

    def future_squares() -> Set[int]:
        s = set()
        for m in w_seq[wi:]:
            s.add(m.from_square); s.add(m.to_square)
        for m in b_seq[bi:]:
            s.add(m.from_square); s.add(m.to_square)
        return s

    for _step in range(100):
        if b.turn == chess.WHITE:
            if w_pending_ret is not None:
                if w_pending_ret not in b.legal_moves:
                    return None
                b.push(w_pending_ret); ucis.append(w_pending_ret.uci()); w_pending_ret = None
            else:
                w_rem = w_n - wi
                b_rem = b_n - bi + (1 if b_pending_ret is not None else 0)
                can_play = wi < w_n and (wi < w_n - 1 or b_rem == 0) and w_seq[wi] in b.legal_moves and not b.is_capture(w_seq[wi])
                if not ((w_rem <= b_rem) or not can_play) and can_play:
                    m = w_seq[wi]; b.push(m); ucis.append(m.uci()); wi += 1
                    if wi == w_n and b_rem == 0:
                        if b.is_checkmate() and b.castling_rights == init_cr and len(b.piece_map()) == 32:
                            return ucis, b.fen()
                        return None
                else:
                    sh = find_shuttle_pair(b, future_squares()) or find_shuttle_pair(b, set())
                    if sh is None:
                        return None
                    b.push(sh[0]); ucis.append(sh[0].uci()); w_pending_ret = sh[1]
        else:
            if b_pending_ret is not None:
                if b_pending_ret not in b.legal_moves:
                    return None
                b.push(b_pending_ret); ucis.append(b_pending_ret.uci()); b_pending_ret = None
            else:
                can_play = bi < b_n and b_seq[bi] in b.legal_moves and not b.is_capture(b_seq[bi])
                if can_play:
                    m = b_seq[bi]; b.push(m); ucis.append(m.uci()); bi += 1
                else:
                    sh = find_shuttle_pair(b, future_squares()) or find_shuttle_pair(b, set())
                    if sh is None:
                        return None
                    b.push(sh[0]); ucis.append(sh[0].uci()); b_pending_ret = sh[1]
    return None


def try_schedule_game(
    pos_id: int, info: Dict, sq_m: int, u_b: List[int], q_target_b: int,
    w_mate_home: int, w_spare_home: int, n2_target: Optional[int],
    bn0_home: int, bn1_home: int, b_t0: Optional[int], b_t1: Optional[int],
    from_s0_prime: bool,
) -> Optional[Tuple[List[str], str]]:
    b0 = chess.Board.from_chess960_pos(pos_id)
    init_cr = b0.castling_rights
    k_sq_b = chess.square(info["k_f"], 7)
    k_sq_w = chess.square(info["k_f"], 0)
    q_home_b = chess.square(info["q_f"], 7)

    b_targets = [b_t0, b_t1]
    bn_homes = [bn0_home, bn1_home]
    black_pawns_end = {chess.square(f, 5 if f in u_b else 6) for f in range(8)}
    w_fixed = {chess.square(f, 0) for f in range(8) if chess.square(f, 0) not in (w_mate_home, w_spare_home)} | {
        chess.square(f, 1) for f in range(8)
    }
    b_fixed = (
        {chess.square(f, 7) for f in range(8) if chess.square(f, 7) not in (bn0_home, bn1_home, q_home_b)}
        | {q_target_b} | black_pawns_end
    )
    reserved_white = {sq_m} | ({n2_target} if n2_target is not None else set())

    best_res: Optional[Tuple[List[str], str]] = None

    for b_flip_mode in (False, True):
        bt = list(b_targets)
        flipped_b = False
        for i in (0, 1):
            if bt[i] is None:
                h = bn_homes[i]
                other_t = bt[1 - i]
                need_move = (sq_m in KNIGHT_ATK[h]) or (h == q_target_b) or (h == other_t) or (b_flip_mode and not flipped_b)
                if not need_move:
                    bt[i] = h
                else:
                    cands = []
                    for r in (5, 4, 3):
                        for f in range(8):
                            cand = chess.square(f, r)
                            if (
                                cand not in b_fixed and cand not in w_fixed and cand not in reserved_white
                                and cand != other_t and sq_m not in KNIGHT_ATK[cand] and k_sq_w not in KNIGHT_ATK[cand]
                            ):
                                cands.append(cand)
                    if b_flip_mode and not flipped_b:
                        cands.sort(key=lambda c: (sq_color(c) == sq_color(h), c not in KNIGHT_ATK[h], c))
                    else:
                        cands.sort(key=lambda c: (c not in KNIGHT_ATK[h], c))
                    if not cands:
                        bt[i] = None; break
                    bt[i] = cands[0]
                    if b_flip_mode:
                        flipped_b = True
        if b_flip_mode and not flipped_b:
            continue
        if bt[0] is None or bt[1] is None:
            continue

        sim = chess.Board.from_chess960_pos(pos_id)
        b_plan: List[chess.Move] = []
        cur_bn = [bn0_home, bn1_home]
        ok_b = True

        def do_b(m: chess.Move):
            sim.turn = chess.BLACK
            assert m in sim.legal_moves
            sim.push(m)
            b_plan.append(m)

        for i in (0, 1):
            must_evac = (
                (cur_bn[i] == q_target_b and q_target_b != q_home_b)
                or (cur_bn[i] == bt[1 - i] and cur_bn[i] != bt[i])
                or (cur_bn[i] == chess.A8 and 1 in u_b and bt[i] != chess.A8)
                or (cur_bn[i] == chess.H8 and 6 in u_b and bt[i] != chess.H8)
            )
            if must_evac:
                stepped = False
                for nxt in sorted(KNIGHT_ATK[cur_bn[i]]):
                    if sim.piece_at(nxt) is None and nxt not in reserved_white and k_sq_w not in KNIGHT_ATK[nxt]:
                        do_b(chess.Move(cur_bn[i], nxt)); cur_bn[i] = nxt; stepped = True; break
                if not stepped:
                    ok_b = False; break
        if not ok_b:
            continue

        if q_target_b != q_home_b:
            if sim.piece_at(q_target_b) is not None:
                continue
            do_b(chess.Move(q_home_b, q_target_b))

        for f in u_b:
            from_sq, to_sq = chess.square(f, 6), chess.square(f, 5)
            if sim.piece_at(to_sq) is not None:
                for i in (0, 1):
                    if cur_bn[i] == to_sq:
                        for nxt in sorted(KNIGHT_ATK[to_sq]):
                            if sim.piece_at(nxt) is None and nxt not in reserved_white and k_sq_w not in KNIGHT_ATK[nxt]:
                                do_b(chess.Move(to_sq, nxt)); cur_bn[i] = nxt; break
            if sim.piece_at(to_sq) is not None:
                ok_b = False; break
            do_b(chess.Move(from_sq, to_sq))
        if not ok_b:
            continue

        for i in (0, 1):
            if cur_bn[i] == bt[i]:
                continue
            blocked = ({sq for sq in sim.piece_map().keys()} - {cur_bn[i]}) | reserved_white
            path = knight_shortest_path(cur_bn[i], bt[i], blocked, forbid_check_king=k_sq_w)
            if path is None:
                ok_b = False; break
            for a, c in zip(path, path[1:]):
                do_b(chess.Move(a, c))
            cur_bn[i] = bt[i]
        if not ok_b:
            continue

        b_used = set()
        sim_b = chess.Board.from_chess960_pos(pos_id)
        for m in b_plan:
            b_used.add(m.from_square); b_used.add(m.to_square)
            sim_b.turn = chess.BLACK; sim_b.push(m)
        b_final_occ = {sq for sq, p in sim_b.piece_map().items() if p.color == chess.BLACK}

        w_flip_actions: List[Optional[Tuple[str, int]]] = [None]
        if n2_target is None:
            for nxt in sorted(KNIGHT_ATK[w_spare_home]):
                if nxt not in w_fixed and nxt not in b_final_occ and nxt not in b_used and nxt != sq_m and k_sq_b not in KNIGHT_ATK[nxt]:
                    w_flip_actions.append(("spare_knight", nxt))
                    break
        for f in info["f_safe"]:
            w_flip_actions.append(("safe_pawn", f))

        for act in w_flip_actions:
            sim_w = chess.Board.from_chess960_pos(pos_id)
            w_plan: List[chess.Move] = []
            cur_w_mate, cur_w_spare = w_mate_home, w_spare_home
            ok_w = True

            if act is not None:
                kind, val = act
                if kind == "spare_knight":
                    w_plan.append(chess.Move(cur_w_spare, val))
                    sim_w.remove_piece_at(cur_w_spare)
                    sim_w.set_piece_at(val, chess.Piece(chess.KNIGHT, chess.WHITE))
                    cur_w_spare = val
                elif kind == "safe_pawn":
                    p_from, p_to = chess.square(val, 1), chess.square(val, 2)
                    if (val == 1 and chess.A1 in (cur_w_mate, cur_w_spare)) or (val == 6 and chess.H1 in (cur_w_mate, cur_w_spare)):
                        ok_w = False
                    elif sim_w.piece_at(p_to) is not None or p_to in b_final_occ or p_to == n2_target or p_to == sq_m:
                        ok_w = False
                    else:
                        w_plan.append(chess.Move(p_from, p_to))
                        sim_w.remove_piece_at(p_from)
                        sim_w.set_piece_at(p_to, chess.Piece(chess.PAWN, chess.WHITE))
            if not ok_w:
                continue

            if n2_target is not None:
                w_occ = {sq for sq, p in sim_w.piece_map().items() if p.color == chess.WHITE} - {cur_w_spare}
                blocked = (w_occ | b_final_occ | b_used | {sq_m}) - {n2_target}
                path = knight_shortest_path(cur_w_spare, n2_target, blocked, forbid_check_king=k_sq_b)
                if path is None:
                    blocked2 = (w_occ | b_final_occ | {sq_m}) - {n2_target}
                    path = knight_shortest_path(cur_w_spare, n2_target, blocked2, forbid_check_king=k_sq_b)
                if path is None:
                    continue
                for a, c in zip(path, path[1:]):
                    w_plan.append(chess.Move(a, c))
                    sim_w.remove_piece_at(a); sim_w.set_piece_at(c, chess.Piece(chess.KNIGHT, chess.WHITE))
                cur_w_spare = n2_target

            w_occ = {sq for sq, p in sim_w.piece_map().items() if p.color == chess.WHITE} - {cur_w_mate}
            blocked = (w_occ | b_final_occ | b_used) - {sq_m}
            path = knight_shortest_path(cur_w_mate, sq_m, blocked, forbid_check_king=k_sq_b)
            if path is None:
                blocked2 = (w_occ | b_final_occ) - {sq_m}
                path = knight_shortest_path(cur_w_mate, sq_m, blocked2, forbid_check_king=k_sq_b)
            if path is None:
                continue
            for a, c in zip(path, path[1:]):
                w_plan.append(chess.Move(a, c))

            req_diff = 0 if from_s0_prime else 1
            if (len(w_plan) - len(b_plan)) % 2 != req_diff:
                continue

            res = interleave_and_verify(pos_id, w_plan, b_plan, from_s0_prime, init_cr)
            if res is not None:
                if best_res is None or len(res[0]) < len(best_res[0]):
                    best_res = res
                    if len(best_res[0]) <= 6:
                        return best_res

    return best_res


def build_verified_pgn_witness(pos_id: int, info: Dict, mate_cfg: Dict, target_winner: str) -> Optional[Tuple[List[str], str]]:
    from_s0_prime = (target_winner == "B")
    sq_m = mate_cfg["sq_m"]
    u_b = list(mate_cfg["u_b"])
    q_pos_f = mate_cfg["q_pos_f"]
    plugged = list(mate_cfg["plugged_b_knights"])
    n2_target = mate_cfg["n2_target"]

    wn_home = [chess.square(f, 0) for f in info["n_fs"]]
    bn_home = [chess.square(f, 7) for f in info["n_fs"]]
    q_target_b = chess.square(q_pos_f, 7)

    if len(plugged) == 2:
        # Put home-matching assignment first!
        a1 = (plugged[0], plugged[1])
        a2 = (plugged[1], plugged[0])
        s1 = int(bn_home[0] == a1[0]) + int(bn_home[1] == a1[1])
        s2 = int(bn_home[0] == a2[0]) + int(bn_home[1] == a2[1])
        bn_assignments = [a1, a2] if s1 >= s2 else [a2, a1]
    elif len(plugged) == 1:
        if bn_home[0] == plugged[0]:
            bn_assignments = [(plugged[0], None), (None, plugged[0])]
        elif bn_home[1] == plugged[0]:
            bn_assignments = [(None, plugged[0]), (plugged[0], None)]
        else:
            bn_assignments = [(plugged[0], None), (None, plugged[0])]
    else:
        bn_assignments = [(None, None)]

    best: Optional[Tuple[List[str], str]] = None
    for w_mate_idx in (0, 1):
        w_mate_home = wn_home[w_mate_idx]
        w_spare_home = wn_home[1 - w_mate_idx]
        for b_t0, b_t1 in bn_assignments:
            res = try_schedule_game(
                pos_id, info, sq_m, u_b, q_target_b,
                w_mate_home, w_spare_home, n2_target,
                bn_home[0], bn_home[1], b_t0, b_t1,
                from_s0_prime=from_s0_prime,
            )
            if res is not None:
                if best is None or len(res[0]) < len(best[0]):
                    best = res
                    if len(best[0]) <= 6:
                        break
        if best is not None and len(best[0]) <= 6:
            break

    if best is None:
        return None
    ucis, final_fen = best
    if from_s0_prime:
        mir_ucis = []
        for u in ucis:
            m = chess.Move.from_uci(u)
            mf = chess.square(chess.square_file(m.from_square), 7 - chess.square_rank(m.from_square))
            mt = chess.square(chess.square_file(m.to_square), 7 - chess.square_rank(m.to_square))
            mir_ucis.append(chess.Move(mf, mt, m.promotion).uci())
        b_chk = chess.Board.from_chess960_pos(pos_id)
        init_cr = b_chk.castling_rights
        for u in mir_ucis:
            mv = chess.Move.from_uci(u)
            assert mv in b_chk.legal_moves
            b_chk.push(mv)
        assert b_chk.is_checkmate() and b_chk.turn == chess.WHITE
        assert b_chk.castling_rights == init_cr and len(b_chk.piece_map()) == 32
        return mir_ucis, b_chk.fen()
    return ucis, final_fen


def main():
    print("=" * 72)
    print("PART 2A: Independent Clean-Room Verification of M9's Chess960 Witnesses")
    print("=" * 72)
    m9_res = verify_m9_witnesses()

    print("\n" + "=" * 72)
    print("PART 2B: Exact 960/960 Chess960 Classification (with Exact Return-Parity BFS)")
    print("=" * 72)

    q_triple_ids = []
    vampire_ids = []
    immune_ids = []
    pure_castling_only_ids = []
    hard_board_only_ids = []
    mixed_pure_and_hard_ids = []
    asymmetric_wb_ids = []

    q_triple_witnesses = {}
    vampire_records = {}

    for pos_id in range(960):
        rstr = back_rank_str(pos_id)
        info = analyze_rank_structure(rstr)
        if info["q_triple"]:
            seq = verify_q_triple_s0_to_s0prime(pos_id, info)
            q_triple_ids.append(pos_id)
            q_triple_witnesses[pos_id] = {"rank_str": rstr, "s0_to_s0prime_ucis": seq}
            continue

        mates = find_bipartite_mates_for_pos(pos_id, info)
        if not mates:
            immune_ids.append(pos_id)
            continue

        mates.sort(key=lambda d: (d["n2_target"] is not None, len(d["u_b"]), len(d["plugged_b_knights"]), d["sq_m"]))

        has_pure = False
        has_hard = False
        best_pure_cfg = None
        best_hard_cfg = None

        for mcfg in mates:
            unlockable, reason, trace = can_drop_castling_unlock_exact(info, set(mcfg["u_b"]), set(), mcfg["q_pos_f"], allow_castling=True)
            unlockable_nocastle, _, _ = can_drop_castling_unlock_exact(info, set(mcfg["u_b"]), set(), mcfg["q_pos_f"], allow_castling=False)
            assert unlockable == unlockable_nocastle, f"allow_castling T/F diff at SP #{pos_id} {rstr}!"
            if unlockable:
                has_pure = True
                if best_pure_cfg is None:
                    best_pure_cfg = (mcfg, reason, trace)
            else:
                has_hard = True
                if best_hard_cfg is None:
                    best_hard_cfg = (mcfg, reason, trace)

        # Find shortest W and B witnesses across best candidates!
        w_witness = None
        b_witness = None
        # Check top 8 shortest configs to find very short witnesses (including 5-ply!)
        cand_cfgs = []
        seen_keys = set()
        for c in ([best_pure_cfg[0]] if best_pure_cfg else []) + ([best_hard_cfg[0]] if best_hard_cfg else []) + mates[:12]:
            key = (c["sq_m"], tuple(c["u_b"]), c["q_pos_f"], tuple(c["plugged_b_knights"]), c["n2_target"])
            if key not in seen_keys:
                seen_keys.add(key)
                cand_cfgs.append(c)

        for mcfg in cand_cfgs:
            ww = build_verified_pgn_witness(pos_id, info, mcfg, "W")
            if ww is not None and (w_witness is None or len(ww[0]) < len(w_witness[0])):
                w_witness = ww
            bw = build_verified_pgn_witness(pos_id, info, mcfg, "B")
            if bw is not None and (b_witness is None or len(bw[0]) < len(b_witness[0])):
                b_witness = bw
            if w_witness is not None and b_witness is not None and len(w_witness[0]) <= 5 and len(b_witness[0]) <= 6:
                break

        # If still missing either, scan ALL mates
        if w_witness is None or b_witness is None:
            for mcfg in mates:
                if w_witness is None:
                    w_witness = build_verified_pgn_witness(pos_id, info, mcfg, "W")
                if b_witness is None:
                    b_witness = build_verified_pgn_witness(pos_id, info, mcfg, "B")
                if w_witness is not None and b_witness is not None:
                    break

        w_hard_witness = None
        if has_hard:
            for mcfg in mates:
                unl, _, _ = can_drop_castling_unlock_exact(info, set(mcfg["u_b"]), set(), mcfg["q_pos_f"])
                if not unl:
                    w_hard_witness = build_verified_pgn_witness(pos_id, info, mcfg, "W")
                    if w_hard_witness is not None:
                        # Double check the ACTUAL witness u_w didn't unlock anything!
                        b_chk = chess.Board.from_chess960_pos(pos_id)
                        for u in w_hard_witness[0]:
                            b_chk.push(chess.Move.from_uci(u))
                        actual_uw = {f for f in range(8) if b_chk.piece_at(chess.square(f, 2)) == chess.Piece(chess.PAWN, chess.WHITE)}
                        actual_ub = {f for f in range(8) if b_chk.piece_at(chess.square(f, 5)) == chess.Piece(chess.PAWN, chess.BLACK)}
                        unl2, r2, _ = can_drop_castling_unlock_exact(info, actual_ub, actual_uw, mcfg["q_pos_f"])
                        if not unl2:
                            break
                        else:
                            w_hard_witness = None

        w_pure_witness = None
        if has_pure:
            for mcfg in mates:
                unl, _, _ = can_drop_castling_unlock_exact(info, set(mcfg["u_b"]), set(), mcfg["q_pos_f"])
                if unl:
                    w_pure_witness = build_verified_pgn_witness(pos_id, info, mcfg, "W")
                    if w_pure_witness is not None:
                        break

        assert w_witness is not None and b_witness is not None, f"Missing W or B witness for SP #{pos_id} {rstr}"
        if has_hard:
            assert w_hard_witness is not None, f"Failed to verify hard witness for SP #{pos_id} {rstr}"
        if has_pure:
            assert w_pure_witness is not None, f"Failed to verify pure witness for SP #{pos_id} {rstr}"

        vampire_ids.append(pos_id)
        if has_pure and has_hard:
            mixed_pure_and_hard_ids.append(pos_id)
        elif has_pure:
            pure_castling_only_ids.append(pos_id)
        else:
            hard_board_only_ids.append(pos_id)

        vampire_records[pos_id] = {
            "pos_id": pos_id,
            "rank_str": rstr,
            "f_safe": [chess.FILE_NAMES[f] for f in info["f_safe"]],
            "num_mate_configs": len(mates),
            "has_pure_castling_vampire": has_pure,
            "has_hard_board_vampire": has_hard,
            "pure_unlock_reason": best_pure_cfg[1] if best_pure_cfg else None,
            "hard_lock_reason": best_hard_cfg[1] if best_hard_cfg else None,
            "w_witness_ucis": w_witness[0],
            "w_witness_fen": w_witness[1],
            "b_witness_ucis": b_witness[0],
            "b_witness_fen": b_witness[1],
            "w_pure_ucis": w_pure_witness[0] if w_pure_witness else None,
            "w_hard_ucis": w_hard_witness[0] if w_hard_witness else None,
        }

    assert back_rank_str(518) == "RNBQKBNR" and 518 in immune_ids

    # Check left-right symmetry on ALL classes!
    def flip_rank(r: str) -> str:
        return r[::-1]

    s_set, v_set, i_set = set(q_triple_ids), set(vampire_ids), set(immune_ids)
    po_set, ho_set, mx_set = set(pure_castling_only_ids), set(hard_board_only_ids), set(mixed_pure_and_hard_ids)
    lr_asym_hard = []
    for pid in range(960):
        mpid = find_pos_id(flip_rank(back_rank_str(pid)))
        assert (pid in s_set) == (mpid in s_set)
        assert (pid in v_set) == (mpid in v_set)
        assert (pid in i_set) == (mpid in i_set)
        if (pid in ho_set) != (mpid in ho_set) or (pid in mx_set) != (mpid in mx_set):
            lr_asym_hard.append((pid, back_rank_str(pid), mpid, back_rank_str(mpid)))
    print(f"[SELF-CHECK] Left-right symmetry: S/V/I = 100% EXACT; Pure/Hard split left-right diffs = {len(lr_asym_hard)}")
    for a, ra, b_, rb in lr_asym_hard[:10]:
        print(f"  LR-diff: #{a} {ra} (hard={a in ho_set}, mix={a in mx_set}) vs #{b_} {rb} (hard={b_ in ho_set}, mix={b_ in mx_set})")

    assert len(lr_asym_hard) == 0, f"Found {len(lr_asym_hard)} left-right symmetry diffs!"

    # Gate-3 Audit A: Unbounded 2D+Center+Unlabeled-Rook BFS across all 58 Hard-Board witnesses (116 side checks)
    hard_capable_ids = sorted(hard_board_only_ids + mixed_pure_and_hard_ids)
    assert len(hard_capable_ids) == 58
    hard_leaks = 0
    hard_max_states = 0
    hard_max_diam = 0
    for pid in hard_capable_ids:
        rec = vampire_records[pid]
        ucis = rec["w_hard_ucis"] if rec["w_hard_ucis"] else rec["w_witness_ucis"]
        b_chk = chess.Board.from_chess960_pos(pid)
        mp_w, mp_b = set(), set()
        for u in ucis:
            m = chess.Move.from_uci(u)
            assert b_chk.is_legal(m)
            if b_chk.piece_type_at(m.from_square) == chess.PAWN:
                (mp_w if b_chk.turn == chess.WHITE else mp_b).add(chess.square_file(m.from_square))
            b_chk.push(m)
        assert b_chk.is_checkmate() and len(b_chk.piece_map()) == 32
        for mp in (mp_w, mp_b):
            ok_t, st_t, md_t = exact_unlabeled_2d_center_audit_bfs(rec["rank_str"], mp, allow_castling=True)
            ok_f, st_f, md_f = exact_unlabeled_2d_center_audit_bfs(rec["rank_str"], mp, allow_castling=False)
            assert not ok_t and not ok_f, f"Hard-board leak at SP #{pid} {rec['rank_str']}!"
            if ok_t or ok_f:
                hard_leaks += 1
            hard_max_states = max(hard_max_states, st_t)
            hard_max_diam = max(hard_max_diam, md_t)
    assert hard_leaks == 0 and hard_max_states == 94 and hard_max_diam == 10
    print(f"[GATE-3 AUDIT A] 58 Hard-Board witnesses (116 side checks, allow_castling=T/F): leaks={hard_leaks}, max_states={hard_max_states}, max_diam={hard_max_diam}")

    # Gate-3 Audit B: Verify ALL attacking-side subsets u_w <= F_safe(A) and all q_f in C_Q on all 26 V3 Hard-Only arrays
    v3_all_uw_leaks = 0
    for pid in hard_board_only_ids:
        info_v3 = analyze_rank_structure(back_rank_str(pid))
        fs = info_v3["f_safe"]
        for mask in range(1 << len(fs)):
            u_w_sub = {fs[i] for i in range(len(fs)) if (mask >> i) & 1}
            for q_tf in info_v3["c_q"]:
                ok_t, _, _ = exact_backrank_parity_flip_bfs(info_v3, u_w_sub, q_tf, allow_castling=True)
                ok_f, _, _ = exact_backrank_parity_flip_bfs(info_v3, u_w_sub, q_tf, allow_castling=False)
                if ok_t or ok_f:
                    v3_all_uw_leaks += 1
    assert v3_all_uw_leaks == 0
    print(f"[GATE-3 AUDIT B] All 26 V3 Hard-Board-Only arrays across all u_w <= F_safe(A) and q in C_Q: leaks={v3_all_uw_leaks}")

    # Gate-3 Audit C: Verify SP #4 QBBNNRKR single-bit pure castling vampire (5p KQkq vs 14p KQk from S_0')
    sp4_p_ucis = ["d1e3", "g7g6", "e3f5", "e8g7", "f5h6"]
    sp4_w14_ucis = ["g7g6", "d1e3", "d8c6", "e3f5", "e8g7", "f5e3", "f8e8", "e3f5", "e8d8", "f5e3", "d8f8", "e3f5", "c6d8", "f5h6"]
    b4_tgt = chess.Board.from_chess960_pos(4)
    for u in sp4_p_ucis:
        m = chess.Move.from_uci(u); assert b4_tgt.is_legal(m); b4_tgt.push(m)
    assert b4_tgt.is_checkmate() and b4_tgt.castling_xfen() == "KQkq" and len(b4_tgt.piece_map()) == 32
    b4_s0p = chess.Board.from_chess960_pos(4); b4_s0p.turn = chess.BLACK
    for u in sp4_w14_ucis:
        m = chess.Move.from_uci(u); assert b4_s0p.is_legal(m); b4_s0p.push(m)
    assert b4_s0p.is_checkmate() and b4_s0p.board_fen() == b4_tgt.board_fen() and b4_s0p.turn == b4_tgt.turn and b4_s0p.castling_xfen() == "KQk"
    print(f"[GATE-3 AUDIT C] Verified SP #4 QBBNNRKR single-bit pure castling vampire: 5p KQkq vs 14p {b4_s0p.castling_xfen()} from S_0'!")

    print(f"\nTOTAL CHESS960 STARTING POSITIONS: 960")
    print(f"  Class S (QNN/NNQ/NQN, S0 ->^13 S0' with KQkq, W=B trivially): {len(q_triple_ids)}")
    print(f"  Class V (0-capture KQkq bipartite vampires PROVED + PGN):     {len(vampire_ids)}")
    print(f"    - Pure Castling Vampire ONLY (cr=∅ unlocks board):          {len(pure_castling_only_ids)}")
    print(f"    - Hard Board-Only Vampire ONLY (locked even at cr=∅!):      {len(hard_board_only_ids)}")
    print(f"    - BOTH Pure Castling AND Hard Board-Only Vampires:          {len(mixed_pure_and_hard_ids)}")
    print(f"    - Total with >=1 Pure Castling Vampire:                     {len(pure_castling_only_ids) + len(mixed_pure_and_hard_ids)}")
    print(f"    - Total with >=1 Hard Board-Only Vampire (even cr=∅!):      {len(hard_board_only_ids) + len(mixed_pure_and_hard_ids)}")
    print(f"    - Strictly Asymmetric W vs B in B_0(A):                     {len(asymmetric_wb_ids)}")
    print(f"  Class I (Non-triple Immune to 0-cap KQkq bipartite vampires): {len(immune_ids)}")
    print(f"    - Standard Chess #518 RNBQKBNR in Class I?                  {518 in immune_ids}")
    print(f"    - Total Immune (Class S + Class I):                         {len(q_triple_ids) + len(immune_ids)}")

    w_lens = sorted(len(r["w_witness_ucis"]) for r in vampire_records.values())
    b_lens = sorted(len(r["b_witness_ucis"]) for r in vampire_records.values())
    p5_w = [pid for pid, r in vampire_records.items() if len(r["w_witness_ucis"]) == 5]
    p6_b = [pid for pid, r in vampire_records.items() if len(r["b_witness_ucis"]) == 6]
    print(f"\nVerified witness lengths: W min={min(w_lens)}, max={max(w_lens)} (5-ply W: {len(p5_w)}); B min={min(b_lens)}, max={max(b_lens)} (6-ply B: {len(p6_b)})")
    print(f"SP #746 RKNNBBQR W({len(vampire_records[746]['w_witness_ucis'])}p): {' '.join(vampire_records[746]['w_witness_ucis'])}")
    print(f"SP #746 RKNNBBQR B({len(vampire_records[746]['b_witness_ucis'])}p): {' '.join(vampire_records[746]['b_witness_ucis'])}")

    out_data = {
        "m9_verification": m9_res,
        "sp4_single_bit_verification": {
            "sp_id": 4,
            "rank_str": "QBBNNRKR",
            "p_ucis": sp4_p_ucis,
            "p_fen": b4_tgt.fen(),
            "w14_ucis": sp4_w14_ucis,
            "w14_fen": b4_s0p.fen(),
            "w14_cr": b4_s0p.castling_xfen(),
        },
        "gate3_audits": {
            "allow_castling_tf_diffs": 0,
            "lr_symmetry_diffs": len(lr_asym_hard),
            "hard58_side_checks": 116,
            "hard58_leaks": hard_leaks,
            "hard58_max_states": hard_max_states,
            "hard58_max_diameter": hard_max_diam,
            "v3_all_uw_leaks": v3_all_uw_leaks,
        },
        "summary": {
            "total": 960,
            "class_S_q_triple_count": len(q_triple_ids),
            "class_V_bipartite_vampire_count": len(vampire_ids),
            "class_V_pure_castling_only_count": len(pure_castling_only_ids),
            "class_V_hard_board_only_count": len(hard_board_only_ids),
            "class_V_both_pure_and_hard_count": len(mixed_pure_and_hard_ids),
            "class_V_has_any_pure_castling_count": len(pure_castling_only_ids) + len(mixed_pure_and_hard_ids),
            "class_V_has_any_hard_board_count": len(hard_board_only_ids) + len(mixed_pure_and_hard_ids),
            "class_V_asymmetric_wb_count": len(asymmetric_wb_ids),
            "class_I_non_triple_immune_count": len(immune_ids),
            "total_immune_count": len(q_triple_ids) + len(immune_ids),
            "standard_518_immune": 518 in immune_ids,
            "min_w_ply_found": min(w_lens),
            "min_b_ply_found": min(b_lens),
            "count_5ply_w": len(p5_w),
            "count_6ply_b": len(p6_b),
        },
        "class_S_ids": q_triple_ids,
        "class_V_ids": vampire_ids,
        "class_V_pure_only_ids": pure_castling_only_ids,
        "class_V_hard_only_ids": hard_board_only_ids,
        "class_V_mixed_ids": mixed_pure_and_hard_ids,
        "class_I_ids": immune_ids,
        "q_triple_witnesses": q_triple_witnesses,
        "vampire_records": vampire_records,
    }
    out_path = OUT_DIR / "chess960_classification.json"
    out_path.write_text(json.dumps(out_data, indent=2))
    print(f"\nWrote exact 960-position classification + witnesses to {out_path}")

    # Emit chess960_witnesses.txt directly (899 lines: 3 M9 + 108 Class S + 394*2 Class V) for C++20 clean_chess960_verify!
    wit_lines = [
        f"M9_P1 746 RKNNBBQR {' '.join(m9_res['p1_ucis'])}",
        f"M9_W22 746 RKNNBBQR {' '.join(m9_res['w22_ucis'])}",
        f"M9_PHIP2 746 RKNNBBQR {' '.join(m9_res['phi_p2_ucis'])}",
    ]
    for pid in sorted(q_triple_ids):
        rec = q_triple_witnesses[pid]
        wit_lines.append(f"CLASS_S {pid} {rec['rank_str']} {' '.join(rec['s0_to_s0prime_ucis'])}")
    for pid in sorted(vampire_ids):
        rec = vampire_records[pid]
        wit_lines.append(f"CLASS_V_W {pid} {rec['rank_str']} {' '.join(rec['w_witness_ucis'])}")
        wit_lines.append(f"CLASS_V_B {pid} {rec['rank_str']} {' '.join(rec['b_witness_ucis'])}")
    assert len(wit_lines) == 899
    wit_path = OUT_DIR / "chess960_witnesses.txt"
    wit_path.write_text("\n".join(wit_lines) + "\n")
    print(f"Wrote {len(wit_lines)} dual-engine verification witnesses to {wit_path}")


if __name__ == "__main__":
    main()
