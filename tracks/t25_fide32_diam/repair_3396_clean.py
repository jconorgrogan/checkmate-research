#!/usr/bin/env python3
"""
CLEAN PIECE-TOUR DECOMPOSITION ZERO-EXCESS (clock_new == 0) CLOSER FOR ALL 3,396 2-PAWN ROWS
IN Checkmate-32-Proof/Checkmate-Castling/{continuations.csv, triangle.csv, next.csv}!!

Decomposes each `forced.csv` witness game into individual piece tours (stripping dummy waits),
flips starter parity BEFORE sealing the final trap knight via either:
  (A) Double-push compression/expansion (`x7x6+x6x5 <-> x7x5`, `x2x3+x3x4 <-> x2x4`), OR
  (B) Black/White 3-move slider triangle (`b7b6+c8b7a6c8`, `c7c6+d8c7b6d8`, `g7g6+f8g7h6f8`, etc.)
      executed BEFORE the second knight enters its trap and BEFORE `a7a6`/`h7h6`!
Then executes a clean dependency-respecting scheduler holding a pawn move of `last_col`
for the VERY LAST PLY -> `clock_new == 0` (ZERO EXCESS!), verified independently in `chess 2.0.0`!
"""
import csv
import pathlib
from collections import Counter, deque
import chess

assert __debug__

CC = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Castling")


def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p)
        if q != "0"
    )


def mirror_uci(u: str) -> str:
    m = chess.Move.from_uci(u)
    return chess.Move(chess.square_mirror(m.from_square), chess.square_mirror(m.to_square)).uci()


def get_forced_game_oriented(row):
    mvs = row[7].split()
    if row[5] == "1":
        return chess.WHITE, mvs
    return chess.BLACK, [mirror_uci(u) for u in mvs]


def decompose_tours(starter: bool, mvs: list[str]):
    """
    Replay mvs from Start and extract per-piece move lists (eliminating closed loops per piece!).
    Returns dict {piece_id: [(from_sq, to_sq, is_pawn), ...]} for every piece that moved!
    """
    b = chess.Board(); b.turn = starter
    # Track piece_id on every square: id = initial square (0..63)!
    sq2id = {sq: sq for sq in range(64) if b.piece_at(sq) is not None}
    tours = {}  # pid -> list of uci moves
    pcol = {sq: b.color_at(sq) for sq in sq2id}
    ppt = {sq: b.piece_type_at(sq) for sq in sq2id}
    for u in mvs:
        m = chess.Move.from_uci(u)
        pid = sq2id.pop(m.from_square)
        assert m.to_square not in sq2id
        sq2id[m.to_square] = pid
        tours.setdefault(pid, []).append(u)
        b.push(m)
    # Remove simple closed loops inside each non-pawn piece tour (e.g. a1b1, b1a1 or b1a3, a3b1)!
    clean = {}
    for pid, seq in tours.items():
        if ppt[pid] == chess.PAWN:
            clean[pid] = list(seq)
            continue
        # Walk visited squares and pop cycles!
        pos = [pid]
        out = []
        for u in seq:
            to_sq = chess.Move.from_uci(u).to_square
            if to_sq in pos:
                idx = pos.index(to_sq)
                pos = pos[:idx+1]
                out = out[:idx]
            else:
                pos.append(to_sq)
                out.append(u)
        if out:
            clean[pid] = out
    return clean, pcol, ppt


