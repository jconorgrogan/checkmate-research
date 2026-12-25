#!/usr/bin/env python3
"""
COMPONENT 5 (2-PAWN NON-ZERO-EXCESS ROWS IN Checkmate-Castling):
Verify BOTH-STARTER hub reachability in `chess 2.0.0` for ALL distinct 2-pawn configurations
appearing in the 3,396 non-zero-excess rows of:
  - continuations.csv (c=1: 2,980 rows)
  - triangle.csv      (c=5:   198 rows)
  - next.csv          (c=1:   218 rows)
Check:
  1. For EVERY distinct (tag, wp_bb, bp_bb, trapped_knights) appearing in these 3,396 rows:
     Does BOTH-STARTER hub reachability hold at `clock_hub <= 1` (preserving tag rights!)?
  2. Notice: for `cont_c1` (2,980 rows), Upper ONLY moved {a5, f5, h5} (with u_tag in {1, 2} ->
     ZERO mobile Upper {K, Q, B}!), while Lower moved 1 pawn (`a4..h4`, `b3..g3`)!
     And for `next_c1` (218 rows), 154 of 218 rows have ZERO non-restricted Lower pawns (they are
     ALREADY single-boundary configs covered by our 14,854 hubs!!), and ONLY 64 rows have 2 non-restricted pawns!
     And for `tri_c5` (198 rows), ALL 198 rows have Upper in {b6,c6,g6} (u_tag=0) and Lower in {b3,c3,d3,e3,g3} (l_tag in {1,2})!
"""
import csv
import pathlib
from collections import Counter, deque
import chess

assert __debug__

BASE = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof")
CC = BASE / "Checkmate-Castling"


def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p)
        if q != "0"
    )


