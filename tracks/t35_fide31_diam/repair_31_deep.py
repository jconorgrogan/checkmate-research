#!/usr/bin/env python3
"""
Attack 1D: Deep zero-excess repair & exact clock audit for ALL 7,314 w5c3 + 6,565 w5ucorner witnesses.
Strictly enforces s5/plus.cpp's EXACT frame domain rules (digit >= 2 on edge-D wings, exact s5/*.out check!).
"""
import ast
import pathlib
import sys
from collections import Counter, defaultdict
import chess

assert __debug__

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
OUT = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

sys.path.insert(0, str(P31 / "s5"))
sys.path.insert(0, str(P31 / "w5c3"))
sys.path.insert(0, str(P31 / "w5ucorner"))

from inspect5 import parse as parse_s5
from routes import key as key_s5, banned as banned_s5, stage, run
import close as w5c3_close
import reverse as w5u_rev

H = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]
def dig(r, j): return (r // P5[j]) % 5

MISS_CACHE = {}
def get_miss(grp: str, d: int):
    k = (grp, d)
    if k not in MISS_CACHE:
        p = P31 / "s5" / f"{grp}.{d}.out"
        if p.exists():
            MISS_CACHE[k] = {tuple(map(int, l.split()[2:])) for l in p.read_text().splitlines()}
        else:
            MISS_CACHE[k] = None
    return MISS_CACHE[k]

RIGHTS_MAP = {}
for pref in ("B", "Q"):
    for t0 in (0, 1, 2):
        for t1 in (0, 1, 2):
            grp = f"{pref}{t0}{t1}"
            m = 0
            if t0 == 1: m |= chess.BB_A8
            elif t0 == 2: m |= chess.BB_H8
            if t1 == 1: m |= chess.BB_A1
            elif t1 == 2: m |= chess.BB_H1
            RIGHTS_MAP[grp] = m

BASE_BOARD = {}
for pref in ("B", "Q"):
    b = chess.Board()
    b.remove_piece_at(chess.F1 if pref == "B" else chess.D1)
    BASE_BOARD[pref] = b

def strict_s5_paired(b: chess.Board, grp: str):
    """Clean-room s5/plus.cpp EXACT paired check (enforcing digit>=2 on edge-D wings, f-bits, king-bit, req/ban, and .out)."""
    Q = (grp[0] == "Q")
    t0, t1 = int(grp[1]), int(grp[2])
    full_rights = RIGHTS_MAP[grp]
    if b.castling_rights != full_rights or b.is_check() or b.was_into_check() or b.has_legal_en_passant():
        return None
    base = BASE_BOARD[grp[0]]
    if b.bishops != base.bishops or b.queens != base.queens:
        return None
    if (b.kings & b.occupied_co[chess.BLACK]) != chess.BB_E8:
        return None
    wking_bb = b.kings & b.occupied_co[chess.WHITE]
    if wking_bb == chess.BB_E1:
        king_bit = 0
    elif wking_bb == chess.BB_D1 and Q and t1 == 0:
        king_bit = 1
    else:
        return None

    ordinary = []
    for side in (chess.BLACK, chess.WHITE):
        pawns = b.pawns & b.occupied_co[side]
        if pawns.bit_count() != 8:
            return None
        for fl in range(8):
            s = fl + (8 if side else 48)
            f = pawns & chess.BB_FILES[fl]
            if not f or (f & (f - 1)):
                return None
            z = f.bit_length() - 1
            if z == s:
                continue
            tag_side = t1 if side else t0
            if abs(z - s) == 8 and (fl in (0, 7) or (fl == 5 and tag_side != 0)):
                continue
            ordinary.append((side, s, z))
    if len(ordinary) != 1:
        return None
    side, s, d = ordinary[0]
    if side == b.turn or abs(s - d) not in (8, 16):
        return None
    miss = get_miss(grp, d)
    if miss is None:
        return None
    u = b.knights & b.occupied_co[chess.BLACK]
    v = b.knights & b.occupied_co[chess.WHITE]
    if u.bit_count() != 2 or v.bit_count() != 2:
        return None
    if (u | v) & banned_s5(grp, d):
        return None

    r = 2500 * king_bit
    if (b.pawns & chess.BB_F6) and s != chess.F7:
        if t0 == 0:
            return None
        r += 625
    if (b.pawns & chess.BB_F3) and s != chess.F2:
        if t1 == 0:
            return None
        r += 1250
    used = 0
    for j, h in enumerate(H):
        rside = chess.WHITE if j >= 2 else chess.BLACK
        step = bool(b.pawns & chess.BB_SQUARES[h ^ 16]) or (s == (h ^ 8))
        p = b.rooks & b.occupied_co[rside] & (chess.BB_SQUARES[h] | chess.BB_SQUARES[h ^ 1] | chess.BB_SQUARES[h ^ 8])
        if not p or (p & (p - 1)):
            return None
        used |= p
        pos = p.bit_length() - 1
        if (full_rights & chess.BB_SQUARES[h]) and pos != h:
            return None
        if pos == (h ^ 8) and not step:
            return None
        digit = 4 if pos == (h ^ 8) else (2 * int(step) + int(pos != h))
        # Explicit SA-24 check: edge-D wing MUST have digit >= 2!
        if (h ^ 8) == s and digit < 2:
            return None
        if (t1 if j >= 2 else t0) == (j % 2 + 1) and digit not in (0, 2):
            return None
        r += digit * P5[j]
    if b.rooks != used:
        return None
    if (r, u, v) in miss:
        return None
    tok = f"{grp} {d} {r} {u} {v}"
    assert key_s5(parse_s5(tok)) == key_s5(b), (tok, b.fen())
    return tok


def pawn_predecessors(target: chess.Board):
    """All legal 1-ply pawn predecessors (single or double push) of target."""
    if target.has_legal_en_passant():
        return []
    side = not target.turn
    res = []
    for sq in chess.scan_forward(target.pawns & target.occupied_co[side]):
        step = 8 if side else -8
        src1 = sq - step
        if 8 <= src1 < 56 and not target.piece_at(src1):
            q = stage(target, sq, src1)
            q.turn = side
            q.ep_square = None
            mv = chess.Move(src1, sq)
            if not q.was_into_check() and q.is_legal(mv) and run(q, [mv], target):
                res.append((q, mv))
            src2 = src1 - step
            if src2 // 8 == (1 if side else 6) and not target.piece_at(src2):
                q2 = stage(target, sq, src2)
                q2.turn = side
                q2.ep_square = None
                mv2 = chess.Move(src2, sq)
                if not q2.was_into_check() and q2.is_legal(mv2) and run(q2, [mv2], target):
                    res.append((q2, mv2))
    return res


def bfs_to_s5(start_states, grp: str, max_depth: int, max_nodes: int = 8000):
    """Backward BFS from [(board, suffix_moves)] to ANY strict_s5_paired state (keeping castling rights)."""
    full_rights = RIGHTS_MAP[grp]
    # Check depth 0 first
    for b, suf in start_states:
        tok = strict_s5_paired(b, grp)
        if tok is not None:
            return tok, suf
    seen = {key_s5(b) for b, _ in start_states}
    frontier = list(start_states)
    for dep in range(1, max_depth + 1):
        nxt = []
        for b, suf in frontier:
            for q, mv in w5u_rev.pred(b):
                # Allow castling un-do too via w5u_rev.pred!
                if q.castling_rights != full_rights and dep < max_depth:
                    pass
                k = key_s5(q)
                if k in seen:
                    continue
                seen.add(k)
                nsuf = (mv,) + suf
                if q.castling_rights == full_rights:
                    tok = strict_s5_paired(q, grp)
                    if tok is not None:
                        return tok, nsuf
                if len(seen) < max_nodes:
                    nxt.append((q, nsuf))
        frontier = nxt
        if not frontier or len(seen) >= max_nodes:
            break
    return None


def is_mask_nonzero(tok: str) -> bool:
    parts = tok.split()
    grp, d, r = parts[0], int(parts[1]), int(parts[2])
    t = 1 if d < 32 else 0
    s = (8 if t else 48) + d % 8
    m = r % 2500
    if (m // 625) > 0:
        return True
    for j, h in enumerate(H):
        if (h ^ 8) != s and dig(m, j) >= 2:
            return True
    return False


def solve_dataset(name: str, items, existing_repairs):
    print(f"\n{'='*72}\nDEEP REPAIR & EXACT CLOCK AUDIT: {name} ({len(items)} total)\n{'='*72}")
    orig_zero = 0
    sa6_zero = 0
    new_zero = 0
    new_repairs = []
    rem_cats = Counter()
    rem_max_reset_tail = 0

    for item in items:
        key_id, grp, target, orig_c, old_seed, old_moves = item
        if key_id in existing_repairs:
            sa6_zero += 1
            continue
        sb = parse_s5(old_seed)
        sb.halfmove_clock = 0
        hr = False
        for u in old_moves:
            mv = chess.Move.from_uci(u)
            if sb.is_capture(mv) or sb.piece_type_at(mv.from_square) == chess.PAWN:
                hr = True
            sb.push(mv)
        if hr and sb.halfmove_clock <= orig_c:
            orig_zero += 1
            continue

        # Try deep zero-excess repair!
        # 1. Check direct strict_s5_paired(target) when orig_c >= 0? Wait: direct s5 paired has NO internal reset
        #    in the route, so only helps if we track seed clock. For ZERO-EXCESS, we need an internal pawn reset!
        # 2. Search backward from ALL legal pawn predecessors of target (ending on pawn move -> clock == 0!) up to depth 5!
        found = None
        pcands = [(q, (mv,)) for q, mv in pawn_predecessors(target)]
        if pcands:
            found = bfs_to_s5(pcands, grp, max_depth=4, max_nodes=12000)

        # 3. If orig_c >= 1 and not found: try 1..orig_c quiet moves before a pawn move!
        if found is None and orig_c >= 1:
            q1_list = [(q, (mv,)) for q, mv in w5u_rev.pred(target) if q.piece_type_at(mv.from_square) != chess.PAWN]
            p2 = []
            for q1, s1 in q1_list:
                for q2, m2 in pawn_predecessors(q1):
                    p2.append((q2, (m2,) + s1))
            if p2:
                found = bfs_to_s5(p2, grp, max_depth=3, max_nodes=8000)

        if found is not None:
            tok, seq = found
            vb = parse_s5(tok)
            vb.halfmove_clock = 0
            vhr = False
            for mv in seq:
                assert vb.is_legal(mv) and not vb.is_capture(mv)
                if vb.piece_type_at(mv.from_square) == chess.PAWN:
                    vhr = True
                vb.push(mv)
            assert key_s5(vb) == key_s5(target)
            assert vhr and vb.halfmove_clock <= orig_c
            new_zero += 1
            new_repairs.append((key_id, tok, " ".join(m.uci() for m in seq), orig_c, vb.halfmove_clock))
        else:
            # Exact clock classification of the remaining witness!
            if hr:
                rem_max_reset_tail = max(rem_max_reset_tail, sb.halfmove_clock)
                rem_cats[("RESET_TAIL", sb.halfmove_clock, orig_c)] += 1
            else:
                nz = is_mask_nonzero(old_seed)
                rem_cats[("NO_RESET_MASK_NZ" if nz else "NO_RESET_MASK_0", len(old_moves), orig_c)] += 1

    tot_zero = orig_zero + sa6_zero + new_zero
    print(f"  Original zero-excess: {orig_zero}")
    print(f"  SA-6 zero-excess:     {sa6_zero}")
    print(f"  NEW SA-35 zero-excess: +{new_zero}")
    print(f"  TOTAL ZERO-EXCESS:    {tot_zero} / {len(items)} ({100.0*tot_zero/len(items):.2f}%)")
    print(f"  Remaining non-zero:   {len(items) - tot_zero}")
    for k, v in sorted(rem_cats.items()):
        print(f"    {k}: {v}")
    return new_repairs


def main():
    # Load w5c3
    sa6_c3 = set()
    for l in (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines():
        p, a, _, _ = ast.literal_eval(l)
        sa6_c3.add((p, a))
    c3_items = []
    for l in (P31 / "w5c3/joins.cert").read_text().splitlines():
        p, a, s, r = ast.literal_eval(l)
        pb = parse_s5(p); pb.halfmove_clock = 0
        for u in a: pb.push_uci(u)
        c3_items.append(((p, a), p.split()[0], pb, pb.halfmove_clock, s, r.split()))
    new_c3 = solve_dataset("w5c3/joins.cert", c3_items, sa6_c3)
    with open(OUT / "w5c3_sa35_new_repairs.txt", "w") as f:
        for row in new_c3:
            f.write(repr(row) + "\n")

    # Load w5ucorner
    sa6_u = set()
    for l in (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines():
        g, kind, pl, sec, *_ = ast.literal_eval(l)
        sa6_u.add((g, kind, pl, sec))
    u_items = []
    wdir = P31 / "w5ucorner"
    for g in sorted(x.name[:-11] for x in wdir.glob("*.relay.cert")):
        grp = g.split(".")[0]
        for kind in ("relay", "reverse"):
            for l in (wdir / f"{g}.{kind}.cert").read_text().splitlines():
                pl, sec, ss, sols = ast.literal_eval(l)
                parts = pl.split()
                pb = parse_s5(" ".join(parts[:5])); pb.halfmove_clock = 0
                act = [parts[5]] + ([sec] if sec is not None else [])
                for u in act: pb.push_uci(u)
                u_items.append(((g, kind, pl, sec), grp, pb, pb.halfmove_clock, ss, sols.split()))
    new_u = solve_dataset("w5ucorner/*.cert", u_items, sa6_u)
    with open(OUT / "w5ucorner_sa35_new_repairs.txt", "w") as f:
        for row in new_u:
            f.write(repr(row) + "\n")


if __name__ == "__main__":
    main()