def schedule_tours(opp_starter: bool, w_tours: list[list[str]], b_tours: list[list[str]],
                   final_pawn_uci: str, target_board: chess.Board, req_rights: int):
    """
    Dynamic dependency-aware scheduler for independent piece tours!
    - `w_tours`, `b_tours`: lists of active move queues (each queue is one piece's ordered tour,
      with `final_pawn_uci` already removed so it is played ONLY as the very last ply!).
    - Any tour whose front move is legal (and doesn't block a still-needed prerequisite or check)
      can advance! Prioritize:
        1. Rook/slider triangle tours & early trap tours
        2. Pawn pushes ONLY after knights that pass through their destination have already finished!
        3. Hold the last non-trapped knight tour's final move until all waits are done (so that side
           ALWAYS retains a free wait knight until the very end!).
    """
    tgt_turn = target_board.turn
    last_col = not tgt_turn
    fm = chess.Move.from_uci(final_pawn_uci)

    # Check exact parity match!
    tot_w = sum(len(q) for q in w_tours) + (1 if last_col == chess.WHITE else 0)
    tot_b = sum(len(q) for q in b_tours) + (1 if last_col == chess.BLACK else 0)
    if opp_starter == chess.WHITE:
        if (tot_w - tot_b - (1 if tgt_turn == chess.BLACK else 0)) % 2 != 0:
            return None
    else:
        if (tot_b - tot_w - (1 if tgt_turn == chess.WHITE else 0)) % 2 != 0:
            return None

    # Precompute which squares are STILL NEEDED (as from/to) by future non-pawn moves of both sides!
    # A pawn move onto `sq` should wait until NO non-pawn tour still visits `sq` (nor needs `sq` open for a slider/pawn)!
    # A rook move into `a7/h7` happens after `a7a6/h7h6` (automatically enforced by legality!).
    # A sealing pawn push (a7a6, b7b6, c7c6, g7g6, h7h6, a2a3, h2h3, f2f3, f7f6) must wait until
    # any knight whose FINAL square is trapped behind it (a8, b8, g8, h8, a7, h7, a1, h1, g1) has arrived!
    # Let's check exact trap-seal dependencies automatically:
    seal_deps = {
        "b7b6": {chess.A8}, "c7c6": {chess.B8}, "a7a6": {chess.B8},
        "g7g6": {chess.H8}, "h7h6": {chess.G8}, "f7f6": {chess.G8},
        "h2h3": {chess.G1}, "f2f3": {chess.G1}, "a2a3": {chess.B1, chess.A1},
    }
    # Also a slider triangle's target square (a6 for b7b6, b6 for c7c6, h6 for g7g6, etc.) must stay empty during the triangle!
    tri_sq = {"c8b7": chess.A6, "b7a6": chess.A6, "d8c7": chess.B6, "c7b6": chess.B6,
              "c8d7": chess.E6, "d7e6": chess.E6, "f8e7": chess.D6, "e7d6": chess.D6,
              "f8g7": chess.H6, "g7h6": chess.H6,
              "c1b2": chess.A3, "b2a3": chess.A3, "d1c2": chess.B3, "c2b3": chess.B3,
              "c1d2": chess.E3, "d2e3": chess.E3, "f1e2": chess.D3, "e2d3": chess.D3,
              "f1g2": chess.H3, "g2h3": chess.H3}

    wq = [deque(t) for t in w_tours if t]
    bq = [deque(t) for t in b_tours if t]

    bd = chess.Board(); bd.turn = opp_starter
    w_back = None; b_back = None
    played = []

    def all_future_sqs(qs):
        s = set()
        for q in qs:
            for u in q:
                m = chess.Move.from_uci(u)
                s.add(m.from_square); s.add(m.to_square)
        return s

    def future_non_pawn_sqs(qs):
        s = set()
        for q in qs:
            if len(q) == 1 and chess.square_file(chess.Move.from_uci(q[0]).from_square) == chess.square_file(chess.Move.from_uci(q[0]).to_square):
                # Might be pawn or rook — include if rook!
                pass
            for u in q:
                m = chess.Move.from_uci(u)
                s.add(m.to_square)
        return s

    trap_sqs = {chess.A8, chess.B8, chess.G8, chess.H8, chess.A7, chess.H7, chess.G1, chess.A1, chess.H1}
    def pick_wait(col, active_qs, avoid_sqs=frozenset()):
        # Pick a reversible quiet non-checking wait move for `col` that doesn't break req_rights,
        # land on a trap square, or block opponent!
        best = None
        for m in bd.legal_moves:
            if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
            if (req_rights & chess.BB_A1) and m.from_square in (chess.A1, chess.E1): continue
            if (req_rights & chess.BB_H1) and m.from_square in (chess.H1, chess.E1): continue
            if (req_rights & chess.BB_A8) and m.from_square in (chess.A8, chess.E8): continue
            if (req_rights & chess.BB_H8) and m.from_square in (chess.H8, chess.E8): continue
            bd.push(m); ok = not bd.is_check(); bd.pop()
            if ok:
                is_tr = 1 if (bd.piece_type_at(m.from_square) == chess.KNIGHT and m.to_square in trap_sqs) else 0
                sc = (is_tr, 1 if m.to_square in avoid_sqs else 0, 1 if m.from_square in avoid_sqs else 0)
                if best is None or sc < best[0]:
                    best = (sc, m, chess.Move(m.to_square, m.from_square))
        return (best[1], best[2]) if best else None

    for step in range(130):
        rem_w_mvs = sum(len(q) for q in wq)
        rem_b_mvs = sum(len(q) for q in bq)
        if rem_w_mvs == 0 and rem_b_mvs == 0 and w_back is None and b_back is None:
            if bd.turn == last_col and bd.is_legal(fm) and not bd.is_capture(fm):
                bd.push(fm); played.append(final_pawn_uci)
                if (not bd.is_check()
                    and bd.board_fen() == target_board.board_fen()
                    and bd.turn == tgt_turn
                    and (bd.castling_rights & req_rights) == req_rights
                    and not bd.has_legal_en_passant()
                    and bd.halfmove_clock == 0):
                    return played
            return None

        col = bd.turn
        my_qs = wq if col == chess.WHITE else bq
        op_qs = bq if col == chess.WHITE else wq
        my_back = w_back if col == chess.WHITE else b_back
        op_back = b_back if col == chess.WHITE else w_back

        # Immediate next target squares of opponent's front moves (so we vacate if sitting on one!)
        op_front_to = {chess.Move.from_uci(oq[0]).to_square for oq in op_qs if oq}
        op_pass = set()
        for oq in op_qs:
            for u in oq: op_pass.add(chess.Move.from_uci(u).to_square)
        if op_back is not None:
            op_pass.add(op_back.to_square)

        mv = None
        if my_back is not None:
            if bd.is_legal(my_back) and not bd.is_capture(my_back):
                bd.push(my_back); ok = not bd.is_check(); bd.pop()
                if ok:
                    mv = my_back
                    if col == chess.WHITE: w_back = None
                    else: b_back = None

        if mv is None:
            # Check if any of our pieces currently BLOCKS an opponent's immediate front target!
            blocking_op = any(q and chess.Move.from_uci(q[0]).from_square in op_front_to for q in my_qs)
            # Check if we MUST inject a wait pair because opponent has more moves left than we do!
            rw_tot = rem_w_mvs + (1 if last_col == chess.WHITE else 0)
            rb_tot = rem_b_mvs + (1 if last_col == chess.BLACK else 0)
            my_rem = rem_w_mvs if col == chess.WHITE else rem_b_mvs
            need_wait = (
                not blocking_op
                and (((rb_tot >= rw_tot) if last_col == chess.WHITE else (rb_tot > rw_tot))
                     if col == chess.WHITE else
                     ((rw_tot >= rb_tot) if last_col == chess.BLACK else (rw_tot > rb_tot)))
                and my_rem == 0
            )
            if need_wait and my_back is None:
                rw = pick_wait(col, my_qs, op_pass)
                if rw is not None:
                    mv, bk = rw
                    if col == chess.WHITE: w_back = bk
                    else: b_back = bk

        if mv is None:
            # Choose best legal front move among my_qs!
            active_tri_sqs = set()
            for q in wq + bq:
                for u in q:
                    if u in tri_sq: active_tri_sqs.add(tri_sq[u])
            pending_ends = set()
            pending_pass = set()
            for q in wq + bq:
                if q:
                    m0 = chess.Move.from_uci(q[0])
                    if bd.piece_type_at(m0.from_square) != chess.PAWN:
                        pending_ends.add(chess.Move.from_uci(q[-1]).to_square)
                        for u in q: pending_pass.add(chess.Move.from_uci(u).to_square)
            if op_back is not None:
                pending_pass.add(op_back.to_square)

            cands = []
            for qi, q in enumerate(my_qs):
                if not q: continue
                u = q[0]; m = chess.Move.from_uci(u)
                if op_back is not None and m.to_square == op_back.to_square: continue
                if not (bd.is_legal(m) and not bd.is_capture(m)): continue
                bd.push(m); ok = not bd.is_check(); bd.pop()
                if not ok: continue
                is_p = (bd.piece_type_at(m.from_square) == chess.PAWN)
                pen = 0
                if is_p:
                    # HARD block: NEVER push a pawn onto a square still needed by a triangle, non-pawn tour, or its trapped knight!
                    if m.to_square in active_tri_sqs or m.to_square in pending_pass:
                        continue
                    if u in seal_deps and (seal_deps[u] & pending_ends):
                        continue
                    if any(len(oq) >= 3 and oq[0] in tri_sq for oq in my_qs):
                        pen -= 5
                    else:
                        pen += 5
                else:
                    if u in tri_sq: pen -= 20
                    if m.from_square in op_front_to: pen -= 60
                    other_pass = set(op_pass)
                    for oqi, oq in enumerate(my_qs):
                        if oqi != qi:
                            for ou in oq: other_pass.add(chess.Move.from_uci(ou).to_square)
                    if len(q) == 1 and (m.to_square in other_pass or m.to_square in active_tri_sqs):
                        pen += 150
                    if bd.piece_type_at(m.from_square) == chess.KNIGHT and len(q) == 1 and m.to_square in trap_sqs:
                        # Check literally whether `col` STILL has a safe wait move AFTER playing `m`!
                        bd.push(m); bd.turn = col
                        has_w_after = (pick_wait(col, my_qs, op_pass) is not None)
                        bd.pop()
                        rem_op = sum(len(oq) for oq in op_qs)
                        plugs_op_rook = (col == chess.BLACK and m.to_square in (chess.G1, chess.B1))
                        my_non_tr = sum(len(oq) for oqi, oq in enumerate(my_qs) if oqi != qi)
                        if (not has_w_after and rem_op > 1) or (plugs_op_rook and (rem_op > 0 or my_non_tr > 0)): pen += 200
                        else: pen += 10
                cands.append((pen, qi, m))
            if cands:
                cands.sort(key=lambda x: x[0])
                if cands[0][0] >= 100 and my_back is None:
                    rw = pick_wait(col, my_qs, op_pass)
                    if rw is not None:
                        mv, bk = rw
                        if col == chess.WHITE: w_back = bk
                        else: b_back = bk
                if mv is None:
                    _, qi, mv = cands[0]
                    my_qs[qi].popleft()
            else:
                if my_back is None:
                    rw = pick_wait(col, my_qs, op_pass)
                    if rw is None: return None
                    mv, bk = rw
                    if col == chess.WHITE: w_back = bk
                    else: b_back = bk
                else:
                    return None

        bd.push(mv); played.append(mv.uci())
        if bd.is_check(): return None
    return None


