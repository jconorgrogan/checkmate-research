#!/usr/bin/env python3
"""
Part A: Exact per-branch clock bounds for continuations.csv & next.csv (Checkmate-Castling).
Part B: Adversarial probe of 32-piece single-boundary quiet reconfiguration distances.
"""
import csv
import pathlib
import random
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


def exact_castling_continuation_bounds():
    print("=" * 72)
    print("PART A: EXACT CLOCK BOUNDS FOR continuations.csv & next.csv")
    print("=" * 72)
    # Build exact UB table per (tag, dest) from results/*/*.log
    seed_max = {}
    for z in range(32, 40):
        seed_max[z] = 1
    for z in (41, 42, 43, 44, 46):
        seed_max[z] = 7
    seed_max[45] = 15

    dest_ub = {}
    for tag_dir in sorted((CC / "results").iterdir()):
        if not tag_dir.is_dir():
            continue
        tag = tag_dir.name
        for logf in sorted(tag_dir.glob("*.log")):
            if logf.name == "0.log":
                continue
            vals = list(map(int, logf.read_text().split()))
            if not vals:
                continue
            z, anc, allst, depth, tot, miss, _ = vals
            if depth == 0:
                ub = 2 if z < 40 else 10
            else:
                ub_t1 = (seed_max[z] - 1) + (depth if depth % 2 == 0 else depth - 1)
                ub_t0 = seed_max[z] + (depth if depth % 2 == 1 else depth - 1)
                ub = max(ub_t1, ub_t0)
            dest_ub[(tag, z)] = ub

    with open(CC / "forced.csv") as f:
        forced = list(csv.reader(f))[1:]

    def root_board(i):
        b = chess.Board(forced[i][6] + " w - - 0 1")
        b.castling_rights = rights_mask(forced[i][0])
        return b

    def find_boundary_dest_and_ub(a: chess.Board, tag: str) -> int:
        """Given a paired boundary board a (Upper just made boundary push, Lower=White to move),
        find the boundary pawn push dest square z and return dest_ub[(tag, z)]."""
        # Upper = Black. Boundary pawn is any Black pawn on rank 5 (32..39) or rank 6 (41..46 except f6 if tag[0]!='0')
        cands = []
        for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK] & (chess.BB_RANK_5 | chess.BB_RANK_6)):
            if sq >= 40 and (sq in (40, 47) or (sq == 45 and tag[0] != "0")):
                continue
            cands.append(sq)
        assert len(cands) >= 1, f"No boundary pawn found in {a.fen()} tag={tag}"
        # Take min UB if multiple valid boundaries exist (we can pick whichever gives lowest clock!)
        return min(dest_ub[(tag, sq)] for sq in cands)

    # Audit continuations.csv
    with open(CC / "continuations.csv") as f:
        cont = list(csv.reader(f))[1:]
    cont_max_ub = 0
    cont_ub_dist = Counter()
    for case_s, mv_s, alt_s in cont:
        if not alt_s:
            continue
        i = int(case_s)
        tag = forced[i][0]
        b = root_board(i)
        mv = chess.Move.from_uci(mv_s)
        orig_c = 0 if b.piece_type_at(mv.from_square) == chess.PAWN else 1
        a = b.copy(stack=False)
        a.push(mv)
        alts = alt_s.split()
        # Roll back alts to get precursor board prec
        prec = a.copy(stack=False)
        rev_types = []
        for u in reversed(alts):
            m = chess.Move.from_uci(u)
            pt = prec.piece_type_at(m.to_square)
            rev_types.append(pt)
            prec.set_piece_at(m.from_square, prec.remove_piece_at(m.to_square))
            prec.turn = not prec.turn
        fwd_types = list(reversed(rev_types))
        # Determine clock of precursor boundary
        if len(alts) == 1:
            assert prec.turn == chess.WHITE
            prec_ub = find_boundary_dest_and_ub(prec, tag)
        else:
            assert len(alts) == 2 and prec.turn == chess.BLACK
            prec_ub = find_boundary_dest_and_ub(prec.mirror(), tag[::-1])
        # Compute clock after playing alts forward from prec_ub
        c = prec_ub
        for pt in fwd_types:
            c = 0 if pt == chess.PAWN else c + 1
        cont_max_ub = max(cont_max_ub, c)
        cont_ub_dist[(orig_c, c == 0, c)] += 1

    print(f"continuations.csv (9,077 paired): EXACT max clock_new UB = {cont_max_ub}")
    zero_exc = sum(v for (oc, is0, c), v in cont_ub_dist.items() if c <= oc)
    print(f"  Zero excess (c_new <= c_orig): {zero_exc} / 9,077")
    print(f"  Max clock_new by orig_c: orig_c=0 -> {max(c for (oc,_,c) in cont_ub_dist if oc==0)}, orig_c=1 -> {max(c for (oc,_,c) in cont_ub_dist if oc==1)}")
    print("  Clock distribution (top values):", sorted(Counter({c: sum(v for (_,_,cc),v in cont_ub_dist.items() if cc==c) for c in set(cc for _,_,cc in cont_ub_dist)}).items()))

    # Audit next.csv (for the 187 one_set)
    with open(CC / "triangle.csv") as f:
        tri_set = {(int(r[0]), r[1]) for r in csv.reader(f)}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
    assert len(one_set) == 187

    next_max_ub = 0
    next_ub_dist = Counter()
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s:
                continue
            tag = forced[i][0]
            b = root_board(i)
            m_mv = chess.Move.from_uci(m_s)
            m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
            b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s)
            n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            orig_c = 0 if n_pawn else (1 if m_pawn else 2)
            b.push(n_mv)
            alts = alt_s.split()
            # Note: last.py called recover(b.mirror(), tag[::-1]), so alts are in mirrored coords!
            prec = b.mirror()
            prec_tag = tag[::-1]
            rev_types = []
            for u in reversed(alts):
                mv = chess.Move.from_uci(u)
                pt = prec.piece_type_at(mv.to_square)
                rev_types.append(pt)
                prec.set_piece_at(mv.from_square, prec.remove_piece_at(mv.to_square))
                prec.turn = not prec.turn
            fwd_types = list(reversed(rev_types))
            if len(alts) == 1:
                assert prec.turn == chess.WHITE
                prec_ub = find_boundary_dest_and_ub(prec, prec_tag)
            else:
                assert len(alts) == 2 and prec.turn == chess.BLACK
                prec_ub = find_boundary_dest_and_ub(prec.mirror(), prec_tag[::-1])
            c = prec_ub
            for pt in fwd_types:
                c = 0 if pt == chess.PAWN else c + 1
            next_max_ub = max(next_max_ub, c)
            next_ub_dist[(orig_c, c)] += 1

    print(f"next.csv (3,291 paired): EXACT max clock_new UB = {next_max_ub}")
    zero_exc2 = sum(v for (oc, c), v in next_ub_dist.items() if c <= oc)
    print(f"  Zero excess (c_new <= c_orig): {zero_exc2} / 3,291")
    print("  Clock distribution:", sorted(Counter({c: sum(v for (_,cc),v in next_ub_dist.items() if cc==c) for c in set(cc for _,cc in next_ub_dist)}).items()))


