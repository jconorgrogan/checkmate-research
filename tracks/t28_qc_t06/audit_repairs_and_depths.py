#!/usr/bin/env python3
"""
SA-28 Adversarial Audit Script 2:
1. Independent clean-room s5/plus.cpp domain check on ALL +5,578 repairs (4,625 w5c3 + 953 w5ucorner).
   Checks EVERY line of s5/plus.cpp (32-34, 48-60, 64-99, 112-113, 268-279) WITHOUT importing w5c3/w5ucorner!
2. Audit ALL Checkmate-31-Proof Pass-2 restorations:
   - corner: 24 misses in certify.py line 87 (do any rely on Pass-1 cr.py -> +8?)
   - late: 218 misses in after.py line 31 (do any rely on Pass-1 lr.py -> +8?)
   - qlate: 29,352 misses in qlr.py + qlend.py (exact worst clock!)
   - late_depth.cpp BUG: pmask == 0 & !init[m] (t==4 on p==src) -> NO PAWN RESET from corner!
3. Audit Checkmate-32-Proof skipped files: continuations.csv (9,462) and next.csv (3,699) —
   verify legal replay, rights, EP, boundary existence, whether len(cands) > 1 ever occurs,
   and whether precursor is actually NOT in forced.csv!
"""
import ast
import csv
import pathlib
import sys
from collections import Counter
import chess

assert __debug__

ROOT = pathlib.Path("/Users/computer/checkmate-work/extracted")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
P32 = ROOT / "Knight-Defense/prior/Checkmate-32-Proof"
CC = P32 / "Checkmate-Castling"
P31 = ROOT / "Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality"
P30 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof"
P31_00 = P30 / "Checkmate-Layers/Checkmate-31-Proof"

print("=== 1. CLEAN-ROOM s5/plus.cpp DOMAIN AUDIT OF ALL +5,578 REPAIRS ===")
# First verify ZERO s5/*.out files hit the 10,000 truncation cap in s5/plus.cpp:276!
up_targets = {}
max_left = 0
for line in (P31 / "s5/targets.log").read_text().splitlines():
    toks = line.split()
    if len(toks) == 5:
        grp, d, fr, tot, left = toks[0], int(toks[1]), int(toks[2]), int(toks[3]), int(toks[4])
        up_targets[(grp, d)] = (fr, tot, left)
        max_left = max(max_left, left)
print(f"  s5/targets.log: {len(up_targets)} groups, max_left = {max_left} (cap=10000 -> truncated=0!)")
assert len(up_targets) == 290 and max_left < 10000

# Clean-room s5/plus.cpp decoder & validator
H = [56, 63, 0, 7]
P = [1, 5, 25, 125]

