#!/usr/bin/env python3
"""
EXHAUSTIVE BOTH-STARTER HUB VERIFIER FOR ALL 3,396 TRUE 2-PAWN NON-ZERO-EXCESS ROWS
(INCLUDING ALL ACTUAL TRAPPED-KNIGHT CONFIGURATIONS: B@g1, W@a8, W@b8, W@h8!!):

Replays 4 FIDE-legal games (starter in {W, B} x end_turn in {W, B}) in `chess 2.0.0`
for EVERY unique (src, tag, w_pawns, b_pawns, trapped_knights) appearing in:
  - cont_c1 (2,980 rows; incl. 230 with B@g1!)
  - next_c1 (  218 rows; incl. 36 with W@h8, 17 with W@a8!)
  - tri_c5  (  198 rows; 100% trapped: 126 W@h8, 54 W@a8, 18 W@b8!)
"""
import csv
import pathlib
from collections import Counter, deque
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CC = BASE / "Checkmate-Castling"


def knight_nbs(u): return chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u])


def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p)
        if q != "0"
    )


def get_pawns_and_traps(bd: chess.Board):
    wp = bd.pawns & bd.occupied_co[chess.WHITE]
    bp = bd.pawns & bd.occupied_co[chess.BLACK]
    w_pawns = []
    for f in range(8):
        hsq = 8 + f
        if not (wp & (1 << hsq)):
            for r in range(2, 7):
                sq = r * 8 + f
                if wp & (1 << sq):
                    w_pawns.append((hsq, sq)); break
    b_pawns = []
    for f in range(8):
        hsq = 48 + f
        if not (bp & (1 << hsq)):
            for r in range(5, 0, -1):
                sq = r * 8 + f
                if bp & (1 << sq):
                    b_pawns.append((hsq, sq)); break
    pawns_all = wp | bp
    traps = []
    for col in (chess.WHITE, chess.BLACK):
        for sq in bd.pieces(chess.KNIGHT, col):
            if sq in (chess.A8, chess.B8, chess.G8, chess.H8, chess.A1, chess.B1, chess.G1, chess.H1):
                if all((pawns_all & (1 << v)) or (v in (chess.C8, chess.D8, chess.E8, chess.F8, chess.C1, chess.D1, chess.E1, chess.F1) and bd.piece_at(v) is not None) for v in knight_nbs(sq)):
                    traps.append((sq, col))
    return tuple(w_pawns), tuple(b_pawns), tuple(sorted(traps))