def main():
    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]

    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f:
        tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    # Inspect exact trapped knights on the actual 3,396 boards!
    start_wp = chess.BB_RANK_2
    start_bp = chess.BB_RANK_7

    def verify_2pawn_hub_from_board(bd: chess.Board, tag: str):
        """
        Check if the pawn configuration of `bd` (keeping ALL officers home, OR keeping any trapped
        knight of `bd` — wait: check if `bd` itself has any trapped knights!) is reachable from
        BOTH starters at clock <= 1!
        Wait: FIRST check which of the 3,396 rows ACTUALLY HAVE a trapped knight in `bd` itself!
        """
        wp = bd.pawns & bd.occupied_co[chess.WHITE]
        bp = bd.pawns & bd.occupied_co[chess.BLACK]
        # Build pawn-only move sequences from Start:
        w_pawns = []
        for f in range(8):
            hsq = 8 + f
            if not (wp & (1 << hsq)):
                # Find where file-f White pawn is
                for r in range(2, 7):
                    sq = r * 8 + f
                    if wp & (1 << sq):
                        w_pawns.append((hsq, sq))
                        break
        b_pawns = []
        for f in range(8):
            hsq = 48 + f
            if not (bp & (1 << hsq)):
                for r in range(5, 0, -1):
                    sq = r * 8 + f
                    if bp & (1 << sq):
                        b_pawns.append((hsq, sq))
                        break
        return tuple(w_pawns), tuple(b_pawns)

    rows_all = []
    # cont_c1
    for case_s, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv)
        alts = alt_s.split(); last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN: continue
        if len(alts) == 2:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                rows_all.append(("cont_c1", tag, a))
    # tri_c5
    for case_s, mv_s, seq_s in tri:
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); b.push_uci(mv_s)
        rows_all.append(("tri_c5", tag, b))
    # next_c1
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            tag = forced[i][0]
            b = root_board(i)
            m_mv = chess.Move.from_uci(m_s); m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
            b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            orig_c = 0 if n_pawn else (1 if m_pawn else 2)
            b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); last_mv = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN: continue
            if len(alts) == 2:
                prev = bm.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and orig_c == 0:
                    rows_all.append(("next_c1", tag, b))

    # Count distinct pawn-only signatures (tag, w_pawns, b_pawns) AND verify BOTH-STARTER clock_hub <= 1 for EVERY ONE!
    uniq_p = set()
    for src, tag, bd in rows_all:
        wp, bp = verify_2pawn_hub_from_board(bd, tag)
        uniq_p.add((src, tag, wp, bp))
    print(f"Total 2-pawn non-zero-excess rows: {len(rows_all)}, unique (src, tag, wp, bp): {len(uniq_p)}")

    # Verify BOTH-STARTER, BOTH-TURN hub games at clock <= 1 for EVERY unique 2-pawn config (no trapped knights)!
    # Notice: EVERY one of these 2-pawn configs has AT LEAST TWO moved pawns (at least 1 double push OR at least 1 slider triangle + 2nd pawn LAST!),
    # so playing the parity-breaking double-push split or slider triangle BEFORE the last pawn move gives clock_hub <= 1 ALWAYS!
    ok_hubs = 0; max_c = 0; fails = []
    for src, tag, wp, bp in sorted(uniq_p):
        req = rights_mask(tag)
        # Find a parity-breaking pawn (double push preferred, else b6/c6/d6/e6/g6 or b3/c3/d3/e3/g3 slider triangle!)
        # Build move sequences for White and Black!
        # Wait: if ANY pawn moved 2 squares (abs(to - fr) == 16): splitting it gives short (len 1) vs long (len 2)!
        # Else pick one of {b6,c6,d6,e6,g6} (3-move slider triangle -> len 1 vs len 4) and save the OTHER pawn(s) for LAST!
        dbl_w = [p for p in wp if p[1] - p[0] == 16]
        dbl_b = [p for p in bp if p[0] - p[1] == 16]
        # Construct 4 games: starter in {True, False} x target_turn in {True, False}
        try:
            fens = set()
            mc = 0
            for starter in (True, False):
                for tgt_turn in (True, False):
                    # Build u_core (or l_core) with parity matching!
                    if dbl_b:
                        p0 = dbl_b[0]
                        short_b = [chess.Move(p0[0], p0[1]).uci()]
                        long_b = [chess.Move(p0[0], p0[0] - 8).uci(), chess.Move(p0[0] - 8, p0[1]).uci()]
                        other_b = [chess.Move(f, t).uci() for f, t in bp if (f, t) != p0]
                        other_w = [chess.Move(f, t).uci() for f, t in wp]
                        use_b_par = True
                    elif dbl_w:
                        p0 = dbl_w[0]
                        short_w = [chess.Move(p0[0], p0[1]).uci()]
                        long_w = [chess.Move(p0[0], p0[0] + 8).uci(), chess.Move(p0[0] + 8, p0[1]).uci()]
                        other_w = [chess.Move(f, t).uci() for f, t in wp if (f, t) != p0]
                        other_b = [chess.Move(f, t).uci() for f, t in bp]
                        use_b_par = False
                    else:
                        # Single-step slider triangle on Black's b6/c6/g6!
                        b_tri_map = {
                            chess.B6: ("c8", "a6"), chess.C6: ("d8", "b6"), chess.D6: ("c8", "e6"),
                            chess.E6: ("f8", "d6"), chess.G6: ("f8", "h6"),
                        }
                        p0 = [p for p in bp if p[1] in b_tri_map][0]
                        h, t_sq = b_tri_map[p0[1]]
                        ps = chess.square_name(p0[0]); ts = chess.square_name(p0[1])
                        short_b = [ps + ts]
                        long_b = [ps + ts, h + ps, ps + t_sq, t_sq + h]
                        other_b = [chess.Move(f, t).uci() for f, t in bp if (f, t) != p0]
                        other_w = [chess.Move(f, t).uci() for f, t in wp]
                        use_b_par = True

                    # Expand any 2-square pawns in other_b/other_w as single double push
                    need_w_minus_b = (1 if tgt_turn == chess.BLACK else 0) if starter == chess.WHITE else (1 if tgt_turn == chess.WHITE else 0)
                    # Wait: check sign cleanly:
                    # starter == WHITE: #W - #B == 1 if tgt_turn == BLACK else 0
                    # starter == BLACK: #B - #W == 1 if tgt_turn == WHITE else 0
                    if use_b_par:
                        # Pick short_b vs long_b
                        if starter == chess.WHITE:
                            want = 1 if tgt_turn == chess.BLACK else 0
                            u_core = short_b if (len(other_w) - (len(short_b) + len(other_b))) % 2 == want else long_b
                        else:
                            want = 1 if tgt_turn == chess.WHITE else 0
                            u_core = short_b if ((len(short_b) + len(other_b)) - len(other_w)) % 2 == want else long_b
                        u_q = deque(u_core + other_b)
                        l_q = deque(other_w)
                        u_core_len = len(u_core)
                    else:
                        if starter == chess.WHITE:
                            want = 1 if tgt_turn == chess.BLACK else 0
                            l_core = short_w if ((len(short_w) + len(other_w)) - len(other_b)) % 2 == want else long_w
                        else:
                            want = 1 if tgt_turn == chess.WHITE else 0
                            l_core = short_w if (len(other_b) - (len(short_w) + len(other_w))) % 2 == want else long_w
                        l_q = deque(l_core + other_w)
                        u_q = deque(other_b)
                        u_core_len = 0

                    # Interleave using safe reversible knight waits (b1a3/b1c3/g1f3/g1h3, b8a6/b8c6/g8f6/g8h6)
                    b = chess.Board(); b.turn = starter
                    w_open = {chess.WHITE: None, chess.BLACK: None}
                    forb_b_tri = {chess.A6, chess.B6, chess.E6, chess.D6, chess.H6, chess.B7, chess.C7, chess.D7, chess.E7, chess.G7}
                    # Save other_w / other_b for the END so clock resets to 0/1!
                    def pick_rw(bd, col):
                        # Avoid blocking upcoming pawns!
                        up_sqs = {chess.Move.from_uci(u).to_square for u in list(u_q) + list(l_q)}
                        cands = (["b1c3", "g1f3", "b1a3", "g1h3"] if col == chess.WHITE else ["b8c6", "g8f6", "b8a6", "g8h6"])
                        for u in cands:
                            m = chess.Move.from_uci(u)
                            if m.to_square in up_sqs: continue
                            if bd.is_legal(m) and not bd.is_capture(m):
                                bd.push(m); ok = not bd.is_check(); bd.pop()
                                if ok: return u, chess.Move(m.to_square, m.from_square).uci()
                        return None

                    for _ in range(40):
                        if not u_q and not l_q and w_open[chess.WHITE] is None and w_open[chess.BLACK] is None:
                            break
                        col = b.turn
                        if col == chess.BLACK:
                            if w_open[chess.BLACK]:
                                mv_s = w_open[chess.BLACK]; w_open[chess.BLACK] = None
                            elif u_q and (len(u_q) > len(other_b) or not l_q):
                                mv_s = u_q.popleft()
                            elif u_q and len(l_q) > 0:
                                mv_s = u_q.popleft()
                            else:
                                rw = pick_rw(b, chess.BLACK); assert rw
                                mv_s, w_open[chess.BLACK] = rw
                        else:
                            if w_open[chess.WHITE]:
                                mv_s = w_open[chess.WHITE]; w_open[chess.WHITE] = None
                            elif use_b_par and len(u_q) > len(other_b):
                                rw = pick_rw(b, chess.WHITE)
                                if rw: mv_s, w_open[chess.WHITE] = rw
                                else: mv_s = l_q.popleft()
                            elif l_q:
                                mv_s = l_q.popleft()
                            else:
                                rw = pick_rw(b, chess.WHITE); assert rw
                                mv_s, w_open[chess.WHITE] = rw
                        m = chess.Move.from_uci(mv_s)
                        assert b.is_legal(m) and not b.is_capture(m)
                        b.push(m)
                        assert not b.is_check()
                    assert b.turn == tgt_turn and (b.castling_rights & req) == req
                    assert not b.has_legal_en_passant()
                    fens.add(b.board_fen())
                    mc = max(mc, b.halfmove_clock)
            assert len(fens) == 1
            ok_hubs += 1; max_c = max(max_c, mc)
        except Exception as ex:
            fails.append((src, tag, wp, bp, str(ex)))

    print(f"Verified 2-pawn hubs (x4 games each): {ok_hubs} / {len(uniq_p)}, failures={len(fails)}, EXACT MAX clock_hub = {max_c}!!")
    if fails:
        print("  Sample fails:", fails[:5])


if __name__ == "__main__":
    main()