def repair_job(orig_starter: bool, orig_mvs: list[str], target_board: chess.Board, req_rights: int):
    opp_starter = not orig_starter
    tours, pcol, ppt = decompose_tours(orig_starter, orig_mvs)
    w_base = [tours[pid] for pid in sorted(tours) if pcol[pid] == chess.WHITE]
    b_base = [tours[pid] for pid in sorted(tours) if pcol[pid] == chess.BLACK]
    last_col = not target_board.turn

    b_tri = {
        "b7b6": ["c8b7", "b7a6", "a6c8"], "c7c6": ["d8c7", "c7b6", "b6d8"],
        "d7d6": ["c8d7", "d7e6", "e6c8"], "e7e6": ["f8e7", "e7d6", "d6f8"],
        "g7g6": ["f8g7", "g7h6", "h6f8"],
    }
    w_tri = {
        "b2b3": ["c1b2", "b2a3", "a3c1"], "c2c3": ["d1c2", "c2b3", "b3d1"],
        "d2d3": ["c1d2", "d2e3", "e3c1"], "e2e3": ["f1e2", "e2d3", "d3f1"],
        "g2g3": ["f1g2", "g2h3", "h3f1"],
    }

    # Generate parity-flipped (w_tours, b_tours) candidates!
    cands = []
    # 1. Compress/expand any 2-square pawn tour in W or B
    for side, base_ts in [("W", w_base), ("B", b_base)]:
        for ti, t in enumerate(base_ts):
            if len(t) == 2:
                m1, m2 = chess.Move.from_uci(t[0]), chess.Move.from_uci(t[1])
                if chess.square_file(m1.from_square) == chess.square_file(m2.to_square) and abs(m2.to_square - m1.from_square) == 16:
                    # 2-step pawn -> compress to 1 double push!
                    nt = [chess.Move(m1.from_square, m2.to_square).uci()]
                    nts = base_ts[:ti] + [nt] + base_ts[ti+1:]
                    cands.append((nts, b_base) if side == "W" else (w_base, nts))
            elif len(t) == 1:
                m1 = chess.Move.from_uci(t[0])
                if abs(m1.to_square - m1.from_square) == 16 and chess.square_file(m1.from_square) == chess.square_file(m1.to_square):
                    mid = (m1.from_square + m1.to_square) // 2
                    nt = [chess.Move(m1.from_square, mid).uci(), chess.Move(mid, m1.to_square).uci()]
                    nts = base_ts[:ti] + [nt] + base_ts[ti+1:]
                    cands.append((nts, b_base) if side == "W" else (w_base, nts))

    # 2. Add 3-move slider triangle for any single-step {b6,c6,d6,e6,g6} (B) or {b3,c3,d3,e3,g3} (W)
    for t in b_base:
        if len(t) == 1 and t[0] in b_tri:
            cands.append((w_base, b_base + [b_tri[t[0]]]))
    for t in w_base:
        if len(t) == 1 and t[0] in w_tri:
            cands.append((w_base + [w_tri[t[0]]], b_base))

    # For each parity-flipped (wt, bt), pick each single-move final pawn of last_col!
    for wt, bt in cands:
        last_ts = wt if last_col == chess.WHITE else bt
        for ti, t in enumerate(last_ts):
            # Must be a pawn tour (from rank 2->3/4 or 3->4 for W; rank 7->6/5 or 6->5 for B)
            u_last = t[-1]
            m = chess.Move.from_uci(u_last)
            fr, tr = chess.square_rank(m.from_square), chess.square_rank(m.to_square)
            if chess.square_file(m.from_square) != chess.square_file(m.to_square): continue
            if last_col == chess.WHITE and not (fr in (1, 2) and tr > fr): continue
            if last_col == chess.BLACK and not (fr in (6, 5) and tr < fr): continue
            # Don't hold a pawn that opens a triangle we just added!
            if last_col == chess.WHITE and u_last in w_tri and any(q == w_tri[u_last] for q in wt): continue
            if last_col == chess.BLACK and u_last in b_tri and any(q == b_tri[u_last] for q in bt): continue
            nt = t[:-1]
            n_last = last_ts[:ti] + ([nt] if nt else []) + last_ts[ti+1:]
            wt2, bt2 = (n_last, bt) if last_col == chess.WHITE else (wt, n_last)
            res = schedule_tours(opp_starter, wt2, bt2, u_last, target_board, req_rights)
            if res is not None:
                return res
    return None