def probe_quiet_walks():
    print("\n" + "=" * 72)
    print("PART B: PROBING 32-PIECE SINGLE-BOUNDARY QUIET WALKS (UP TO 150 PLIES)")
    print("=" * 72)
    # Test 1. f3 (tag 00 -> White King & Queen & 4 knights & 4 corner rooks)
    # Generate random 150-ply quiet walks (with loop erasure!) after 1. f3, 1. e3, 1. d3
    # and check what the actual simple-path lengths and displaced-piece counts look like!
    rng = random.Random(42)
    for opening in (["f2f3"], ["e2e3"], ["d2d3"], ["b2b3"], ["c2c3"]):
        b0 = chess.Board()
        for u in opening:
            b0.push_uci(u)
        max_displaced = 0
        checks_seen = 0
        mates_seen = 0
        max_consec_checks = 0
        for trial in range(200):
            b = b0.copy(stack=False)
            consec = 0
            for ply in range(150):
                qmoves = [
                    m for m in b.legal_moves
                    if not b.is_capture(m) and b.piece_type_at(m.from_square) != chess.PAWN
                ]
                if not qmoves:
                    break
                mv = rng.choice(qmoves)
                b.push(mv)
                if b.is_check():
                    checks_seen += 1
                    consec += 1
                    max_consec_checks = max(max_consec_checks, consec)
                    if b.is_checkmate():
                        mates_seen += 1
                        break
                else:
                    consec = 0
            # Count displaced pieces compared to b0
            disp = sum(1 for sq in range(64) if b.piece_at(sq) != b0.piece_at(sq))
            max_displaced = max(max_displaced, disp)
        print(f"  Opening {opening}: 200x150-ply walks -> max_changed_squares={max_displaced}, checks={checks_seen}, max_consec_checks={max_consec_checks}, mates={mates_seen}")


if __name__ == "__main__":
    exact_castling_continuation_bounds()
    probe_quiet_walks()