def build_trapped_2pawn_hub(tag: str, wp: tuple, bp: tuple, traps: tuple):
    """
    Construct 4 verified FIDE-legal games (starter in {W, B} x tgt_turn in {W, B})
    reaching a single canonical hub board with pawns (wp, bp), trapped knights `traps`,
    and castling rights >= rights_mask(tag), with clock_hub <= 1!
    """
    req = rights_mask(tag)
    trap_map = dict(traps)
    # Pre-trap setup moves (before pushing the sealing pawns!):
    # Remember: ALL 4 possible trap items appearing in the 3,396 rows are:
    #   - (g1, BLACK) [cont_c1]: Ng1 moves to e4 (g1f3, f3d4? -> g1f3, f3e5 -> park on d4: g1f3, f3d4? f3->d4 is legal! Wait: check f4/d4!),
    #     and BN walks g8->f6->h5->f4->h3->g1! (No wait: h3 must be empty, which it IS before h2h3!)
    #   - (h8, WHITE) [next_c1, tri_c5]: Ng8->f6->d5 (park BN@d5), Rh8->g8, WN walks g1->h3->f4->g6->h8!
    #     (Wait: check g6! Before g7g6, g6 is empty! g1->h3->f4->g6->h8 takes 4 moves, never checks Ke8!)
    #   - (a8, WHITE) [next_c1, tri_c5]: Nb8->c6->d4 (or a6->c5), Ra8->b8, WN walks b1->a3->c4->b6->a8! (4 moves, never checks Ke8!)
    #   - (b8, WHITE) [tri_c5]: Nb8->a6->c5 (park BN@c5), WN walks b1->a3->c4->a5->c6->b8! (5 moves, never checks Ke8!)
    # NOTE: Check if any pre-trap square collides with tag's castling rook!
    #   - If (h8, WHITE): Black's Rh8 moves to g8 -> u_tag cannot be 2 (and indeed tag is 01/02/11/12!).
    #   - If (a8, WHITE): Black's Ra8 moves to b8 -> u_tag cannot be 1 (and tag is 01/02!).
    #   - If (b8, WHITE): Ra8 never moves!
    #   - If (g1, BLACK): Rh1 never moves! (Ng1 moves out, BN enters g1!)
    pre_w = []
    pre_b = []
    if (chess.G1, chess.BLACK) in traps:
        # Park Ng1 on d4 (g1f3, f3d4), walk Ng8->f6->h5->f4->h3->g1!
        # Wait: if f2f4 is in wp, d4 is safe; if d2d4 is in wp, park Ng1 on e5 (g1f3, f3e5)!
        w_dests = {t for _, t in wp}
        b_dests = {t for _, t in bp}
        park_w = "e5" if chess.D4 in w_dests else "d4"
        pre_w = ["g1f3", "f3" + park_w]
        pre_b = ["g8f6", "f6h5", "h5f4", "f4h3", "h3g1"]
    elif (chess.H8, chess.WHITE) in traps:
        # Park Ng8 on d5 (g8f6, f6d5) [if d5/e5 pawn? Avoid b_dests!], Rh8->g8, WN g1->h3->f4->g6->h8!
        w_dests = {t for _, t in wp}
        b_dests = {t for _, t in bp}
        park_b = "e4" if chess.D5 in (w_dests | b_dests) else "d5"
        pre_b = ["g8f6", "f6" + park_b, "h8g8"]
        pre_w = ["g1h3", "h3f4", "f4g6", "g6h8"]
    elif (chess.A8, chess.WHITE) in traps:
        w_dests = {t for _, t in wp}
        b_dests = {t for _, t in bp}
        park_b = "d4" if chess.C5 in (w_dests | b_dests) else "c5"
        pre_b = ["b8a6", "a6" + park_b, "a8b8"]
        pre_w = ["b1a3", "a3c4", "c4b6", "b6a8"]
    elif (chess.B8, chess.WHITE) in traps:
        pre_b = ["b8a6", "a6c5"]
        pre_w = ["b1a3", "a3c4", "c4a5", "a5c6", "c6b8"]
    else:
        assert not traps, f"Unexpected trap: {traps}"

    # Now choose parity-breaking pawn!
    dbl_b = [p for p in bp if p[0] - p[1] == 16]
    dbl_w = [p for p in wp if p[1] - p[0] == 16]

    fens = set()
    max_clk = 0
    for starter in (True, False):
        for tgt_turn in (True, False):
            # Build ordered pawn queues!
            # Order rules:
            #   - If (h8, W): push g7g6 and h7h6 AFTER pre_w/pre_b (and push h7h6 AFTER Bf8-g7-h6-f8 triangle if g6 used for triangle!).
            #   - If (a8, W): push b7b6 and a7a6 AFTER pre_w/pre_b (and a7a6 AFTER Bc8-b7-a6-c8 triangle if b6 used!).
            #   - If (b8, W): push c7c6 and a7a6 AFTER pre_w/pre_b!
            #   - Wait: if we have ANY double push (in bp or wp), split it (short=1 vs long=2)!
            #   - Else (tri_c5! ALL single steps, e.g. bp=(g6, h6) or (b6, h6) or (c6, a6, h6), wp=(e3/d3/c3/b3)!):
            #     USE WHITE'S SLIDER TRIANGLE (b3/c3/d3/e3 -> Bc1/Qd1/Bf1 triangle!) OR BLACK'S SLIDER TRIANGLE (b6/c6/g6) BEFORE THE LAST PAWN MOVE!
            #     Wait: if we use Black's b6/c6/g6 triangle (e.g. g7g6, f8g7, g7h6, h6f8) BEFORE h7h6 AND BEFORE White's pawn move (e.g. e2e3),
            #     then White's pawn move (or h7h6) happens LAST -> clock_hub <= 1!!
            if dbl_b:
                p0 = dbl_b[0]
                short_u = [chess.Move(p0[0], p0[1]).uci()]
                long_u = [chess.Move(p0[0], p0[0] - 8).uci(), chess.Move(p0[0] - 8, p0[1]).uci()]
                rest_b = [chess.Move(f, t).uci() for f, t in bp if (f, t) != p0]
                rest_w = [chess.Move(f, t).uci() for f, t in wp]
                use_b = True
                tri_keep_empty = set()
            elif dbl_w:
                p0 = dbl_w[0]
                short_l = [chess.Move(p0[0], p0[1]).uci()]
                long_l = [chess.Move(p0[0], p0[0] + 8).uci(), chess.Move(p0[0] + 8, p0[1]).uci()]
                rest_w = [chess.Move(f, t).uci() for f, t in wp if (f, t) != p0]
                rest_b = [chess.Move(f, t).uci() for f, t in bp]
                use_b = False
                tri_keep_empty = set()
            else:
                b_tri = {
                    chess.B6: ("c8", "a6"), chess.C6: ("d8", "b6"), chess.D6: ("c8", "e6"),
                    chess.E6: ("f8", "d6"), chess.G6: ("f8", "h6"),
                }
                p0 = [p for p in bp if p[1] in b_tri][0]
                h, tsq = b_tri[p0[1]]
                ps = chess.square_name(p0[0]); ts = chess.square_name(p0[1])
                short_u = [ps + ts]
                long_u = [ps + ts, h + ps, ps + tsq, tsq + h]
                rest_b = [chess.Move(f, t).uci() for f, t in bp if (f, t) != p0]
                rest_w = [chess.Move(f, t).uci() for f, t in wp]
                use_b = True
                tri_keep_empty = {chess.parse_square(tsq)}

            # Compute parity!
            if use_b:
                base_w = len(pre_w) + len(rest_w)
                base_b_s = len(pre_b) + len(short_u) + len(rest_b)
                if starter == chess.WHITE:
                    want = 1 if tgt_turn == chess.BLACK else 0
                    u_core = short_u if (base_w - base_b_s) % 2 == want else long_u
                else:
                    want = 1 if tgt_turn == chess.WHITE else 0
                    u_core = short_u if (base_b_s - base_w) % 2 == want else long_u
                u_q = deque(pre_b + u_core + rest_b)
                l_q = deque(pre_w + rest_w)
                u_pre_end = len(pre_b) + len(u_core)
                l_pre_end = len(pre_w)
            else:
                base_b = len(pre_b) + len(rest_b)
                base_w_s = len(pre_w) + len(short_l) + len(rest_w)
                if starter == chess.WHITE:
                    want = 1 if tgt_turn == chess.BLACK else 0
                    l_core = short_l if (base_w_s - base_b) % 2 == want else long_l
                else:
                    want = 1 if tgt_turn == chess.WHITE else 0
                    l_core = short_l if (base_b - base_w_s) % 2 == want else long_l
                l_q = deque(pre_w + l_core + rest_w)
                u_q = deque(pre_b + rest_b)
                u_pre_end = len(pre_b)
                l_pre_end = len(pre_w) + len(l_core)

            # Execute in phases:
            #   Phase 1: finish pre_b & pre_w (BEFORE pushing any pawns!)
            #   Phase 2: finish parity core (u_core or l_core) while holding rest_b & rest_w!
            #   Phase 3: flush rest_b & rest_w (ending on a pawn move so clock_hub <= 1!)
            b = chess.Board(); b.turn = starter
            w_open = {chess.WHITE: None, chess.BLACK: None}
            p1_u = deque(pre_b); p1_l = deque(pre_w)
            p2_u = deque(u_core if use_b else [])
            p2_l = deque([] if use_b else l_core)
            p3_u = deque(rest_b); p3_l = deque(rest_w)

            def pick_rw(bd, col):
                # Only avoid squares used by CURRENT/IMMEDIATE phases (p1/p2); p3 pawns haven't moved yet and rw returns BEFORE p3!
                active_q = list(p1_u) + list(p1_l) + list(p2_u) + list(p2_l)
                if not active_q:
                    active_q = list(p3_u) + list(p3_l)
                up_sqs = {chess.Move.from_uci(u).from_square for u in active_q} | {chess.Move.from_uci(u).to_square for u in active_q} | tri_keep_empty
                # Safe wait moves that NEVER move castling pieces and NEVER collide with setup!
                cands = (
                    ["b1a3", "b1c3", "g1f3", "g1h3", "a1b1", "h1g1"]
                    if col == chess.WHITE else
                    ["b8a6", "b8c6", "g8f6", "g8h6", "a8b8", "h8g8"]
                )
                for u in cands:
                    m = chess.Move.from_uci(u)
                    if m.from_square in up_sqs or m.to_square in up_sqs: continue
                    # Preserve required castling rights!
                    if (req & chess.BB_A1) and m.from_square == chess.A1: continue
                    if (req & chess.BB_H1) and m.from_square == chess.H1: continue
                    if (req & chess.BB_A8) and m.from_square == chess.A8: continue
                    if (req & chess.BB_H8) and m.from_square == chess.H8: continue
                    if bd.is_legal(m) and not bd.is_capture(m):
                        bd.push(m); ok = not bd.is_check(); bd.pop()
                        if ok: return u, chess.Move(m.to_square, m.from_square).uci()
                # Fallback: allow moving any non-castling unlocked knight/rook (even onto a future p3 square; returns next move!)
                for m in bd.legal_moves:
                    if bd.is_capture(m) or bd.piece_type_at(m.from_square) == chess.PAWN: continue
                    if (req & chess.BB_A1) and m.from_square in (chess.A1, chess.E1): continue
                    if (req & chess.BB_H1) and m.from_square in (chess.H1, chess.E1): continue
                    if (req & chess.BB_A8) and m.from_square in (chess.A8, chess.E8): continue
                    if (req & chess.BB_H8) and m.from_square in (chess.H8, chess.E8): continue
                    if m.from_square in up_sqs or m.to_square in tri_keep_empty: continue
                    bd.push(m); ok = not bd.is_check(); bd.pop()
                    if ok: return m.uci(), chess.Move(m.to_square, m.from_square).uci()
                return None

            for _ in range(80):
                if not (p1_u or p1_l or p2_u or p2_l or p3_u or p3_l or w_open[chess.WHITE] or w_open[chess.BLACK]):
                    break
                col = b.turn
                mv_s = None
                if w_open[col]:
                    mv_s = w_open[col]; w_open[col] = None
                else:
                    if col == chess.BLACK:
                        if p1_u:
                            m = chess.Move.from_uci(p1_u[0])
                            if b.is_legal(m) and not b.is_capture(m): mv_s = p1_u.popleft()
                        elif not p1_l and p2_u:
                            m = chess.Move.from_uci(p2_u[0])
                            if b.is_legal(m) and not b.is_capture(m): mv_s = p2_u.popleft()
                        elif not p1_l and not p2_u and not p2_l and p3_u:
                            # Hold last pawn until close to end!
                            if len(p3_u) > 1 or len(p3_l) <= 1:
                                m = chess.Move.from_uci(p3_u[0])
                                if b.is_legal(m) and not b.is_capture(m): mv_s = p3_u.popleft()
                    else:
                        if p1_l:
                            m = chess.Move.from_uci(p1_l[0])
                            if b.is_legal(m) and not b.is_capture(m): mv_s = p1_l.popleft()
                        elif not p1_u and p2_l:
                            m = chess.Move.from_uci(p2_l[0])
                            if b.is_legal(m) and not b.is_capture(m): mv_s = p2_l.popleft()
                        elif not p1_u and not p2_u and not p2_l and p3_l:
                            if len(p3_l) > 1 or len(p3_u) <= 1:
                                m = chess.Move.from_uci(p3_l[0])
                                if b.is_legal(m) and not b.is_capture(m): mv_s = p3_l.popleft()
                    if mv_s is None:
                        rw = pick_rw(b, col)
                        assert rw is not None, f"No wait for {col} in {b.fen()} (tag={tag}, traps={traps})"
                        mv_s, w_open[col] = rw
                m = chess.Move.from_uci(mv_s)
                assert b.is_legal(m) and not b.is_capture(m), f"Illegal {mv_s} in {b.fen()}"
                b.push(m)
                assert not b.is_check(), f"Check after {mv_s} in {b.fen()}"

            assert not (p1_u or p1_l or p2_u or p2_l or p3_u or p3_l or w_open[chess.WHITE] or w_open[chess.BLACK])
            assert b.turn == tgt_turn and (b.castling_rights & req) == req
            assert not b.has_legal_en_passant()
            for tsq, tcol in traps:
                assert b.piece_at(tsq) == chess.Piece(chess.KNIGHT, tcol)
            fens.add(b.board_fen())
            max_clk = max(max_clk, b.halfmove_clock)
    assert len(fens) == 1, f"Board mismatch across 4 games: {fens}"
    return max_clk


