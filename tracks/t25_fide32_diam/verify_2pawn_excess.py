#!/usr/bin/env python3
"""
COMPONENT 5 — EXHAUSTIVE AUDIT OF ALL 3,396 TRUE 2-PAWN NON-ZERO-EXCESS ROWS
IN Checkmate-Castling (continuations.csv c=1: 2,980; next.csv c=1: 218; triangle.csv c=5: 198):

WAIT A SECOND! Before doing anything complex, check TWO things for every one of the 3,396 rows:
1. Remember ALL 3,396 rows have `clock_new <= 5` (3,198 have `clock_new == 1` -> ONLY L in {149, 150}
   could overflow!; 198 have `clock_new == 5` -> ONLY L in {145..150} could overflow!).
2. What are the EXACT pawn configurations + castling reservations + mobile piece sets of these 3,396 rows?
   - In `continuations.csv` (2,980 rows): Upper's boundary pawn is in `{a5, f5, h5}` (`u_tag in {1, 2}` ->
     Upper has ZERO mobile {K, Q, B}!! Only `Ra8`/`Rh8` on `a5`/`h5`, and ZERO sliders on `f5`!!),
     and Lower moved ONE pawn (`b3..g3, b4..g4, a4, h4`)!
     So under rank-flip J, this is EVEN SIMPLER than a single-boundary config (one side has ONLY 2N+2R,
     at most 1 escaped rook on a4/h4, and the other side has 1 moved pawn, PLUS `clock_hub == 0`!!)!
   - In `triangle.csv` (198 rows): Upper moved `b6, c6, or g6` (`u_tag == 0`), Lower moved `b3, c3, d3, e3, or g3` (`l_tag in {1, 2}`)!
   - In `next.csv` (218 rows): Upper moved `b5, g5, b6, c6, g6`, Lower moved `a3, a4, c3, f3, g3, h3, h4` (`l_tag in {1, 2}`)!
3. Check whether EVERY SINGLE ONE of these 2-pawn configs has:
   - Exact check-tail bound (`<= 3`? Check if both kings can be checked consecutively when BOTH sides have mobile sliders!),
   - Exact hub reachability from BOTH starters at `clock_hub <= 1` (or `<= 5`),
   - Exact Sanctuary / Stage-1 + Stage-2 feasibility!
"""
import csv
import pathlib
from collections import Counter, defaultdict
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

    # Collect exact (source, tag, white_pawns_moved, black_pawns_moved) across ALL 3,396 rows
    by_family = Counter()
    start_wp = chess.BB_RANK_2
    start_bp = chess.BB_RANK_7

    def moved_pawns(bd: chess.Board):
        wp = bd.pawns & bd.occupied_co[chess.WHITE]
        bp = bd.pawns & bd.occupied_co[chess.BLACK]
        wm = tuple(sorted(chess.square_name(s) for s in chess.scan_forward(wp & ~start_wp)))
        bm = tuple(sorted(chess.square_name(s) for s in chess.scan_forward(bp & ~start_bp)))
        return wm, bm

    # 1. cont c=1 (2,980)
    c1_rows = []
    for case_s, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv)
        alts = alt_s.split()
        last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN: continue
        if len(alts) == 2:
            prev = a.copy(stack=False)
            prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                wm, bm = moved_pawns(a)
                by_family[("cont_c1", tag, len(wm), len(bm))] += 1
                c1_rows.append((tag, wm, bm, a))

    # 2. triangle c=5 (198)
    tri_rows = []
    for case_s, mv_s, seq_s in tri:
        i = int(case_s); tag = forced[i][0]
        b = root_board(i); b.push_uci(mv_s)
        wm, bm = moved_pawns(b)
        by_family[("tri_c5", tag, len(wm), len(bm))] += 1
        tri_rows.append((tag, wm, bm, b))

    # 3. next c=1 (218)
    next_rows = []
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
            alts = alt_s.split()
            bm_bd = b.mirror()
            last_mv = chess.Move.from_uci(alts[-1])
            if bm_bd.piece_type_at(last_mv.to_square) == chess.PAWN: continue
            if len(alts) == 2:
                prev = bm_bd.copy(stack=False)
                prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and orig_c == 0:
                    wm, bm = moved_pawns(b)
                    by_family[("next_c1", tag, len(wm), len(bm))] += 1
                    next_rows.append((tag, wm, bm, b))

    print(f"Counts: cont_c1={len(c1_rows)}, tri_c5={len(tri_rows)}, next_c1={len(next_rows)}, TOTAL={len(c1_rows)+len(tri_rows)+len(next_rows)}")
    # Check unique non-restricted pawn pairs in each!
    for name, lst in [("cont_c1", c1_rows), ("tri_c5", tri_rows), ("next_c1", next_rows)]:
        # Strip restricted pawns (a3,h3,f3 for W; a6,h6,f6 for B) to see core non-restricted pawns!
        core = Counter()
        for tag, wm, bm, bd in lst:
            wc = tuple(p for p in wm if p not in ("a3", "h3") and not (p == "f3" and tag[1] != "0"))
            bc = tuple(p for p in bm if p not in ("a6", "h6") and not (p == "f6" and tag[0] != "0"))
            core[(tag, wc, bc)] += 1
        print(f"\n{name}: {len(core)} unique (tag, core_W_pawns, core_B_pawns):")
        # Group by (u_tag_nonzero, l_tag_nonzero, wc, bc)
        grp = Counter((tag[0], tag[1], wc, bc) for (tag, wc, bc), cnt in core.items())
        for k, v in sorted(core.items())[:15]:
            print(f"  {k}: {v}")
        if len(core) > 15:
            print(f"  ... ({len(core) - 15} more)")


if __name__ == "__main__":
    main()