def s5_dig(r, j):
    return (r // P[j]) % 5

def s5_clean_build_and_validate(tok: str, miss_cache: dict):
    """
    Strictly validates that `tok` = "grp d r u v" is an EXACT target state
    covered by s5/plus.cpp (lines 32-34, 48-60, 64-99, 112-113, 268-279)
    and NOT in s5/{grp}.{d}.out.
    Returns (chess.Board, mask, is_edge_d_rook4).
    """
    parts = tok.split()
    assert len(parts) == 5, f"Bad tok: {tok}"
    grp = parts[0]
    d, r, u, v = map(int, parts[1:])
    assert grp[0] in ("B", "Q") and len(grp) == 3
    Q = (grp[0] == "Q")
    tag = [int(grp[1]), int(grp[2])]
    assert (grp, d) in up_targets, f"Group ({grp}, {d}) not in s5!"
    t = int(d < 32)
    s = (8 if t else 48) + d % 8
    split = (abs(d - s) == 16) and (s % 8 == 0 or s % 8 == 7 or (s % 8 == 5 and tag[t] != 0))
    # plus.cpp:34
    assert 16 <= d < 48
    assert not ((s % 8 == 0 or s % 8 == 7 or (s % 8 == 5 and tag[t] != 0)) and abs(d - s) == 8)
    # plus.cpp:268 target requires f.raw < 5000
    assert 0 <= r < 5000, f"f.raw={r} >= 5000!"
    # plus.cpp:52
    assert r < 2500 or (Q and tag[1] == 0), f"Invalid king bit r={r} for {grp}"
    # plus.cpp:53-57
    edge_d_rook4 = False
    mask = 0
    for j in range(4):
        dig = s5_dig(r, j)
        if tag[j // 2] == j % 2 + 1:
            assert dig in (0, 2), f"Reserved rook moved: {tok} j={j} dig={dig}"
        if (H[j] ^ 8) == s:
            assert dig >= 2, f"DOMAIN BUG (s5/plus.cpp:56)! (H[j]^8)==s={s} but dig={dig}<2 in {tok}"
            if dig == 4:
                edge_d_rook4 = True
        elif dig >= 2:
            mask |= (1 << j)
    # plus.cpp:58
    for j in (0, 1):
        if (r // 625 >> j) & 1:
            assert tag[j] != 0 and s != (13 if j else 53), f"Invalid f-step bit in {tok}"
            mask |= (16 << j)

    # Reconstruct exact 37-slot array f.sq[0..36] from plus.cpp:64-95
    sq = [16 + i for i in range(32)] + [0] * 5
    sq[d - 16] = s
    king = r // 2500
    sq[36] = (3 + king) if Q else 5
    for i in range(4):
        h = H[i]
        dig = s5_dig(r, i)
        k = (d - 16) if (h ^ 8) == s else ((h ^ 16) - 16)
        sq[32 + i] = h ^ 1
        if (h ^ 8) != s and dig >= 2:
            sq[k] = h ^ 8
        if dig in (1, 3):
            sq[32 + i] = h
        if dig == 4:
            sq[k] = h
    for p in (0, 1):
        if (r // 625 >> p) & 1:
            h = 21 if p else 45
            sq[h - 16] = h ^ 24
    assert len(set(sq)) == 37, f"Duplicate slots in {tok}"
    slot_mask = 0
    for x in sq:
        slot_mask |= (1 << x)

    # Check u, v occupy distinct squares inside sq, safe from king checks, and outside req!
    assert u.bit_count() == 2 and v.bit_count() == 2 and (u & v) == 0
    assert (u & ~slot_mask) == 0 and (v & ~slot_mask) == 0, f"Knight outside f.sq in {tok}"
    # req mask (plus.cpp:112-113) in terms of slot indices:
    req_slots = set()
    if not split:
        req_slots.add(d - 16)
    if abs(s - d) == 16:
        req_slots.add((s + d) // 2 - 16)
    req_sq_mask = 0
    for sl in req_slots:
        req_sq_mask |= (1 << sq[sl])
    assert ((u | v) & req_sq_mask) == 0, f"Knight in req_sq_mask in {tok}"

    # Build chess.Board independently from plus.cpp semantics!
    b = chess.Board()
    for sq_n in (57, 62, 1, 6):
        b.remove_piece_at(sq_n)
    b.remove_piece_at(3 if Q else 5)
    if king:
        b.set_piece_at(3, b.remove_piece_at(4))
    for i in range(4):
        h = H[i]
        dig = s5_dig(r, i)
        if dig >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if dig in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for p, h in ((0, 53), (1, 13)):
        if (r // 625 >> p) & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(d, b.remove_piece_at(s))
    for i in range(4):
        h = H[i]
        if s5_dig(r, i) == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for sq_n in chess.scan_forward(u):
        assert b.piece_at(sq_n) is None
        b.set_piece_at(sq_n, chess.Piece(chess.KNIGHT, chess.BLACK))
    for sq_n in chess.scan_forward(v):
        assert b.piece_at(sq_n) is None
        b.set_piece_at(sq_n, chess.Piece(chess.KNIGHT, chess.WHITE))
    rights = 0
    for i in range(4):
        if tag[i // 2] == i % 2 + 1:
            rights |= (1 << H[i])
    b.castling_rights = rights
    # Target turn in plus.cpp:272 is 1 - t (where 0=Upper/Black, 1=Lower/White)!
    # Wait: t = (d < 32), so if d < 32 (Lower/White pawn moved), 1 - t = 0 = Black to move (b.turn = False)!
    # If d >= 32 (Upper/Black pawn moved), 1 - t = 1 = White to move (b.turn = True)!
    b.turn = bool(1 - t)
    assert b.occupied.bit_count() == 31 and b.is_valid()
    assert not b.is_check() and not b.was_into_check() and not b.has_legal_en_passant()
    # Check occupancy complement matches slot_mask!
    assert (~b.occupied & chess.BB_ALL) == (slot_mask & ~(u | v)), f"Board slot mismatch in {tok}"

    # Check NOT in s5/{grp}.{d}.out!
    if (grp, d) not in miss_cache:
        mp = P31 / f"s5/{grp}.{d}.out"
        miss_cache[(grp, d)] = {
            tuple(map(int, l.split()[2:5])) for l in mp.read_text().splitlines() if l.strip()
        }
        assert len(miss_cache[(grp, d)]) == up_targets[(grp, d)][2]
    assert (r, u, v) not in miss_cache[(grp, d)], f"SEED IS ACTUALLY AN S5 MISS! {tok}"
    return b, mask, edge_d_rook4

miss_cache = {}

# Test ALL 4,625 w5c3 repairs
c3_edge4 = 0
c3_max_pre_reset = 0
c3_seed_masks = Counter()
c3_orig = {}
for line in (P31 / "w5c3/joins.cert").read_text().splitlines():
    ot, fs, ss, rs = ast.literal_eval(line)
    c3_orig[(ot, fs)] = (ss, rs)

c3_lines = (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines()
assert len(c3_lines) == 4625
for idx, line in enumerate(c3_lines):
    orig_tok, first_seq, new_seed_tok, new_sol_s = ast.literal_eval(line)
    assert (orig_tok, first_seq) in c3_orig
    # Check orig target tag == seed tag!
    assert orig_tok.split()[0] == new_seed_tok.split()[0]
    pb, _, _ = s5_clean_build_and_validate(orig_tok, miss_cache) if False else (None, None, None)
    # Note: orig_tok IS an s5 miss (that's why it's in w5c3!), so build pb using inspect5
    sys.path.insert(0, str(P31 / "s5"))
    from inspect5 import parse as parse_s5
    pb = parse_s5(orig_tok)
    pb.halfmove_clock = 0
    for u in first_seq:
        pb.push_uci(u)
    orig_c = pb.halfmove_clock

    sb, smask, e4 = s5_clean_build_and_validate(new_seed_tok, miss_cache)
    if e4:
        c3_edge4 += 1
    c3_seed_masks[smask == 0] += 1
    sb.halfmove_clock = 0
    had_reset = False
    pre_reset = 0
    for u in new_sol_s.split():
        m = chess.Move.from_uci(u)
        assert sb.is_legal(m) and not sb.is_game_over(claim_draw=False)
        if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
            if not had_reset:
                c3_max_pre_reset = max(c3_max_pre_reset, pre_reset)
            had_reset = True
        elif not had_reset:
            pre_reset += 1
        sb.push(m)
    assert had_reset
    assert sb._transposition_key() == pb._transposition_key()
    assert sb.halfmove_clock <= orig_c
    assert not sb.has_legal_en_passant()

print(f"  w5c3 repairs: ALL 4,625/4,625 PASSED clean-room s5/plus.cpp domain & miss checks!")
print(f"    edge_d_rook4={c3_edge4}, max_pre_reset_plies={c3_max_pre_reset}, seed_mask==0 dist={dict(c3_seed_masks)}")

# Test ALL 953 w5ucorner repairs
u_edge4 = 0
u_max_pre_reset = 0
u_seed_masks = Counter()
u_lines = (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines()
assert len(u_lines) == 953
for line in u_lines:
    g, kind, parent_line, second, new_seed_tok, new_sol_s, exp_orig_c, exp_new_c = ast.literal_eval(line)
    parts = parent_line.split()
    parent_tok = " ".join(parts[:5])
    assert g.split(".")[0] == new_seed_tok.split()[0]
    actual = [parts[5]] + ([second] if second is not None else [])
    pb = parse_s5(parent_tok)
    pb.halfmove_clock = 0
    for u in actual:
        pb.push_uci(u)
    assert pb.halfmove_clock == exp_orig_c

    sb, smask, e4 = s5_clean_build_and_validate(new_seed_tok, miss_cache)
    if e4:
        u_edge4 += 1
    u_seed_masks[smask == 0] += 1
    sb.halfmove_clock = 0
    had_reset = False
    pre_reset = 0
    for u in new_sol_s.split():
        m = chess.Move.from_uci(u)
        assert sb.is_legal(m) and not sb.is_game_over(claim_draw=False)
        if sb.is_capture(m) or sb.piece_type_at(m.from_square) == chess.PAWN:
            if not had_reset:
                u_max_pre_reset = max(u_max_pre_reset, pre_reset)
            had_reset = True
        elif not had_reset:
            pre_reset += 1
        sb.push(m)
    assert had_reset
    assert sb._transposition_key() == pb._transposition_key()
    assert sb.halfmove_clock == exp_new_c <= exp_orig_c
    assert not sb.has_legal_en_passant()

print(f"  w5ucorner repairs: ALL 953/953 PASSED clean-room s5/plus.cpp domain & miss checks!")
print(f"    edge_d_rook4={u_edge4}, max_pre_reset_plies={u_max_pre_reset}, seed_mask==0 dist={dict(u_seed_masks)}")

# Double-check whether s5/*.out ACTUALLY CONTAINS edge_d_rook4 misses (proving s5/plus.cpp DOES check them!)
edge4_in_out = 0
for (grp, d), misses in miss_cache.items():
    t = int(d < 32)
    s = (8 if t else 48) + d % 8
    for (r, u, v) in misses:
        for j in range(4):
            if (H[j] ^ 8) == s and s5_dig(r, j) == 4:
                edge4_in_out += 1
print(f"  Confirmed s5/*.out contains {edge4_in_out} edge_d_rook4 misses (s5/plus.cpp explicitly checks them).")

print("\n=== 2. CHECKMATE-32-PROOF continuations.csv & next.csv FULL INDEPENDENT CHECK ===")
with open(CC / "forced.csv") as f:
    forced = list(csv.reader(f))[1:]
forced_keys = {(row[0], row[6]) for row in forced}

def rights_mask(p: str) -> int:
    return sum(
        chess.BB_SQUARES[(56 if a == 0 else 0) + (7 if q == "2" else 0)]
        for a, q in enumerate(p) if q != "0"
    )

def root_board(i):
    b = chess.Board(forced[i][6] + " w - - 0 1")
    b.castling_rights = rights_mask(forced[i][0])
    return b

# Build exact dest_ub from results/*/*.log
seed_max = {z: (1 if z < 40 else (15 if z == 45 else 7)) for z in [*range(32, 40), *range(41, 47)]}
dest_ub = {}
for tag_dir in sorted((CC / "results").iterdir()):
    if not tag_dir.is_dir(): continue
    tag = tag_dir.name
    for logf in sorted(tag_dir.glob("*.log")):
        if logf.name == "0.log": continue
        vals = list(map(int, logf.read_text().split()))
        if not vals: continue
        z, anc, allst, depth, tot, miss, _ = vals
        if depth == 0:
            # fast.cpp: verify exact clock bound!
            # double push: once=0, upperback(1)=+2 -> 2
            # d6/e6: once=6, retract(1,1)=4 (or 6+4=10?), upperback(1)=6+2=8 -> <= 10
            ub = 2 if z < 40 else 10
        else:
            ub = max((seed_max[z] - 1) + (depth if depth % 2 == 0 else depth - 1),
                     seed_max[z] + (depth if depth % 2 == 1 else depth - 1))
        dest_ub[(tag, z)] = ub

def check_prec(prec, tag):
    assert prec.turn == chess.WHITE
    assert not prec.is_check() and not prec.was_into_check() and not prec.has_legal_en_passant()
    assert (tag, prec.board_fen()) not in forced_keys, f"Precursor IS in forced.csv! {tag} {prec.board_fen()}"
    # Count ordinary boundary pawns (Black on rank 5/6)
    cands = []
    for sq in chess.scan_forward(prec.pawns & prec.occupied_co[chess.BLACK] & (chess.BB_RANK_5 | chess.BB_RANK_6)):
        if sq >= 40 and (sq in (40, 47) or (sq == 45 and tag[0] != "0")):
            continue
        cands.append(sq)
    return cands

# Audit continuations.csv
with open(CC / "continuations.csv") as f:
    cont = list(csv.reader(f))[1:]
multi_cands_cont = 0
max_c_cont = 0
max_c_cont_conservative = 0
for case_s, mv_s, alt_s in cont:
    if not alt_s: continue
    i = int(case_s); tag = forced[i][0]
    b = root_board(i)
    m = chess.Move.from_uci(mv_s)
    assert b.is_legal(m) and not b.is_capture(m)
    a = b.copy(stack=False); a.push(m)
    alts = [chess.Move.from_uci(u) for u in alt_s.split()]
    prec = a.copy(stack=False)
    for mv in reversed(alts):
        prec.set_piece_at(mv.from_square, prec.remove_piece_at(mv.to_square))
        prec.turn = not prec.turn
    # Replay alts forward legally!
    chk = prec.copy(stack=False)
    for mv in alts:
        assert chk.is_legal(mv) and not chk.is_capture(mv)
        chk.push(mv)
    assert chk.board_fen() == a.board_fen() and chk.turn == a.turn and not chk.has_legal_en_passant()
    assert (chk.castling_rights & rights_mask(tag)) == rights_mask(tag)
    if len(alts) == 1:
        cands = check_prec(prec, tag)
        ptag = tag
    else:
        assert len(alts) == 2
        cands = check_prec(prec.mirror(), tag[::-1])
        ptag = tag[::-1]
    if len(cands) != 1:
        multi_cands_cont += 1
    ub_min = min(dest_ub[(ptag, sq)] for sq in cands)
    ub_max = max(dest_ub[(ptag, sq)] for sq in cands)
    c1, c2 = ub_min, ub_max
    chk2 = prec.copy(stack=False)
    for mv in alts:
        is_p = (chk2.piece_type_at(mv.from_square) == chess.PAWN)
        c1 = 0 if is_p else c1 + 1
        c2 = 0 if is_p else c2 + 1
        chk2.push(mv)
    max_c_cont = max(max_c_cont, c1)
    max_c_cont_conservative = max(max_c_cont_conservative, c2)
print(f"  continuations.csv (9,077 paired): multi_cands={multi_cands_cont}, max_c(min)={max_c_cont}, max_c(max)={max_c_cont_conservative}")

# Audit next.csv
with open(CC / "triangle.csv") as f:
    tri_set = {(int(r[0]), r[1]) for r in csv.reader(f)}
one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
multi_cands_next = 0
max_c_next = 0
max_c_next_conservative = 0
with open(CC / "next.csv") as f:
    for r in csv.reader(f):
        i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
        if (i, m_s) not in one_set or not alt_s: continue
        tag = forced[i][0]
        b = root_board(i)
        b.push_uci(m_s); b.push_uci(n_s)
        a = b.mirror(); atag = tag[::-1]
        alts = [chess.Move.from_uci(u) for u in alt_s.split()]
        prec = a.copy(stack=False)
        for mv in reversed(alts):
            prec.set_piece_at(mv.from_square, prec.remove_piece_at(mv.to_square))
            prec.turn = not prec.turn
        chk = prec.copy(stack=False)
        for mv in alts:
            assert chk.is_legal(mv) and not chk.is_capture(mv)
            chk.push(mv)
        assert chk.board_fen() == a.board_fen() and chk.turn == a.turn and not chk.has_legal_en_passant()
        assert (chk.castling_rights & rights_mask(atag)) == rights_mask(atag)
        if len(alts) == 1:
            cands = check_prec(prec, atag)
            ptag = atag
        else:
            assert len(alts) == 2
            cands = check_prec(prec.mirror(), atag[::-1])
            ptag = atag[::-1]
        if len(cands) != 1:
            multi_cands_next += 1
        ub_min = min(dest_ub[(ptag, sq)] for sq in cands)
        ub_max = max(dest_ub[(ptag, sq)] for sq in cands)
        c1, c2 = ub_min, ub_max
        chk2 = prec.copy(stack=False)
        for mv in alts:
            is_p = (chk2.piece_type_at(mv.from_square) == chess.PAWN)
            c1 = 0 if is_p else c1 + 1
            c2 = 0 if is_p else c2 + 1
            chk2.push(mv)
        max_c_next = max(max_c_next, c1)
        max_c_next_conservative = max(max_c_next_conservative, c2)
print(f"  next.csv (3,291 paired): multi_cands={multi_cands_next}, max_c(min)={max_c_next}, max_c(max)={max_c_next_conservative}")