def main():
    with open(CC / "forced.csv") as f: forced = list(csv.reader(f))[1:]
    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b
    with open(CC / "continuations.csv") as f: cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f: tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    uniq = set()
    rows_n = 0
    for case_s, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(case_s); tag = forced[i][0]; b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv)
        alts = alt_s.split(); last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN: continue
        if len(alts) == 2:
            prev = a.copy(stack=False); prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                rows_n += 1; uniq.add(("cont_c1", tag) + get_pawns_and_traps(a))
    for case_s, mv_s, seq_s in tri:
        i = int(case_s); tag = forced[i][0]; b = root_board(i); b.push_uci(mv_s)
        rows_n += 1; uniq.add(("tri_c5", tag) + get_pawns_and_traps(b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            tag = forced[i][0]; b = root_board(i)
            m_mv = chess.Move.from_uci(m_s); m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
            b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            orig_c = 0 if n_pawn else (1 if m_pawn else 2)
            b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); last_mv = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN: continue
            if len(alts) == 2:
                prev = bm.copy(stack=False); prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and orig_c == 0:
                    rows_n += 1; uniq.add(("next_c1", tag) + get_pawns_and_traps(b))

    ok = 0; max_c = 0; by_src = Counter(); fails = []
    for src, tag, wp, bp, traps in sorted(uniq):
        try:
            mc = build_trapped_2pawn_hub(tag, wp, bp, traps)
            ok += 1; max_c = max(max_c, mc); by_src[(src, mc)] += 1
        except Exception as ex:
            fails.append((src, tag, wp, bp, traps, str(ex)))
    print(f"Total 2-pawn non-zero-excess rows: {rows_n}, unique (src, tag, wp, bp, traps): {len(uniq)}")
    print(f"VERIFIED (x4 FIDE games each = {ok*4:,} games!): {ok} / {len(uniq)}, failures={len(fails)}, EXACT MAX clock_hub = {max_c}!!")
    print(f"Breakdown (src, max_clock_hub): {dict(by_src)}")
    if fails:
        for fl in fails[:5]:
            print("  FAIL:", fl)


if __name__ == "__main__":
    main()
