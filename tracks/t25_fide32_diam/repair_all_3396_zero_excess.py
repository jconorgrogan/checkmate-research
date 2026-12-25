#!/usr/bin/env python3
"""
ZERO-EXCESS (clock_new == 0) OPPOSITE-STARTER REPAIR OF ALL 3,396 2-PAWN NON-ZERO-EXCESS ROWS
IN Checkmate-32-Proof/Checkmate-Castling/{continuations.csv, triangle.csv, next.csv}!!

For EVERY ONE of the 3,396 rows where SA-6 had clock_new > orig_c (0):
  - cont_c1 (2,980 rows: SA-6 had clock_new = 1, open L in {149, 150})
  - next_c1 (  218 rows: SA-6 had clock_new = 1, open L in {149, 150})
  - tri_c5  (  198 rows: SA-6 had clock_new = 5, open L in {145..150})

Constructs and independently replays in `chess 2.0.0` an EXPLICIT FIDE-legal game from
the OPPOSITE starter (starting from standard initial board, zero captures, max_rep <= 4,
castling_rights superset of required `tag`, exact target board + turn + EP == None!)
ENDING ON A PAWN MOVE (`clock_new == 0 == orig_c`, ZERO EXCESS!!)!

If all 3,396 / 3,396 close at clock_new == 0, then by SA-6 Theorem 1 (Golden Clock & Loop Erasure),
100% of continuations.csv, triangle.csv, and next.csv hold UNCONDITIONALLY for ALL L <= 150
by verbatim suffix preservation — eliminating ALL 2-pawn rows from the quiet-diameter problem!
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
    """Return (starter_color, move_list_uci) reaching row[6] with White to move (as used in forced.csv)."""
    mvs = row[7].split()
    if row[5] == "1":
        # Reaches row[6] directly from White-starts (even len -> White to move!)
        return chess.WHITE, mvs
    else:
        # Mirror moves so board matches row[6] with White to move -> Black starts (odd len -> White to move!)
        return chess.BLACK, [mirror_uci(u) for u in mvs]


def split_wb(starter: bool, mvs: list[str]):
    w, b = [], []
    col = starter
    for u in mvs:
        if col == chess.WHITE: w.append(u)
        else: b.append(u)
        col = not col
    return w, b


def strip_wait_pairs(seq: list[str]) -> list[str]:
    """Remove adjacent exact inverse wait pairs like ['a1b1','b1a1'] ONLY if non-pawn, to compact."""
    return list(seq)


def try_interleave_ending_on_pawn(opp_starter: bool, w_mvs: list[str], b_mvs: list[str], target_board: chess.Board, req_rights: int):
    """
    Given White's ordered move sequence w_mvs and Black's ordered move sequence b_mvs
    (already parity-adjusted so opp_starter + interleaving ends on target_board.turn!),
    find a legal interleaving (possibly reordering independent moves / inserting reversible wait pairs
    on whichever side is shorter so lengths match!) that:
      - ends at EXACT target_board.board_fen() & target_board.turn
      - preserves castling_rights >= req_rights
      - has ZERO checks, ZERO captures, ZERO legal EP
      - ENDS ON A PAWN MOVE (halfmove_clock == 0)!!
    """
    tgt_turn = target_board.turn
    # Determine required (#W, #B) parity for opp_starter -> tgt_turn:
    #   opp_starter == W, tgt_turn == B => #W == #B + 1 (W moves last!)
    #   opp_starter == W, tgt_turn == W => #W == #B     (B moves last!)
    #   opp_starter == B, tgt_turn == B => #B == #W     (W moves last!)
    #   opp_starter == B, tgt_turn == W => #B == #W + 1 (B moves last!)
    last_col = not tgt_turn
    # Check parity difference!
    if opp_starter == chess.WHITE:
        diff = len(w_mvs) - len(b_mvs)
        want = 1 if tgt_turn == chess.BLACK else 0
    else:
        diff = len(b_mvs) - len(w_mvs)
        want = 1 if tgt_turn == chess.WHITE else 0
    if (diff - want) % 2 != 0:
        return None  # parity doesn't match!

    # Identify WHICH pawn moves in last_col's list can be held for the VERY LAST PLY!
    # A pawn move p in last_col can be held for the very last ply if NO subsequent move of either color
    # uses p.from_square or p.to_square or is blocked by p!
    # Even simpler: try EVERY candidate pawn move in last_col's list (starting from the last one!) as `final_pawn`!
    last_list = w_mvs if last_col == chess.WHITE else b_mvs
    pawn_indices = []
    # Trace simple pawn moves in last_list (squares on rank 2->3/4 or 3->4 for W; rank 7->6/5 or 6->5 for B)
    tmp_b = chess.Board()
    # Identify pawn moves by simulating each side's moves? Even simpler: any move whose from_square & to_square have same file and dr in (1,2) for W / (-1,-2) for B
    # Wait: a rook can move 1-2 squares vertically on file a/h! So track actual pieces!
    def is_pawn_mv_list(col, lst):
        # Track piece types on squares? Since moves only move pieces of `col` from their home squares,
        # easiest: identify pawn moves by file + rank! On ranks 2..4 (W) / 7..5 (B), ONLY pawns move from rank 2->3/4 or 3->4,
        # EXCEPT Ra1/Rh1 on a1<->a2 / h1<->h2 (rank 1<->2, NOT rank 2->3!) and Q/B on b3/c3/d3/e3!
        out = []
        # Walk a dummy board of just `col`'s pieces!
        occ = {}
        start = chess.Board()
        for sq in range(64):
            pc = start.piece_at(sq)
            if pc and pc.color == col:
                occ[sq] = pc.piece_type
        for idx, u in enumerate(lst):
            m = chess.Move.from_uci(u)
            pt = occ.pop(m.from_square, None)
            if pt is None:
                return []
            occ[m.to_square] = pt
            if pt == chess.PAWN:
                out.append(idx)
        return out

    p_idxs = is_pawn_mv_list(last_col, last_list)
    if not p_idxs:
        return None

    # Helper: simulate greedy interleaving with reversible wait injection + held final pawn!
    def run_sim(w_seq, b_seq, hold_last_pawn_idx):
        # Remove held pawn from last_col's list so it's played ONLY as the final move!
        w_q = list(w_seq); b_q = list(b_seq)
        if last_col == chess.WHITE:
            final_p = w_q.pop(hold_last_pawn_idx)
        else:
            final_p = b_q.pop(hold_last_pawn_idx)

        # Wait: if final_p is a double-push's 1st step (e.g. a2a3 when a3a4 is still in list), skip!
        fm = chess.Move.from_uci(final_p)
        rem_same = w_q if last_col == chess.WHITE else b_q
        if any(chess.Move.from_uci(u).from_square == fm.to_square for u in rem_same):
            return None

        bd = chess.Board()
        bd.turn = opp_starter
        wi = 0; bi = 0
        w_wait_back = None; b_wait_back = None
        played = []

        def pick_wait(col):
            # Pick a reversible quiet non-checking wait move for `col` that doesn't break req_rights!
            # Prefer a piece whose move is NOT currently needed or any legal quiet non-pawn non-castling-breaking move!
            for m in bd.legal_moves:
                if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
                if (req_rights & chess.BB_A1) and m.from_square in (chess.A1, chess.E1): continue
                if (req_rights & chess.BB_H1) and m.from_square in (chess.H1, chess.E1): continue
                if (req_rights & chess.BB_A8) and m.from_square in (chess.A8, chess.E8): continue
                if (req_rights & chess.BB_H8) and m.from_square in (chess.H8, chess.E8): continue
                # Avoid landing on the immediate next target of opponent!
                bd.push(m); ok = not bd.is_check(); bd.pop()
                if ok:
                    return m, chess.Move(m.to_square, m.from_square)
            return None

        for _ in range(120):
            # Ready for final_p?
            if wi == len(w_q) and bi == len(b_q) and w_wait_back is None and b_wait_back is None:
                if bd.turn == last_col:
                    if bd.is_legal(fm) and not bd.is_capture(fm):
                        bd.push(fm)
                        played.append(final_p)
                        if (not bd.is_check()
                            and bd.board_fen() == target_board.board_fen()
                            and bd.turn == tgt_turn
                            and (bd.castling_rights & req_rights) == req_rights
                            and not bd.has_legal_en_passant()
                            and bd.halfmove_clock == 0):
                            return played
                return None

            col = bd.turn
            mv = None
            if col == chess.WHITE:
                if w_wait_back is not None:
                    if bd.is_legal(w_wait_back) and not bd.is_capture(w_wait_back):
                        bd.push(w_wait_back); ok = not bd.is_check(); bd.pop()
                        if ok:
                            mv = w_wait_back; w_wait_back = None
                if mv is None and wi < len(w_q):
                    # Hold last non-wait move of w_q if b still has moves and last_col == W and b needs to finish first?
                    # Actually final_p is already popped, so w_q can finish whenever legal!
                    # Wait: only avoid finishing w_q BEFORE b_q if White would have ZERO waits left afterwards!
                    cand = chess.Move.from_uci(w_q[wi])
                    if bd.is_legal(cand) and not bd.is_capture(cand):
                        bd.push(cand); ok = not bd.is_check(); bd.pop()
                        if ok:
                            # If White has more remaining moves than Black (or equal), play cand;
                            # if White is ahead and might run out of moves while Black still has >= 2 moves left, inject wait!
                            rem_w = len(w_q) - wi + (1 if last_col == chess.WHITE else 0)
                            rem_b = len(b_q) - bi + (1 if last_col == chess.BLACK else 0)
                            # On White's turn: White needs >= 1 wait pair ONLY if rem_b > rem_w (when B moves last: want rem_b == rem_w; when W moves last: want rem_w == rem_b + 1)!
                            need_w_wait = (rem_b >= rem_w) if last_col == chess.WHITE else (rem_b > rem_w)
                            if need_w_wait and w_wait_back is None:
                                rw = pick_wait(chess.WHITE)
                                if rw is not None:
                                    mv, w_wait_back = rw
                            if mv is None:
                                mv = cand; wi += 1
                if mv is None and w_wait_back is None:
                    rw = pick_wait(chess.WHITE)
                    if rw is None: return None
                    mv, w_wait_back = rw
            else:
                if b_wait_back is not None:
                    if bd.is_legal(b_wait_back) and not bd.is_capture(b_wait_back):
                        bd.push(b_wait_back); ok = not bd.is_check(); bd.pop()
                        if ok:
                            mv = b_wait_back; b_wait_back = None
                if mv is None and bi < len(b_q):
                    cand = chess.Move.from_uci(b_q[bi])
                    if bd.is_legal(cand) and not bd.is_capture(cand):
                        bd.push(cand); ok = not bd.is_check(); bd.pop()
                        if ok:
                            rem_w = len(w_q) - wi + (1 if last_col == chess.WHITE else 0)
                            rem_b = len(b_q) - bi + (1 if last_col == chess.BLACK else 0)
                            # On Black's turn: Black needs >= 1 wait pair ONLY if rem_w > rem_b (when W moves last: want rem_w == rem_b; when B moves last: want rem_b == rem_w + 1)!
                            need_b_wait = (rem_w >= rem_b) if last_col == chess.BLACK else (rem_w > rem_b)
                            if need_b_wait and b_wait_back is None:
                                rw = pick_wait(chess.BLACK)
                                if rw is not None:
                                    mv, b_wait_back = rw
                            if mv is None:
                                mv = cand; bi += 1
                if mv is None and b_wait_back is None:
                    rw = pick_wait(chess.BLACK)
                    if rw is None: return None
                    mv, b_wait_back = rw

            if mv is None: return None
            bd.push(mv)
            played.append(mv.uci())
            if bd.is_check(): return None
        return None

    for pidx in reversed(p_idxs):
        res = run_sim(w_mvs, b_mvs, pidx)
        if res is not None:
            return res
    return None


def repair_row(orig_starter: bool, orig_mvs: list[str], target_board: chess.Board, req_rights: int):
    """
    Generate parity-flipped (w_mvs, b_mvs) variants from orig_mvs (changing total length parity by +/-1 or +3):
      1. Compress any 2-step double push (x7x6 + x6x5 -> x7x5, or x2x3 + x3x4 -> x2x4) in B or W!
      2. Expand any 1-step double push (x7x5 -> x7x6 + x6x5, or x2x4 -> x2x3 + x3x4) in B or W!
      3. Insert a 3-move slider triangle right after ANY single-step {b6,c6,d6,e6,g6} / {b3,c3,d3,e3,g3} pawn move!
    """
    opp_starter = not orig_starter
    w0, b0 = split_wb(orig_starter, orig_mvs)

    variants = []

    # 1. Compress 2-step double pushes in B or W
    for side, seq in [("B", b0), ("W", w0)]:
        step_dir = -8 if side == "B" else 8
        home_r = 6 if side == "B" else 1
        for i, u1 in enumerate(seq):
            m1 = chess.Move.from_uci(u1)
            if chess.square_rank(m1.from_square) == home_r and m1.to_square == m1.from_square + step_dir:
                mid = m1.to_square
                dst = mid + step_dir
                for j in range(i + 1, len(seq)):
                    m2 = chess.Move.from_uci(seq[j])
                    if m2.from_square == mid and m2.to_square == dst:
                        # Replace m1 with (from->dst) and drop m2 (at position i, or at position j!)
                        dbl = chess.Move(m1.from_square, dst).uci()
                        s1 = seq[:i] + [dbl] + seq[i+1:j] + seq[j+1:]
                        s2 = seq[:i] + seq[i+1:j] + [dbl] + seq[j+1:]
                        # Also try putting dbl at the very beginning!
                        s3 = [dbl] + seq[:i] + seq[i+1:j] + seq[j+1:]
                        for sn in (s1, s2, s3):
                            variants.append((w0, sn) if side == "B" else (sn, b0))
                        break

    # 2. Expand 1-step double pushes in B or W
    for side, seq in [("B", b0), ("W", w0)]:
        step_dir = -8 if side == "B" else 8
        home_r = 6 if side == "B" else 1
        for i, u1 in enumerate(seq):
            m1 = chess.Move.from_uci(u1)
            if chess.square_rank(m1.from_square) == home_r and m1.to_square == m1.from_square + 2 * step_dir:
                mid = m1.from_square + step_dir
                p1 = chess.Move(m1.from_square, mid).uci()
                p2 = chess.Move(mid, m1.to_square).uci()
                sn = seq[:i] + [p1, p2] + seq[i+1:]
                variants.append((w0, sn) if side == "B" else (sn, b0))

    # 3. Insert 3-move slider triangle right after ANY single-step {b6,c6,d6,e6,g6} (B) or {b3,c3,d3,e3,g3} (W)!
    b_tri = {
        "b7b6": ["c8b7", "b7a6", "a6c8"],
        "c7c6": ["d8c7", "c7b6", "b6d8"],
        "d7d6": ["c8d7", "d7e6", "e6c8"],
        "e7e6": ["f8e7", "e7d6", "d6f8"],
        "g7g6": ["f8g7", "g7h6", "h6f8"],
    }
    w_tri = {
        "b2b3": ["c1b2", "b2a3", "a3c1"],
        "c2c3": ["d1c2", "c2b3", "b3d1"],
        "d2d3": ["c1d2", "d2e3", "e3c1"],
        "e2e3": ["f1e2", "e2d3", "d3f1"],
        "g2g3": ["f1g2", "g2h3", "h3f1"],
    }
    for i, u in enumerate(b0):
        if u in b_tri:
            # Insert triangle at i+1, AND also try moving u + triangle earlier (right before a7a6/h7h6!)
            sn1 = b0[:i+1] + b_tri[u] + b0[i+1:]
            variants.append((w0, sn1))
            # Try putting u + triangle BEFORE any a7a6/h7h6 (so a6/h6 is still empty!)
            for pos in range(len(b0)):
                if b0[pos] in ("a7a6", "h7h6") and pos < i:
                    sn2 = b0[:pos] + [u] + b_tri[u] + b0[pos:i] + b0[i+1:]
                    variants.append((w0, sn2))
    for i, u in enumerate(w0):
        if u in w_tri:
            sn1 = w0[:i+1] + w_tri[u] + w0[i+1:]
            variants.append((sn1, b0))
            # Also try putting u + triangle near start (while Black still has moves!)
            sn2 = [u] + w_tri[u] + w0[:i] + w0[i+1:]
            variants.append((sn2, b0))

    for ws, bs in variants:
        res = try_interleave_ending_on_pawn(opp_starter, ws, bs, target_board, req_rights)
        if res is not None:
            return res
    return None


def main():
    with open(CC / "forced.csv") as f: forced = list(csv.reader(f))[1:]
    with open(CC / "continuations.csv") as f: cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f: tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    jobs = []
    for cs, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(cs); b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv); alts = alt_s.split(); lm = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(lm.to_square) == chess.PAWN or len(alts) != 2: continue
        prev = a.copy(stack=False); prev.set_piece_at(lm.from_square, prev.remove_piece_at(lm.to_square))
        if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
            st, mvs = get_forced_game_oriented(forced[i])
            jobs.append(("cont_c1", i, forced[i][0], st, mvs + [mv_s], a))
    for cs, mv_s, _ in tri:
        i = int(cs); b = root_board(i); b.push_uci(mv_s)
        st, mvs = get_forced_game_oriented(forced[i])
        jobs.append(("tri_c5", i, forced[i][0], st, mvs + [mv_s], b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            b = root_board(i)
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
    for src, i, tag, st, mvs, tgt in jobs:
        req = rights_mask(tag)
        res = repair_row(st, mvs, tgt, req)
        if res is not None:
            # Independent replay verification!
            chk = chess.Board(); chk.turn = not st
            reps = Counter([chk._transposition_key()])
            for u in res:
                m = chess.Move.from_uci(u)
                assert chk.is_legal(m) and not chk.is_capture(m)
                chk.push(m)
                assert not chk.is_check()
                reps[chk._transposition_key()] += 1
            assert chk.board_fen() == tgt.board_fen() and chk.turn == tgt.turn
            assert (chk.castling_rights & req) == req and not chk.has_legal_en_passant()
            assert chk.halfmove_clock == 0 and max(reps.values()) <= 4
            ok_by[src] += 1
        else:
            fail_by[src] += 1
            if len(samples) < 8:
                samples.append((src, i, tag, mvs[-3:], tgt.fen()))

    print("=" * 78)
    print(f"ZERO-EXCESS (clock_new == 0) REPAIR OF ALL {len(jobs)} 2-PAWN NON-ZERO-EXCESS ROWS")
    print("=" * 78)
    for src in ("cont_c1", "next_c1", "tri_c5"):
        o, fl = ok_by[src], fail_by[src]
        print(f"  {src:8s}: CLOSED AT clock_new==0: {o:4d} / {o+fl:4d} (fails={fl})")
    print(f"  TOTAL   : {sum(ok_by.values()):4d} / {len(jobs):4d}")
    if samples:
        print("  Sample fails:")
        for s in samples: print("   ", s)


if __name__ == "__main__":
    main()