def main():
    with open(CC / "forced.csv") as f: forced = list(csv.reader(f))[1:]
    with open(CC / "continuations.csv") as f: cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f: tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    def rb(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    jobs = []
    for cs, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(cs); b = rb(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv); alts = alt_s.split(); lm = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(lm.to_square) == chess.PAWN or len(alts) != 2: continue
        prev = a.copy(stack=False); prev.set_piece_at(lm.from_square, prev.remove_piece_at(lm.to_square))
        if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
            st, mvs = get_forced_game_oriented(forced[i])
            jobs.append(("cont_c1", i, forced[i][0], st, mvs + [mv_s], a))
    for cs, mv_s, _ in tri:
        i = int(cs); b = rb(i); b.push_uci(mv_s)
        st, mvs = get_forced_game_oriented(forced[i])
        jobs.append(("tri_c5", i, forced[i][0], st, mvs + [mv_s], b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            b = rb(i)
            m_mv = chess.Move.from_uci(m_s); mp = (b.piece_type_at(m_mv.from_square) == chess.PAWN); b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); np = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            oc = 0 if np else (1 if mp else 2); b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); lm = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(lm.to_square) == chess.PAWN or len(alts) != 2: continue
            prev = bm.copy(stack=False); prev.set_piece_at(lm.from_square, prev.remove_piece_at(lm.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and oc == 0:
                st, mvs = get_forced_game_oriented(forced[i])
                jobs.append(("next_c1", i, forced[i][0], st, mvs + [m_s, n_s], b))

    ok_by = Counter(); fail_by = Counter(); samples = []
    for idx_j, (src, i, tag, st, mvs, tgt) in enumerate(jobs):
        req = rights_mask(tag)
        res = repair_job(st, mvs, tgt, req)
        if res is not None:
            chk = chess.Board(); chk.turn = not st
            reps = Counter([chk._transposition_key()])
            for u in res:
                m = chess.Move.from_uci(u)
                assert chk.is_legal(m) and not chk.is_capture(m)
                chk.push(m); assert not chk.is_check()
                reps[chk._transposition_key()] += 1
            assert chk.board_fen() == tgt.board_fen() and chk.turn == tgt.turn
            assert (chk.castling_rights & req) == req and not chk.has_legal_en_passant()
            assert chk.halfmove_clock == 0 and max(reps.values()) <= 4
            ok_by[src] += 1
        else:
            fail_by[src] += 1
            if len(samples) < 8: samples.append((src, i, tag, mvs[-3:], tgt.fen()))
        if (idx_j + 1) % 500 == 0:
            print(f"  progress {idx_j+1}/{len(jobs)}: ok={dict(ok_by)}, fail={dict(fail_by)}", flush=True)

    print("=" * 80)
    print(f"PIECE-TOUR ZERO-EXCESS (clock_new == 0) REPAIR OF ALL {len(jobs)} 2-PAWN ROWS")
    print("=" * 80)
    for src in ("cont_c1", "next_c1", "tri_c5"):
        o, fl = ok_by[src], fail_by[src]
        print(f"  {src:8s}: CLOSED AT clock_new==0: {o:4d} / {o+fl:4d} (fails={fl})")
    print(f"  TOTAL   : {sum(ok_by.values()):4d} / {len(jobs):4d}")
    if samples:
        print("  Sample fails:")
        for s in samples: print("   ", s)


if __name__ == "__main__":
    main()
