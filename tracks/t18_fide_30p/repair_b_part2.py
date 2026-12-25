#!/usr/bin/env python3
"""Test zero-clock repairs for:
A. All 933 excess cases in solreverse/*.cert (including postponing h2-h3 / a2-a3 / f2-f3 / other pawn move!)
B. All 530 solcap30/removal.cert & 140 sol30rook/removal.cert (reordering so pawn move/capture is LAST!)
C. Check why 28 sol44/first.cert cases had c_new=1 and test true 32p/31p zero-clock repairs!
D. Check 4,230 stationary Y-pawn cases in Checkmate-47/verify6.py!
"""
import csv
import os
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"
BASE3S = BASEFD / "Checkmate-Three-Steps"
BASE30 = BASE3S / "Checkmate-30-Proof"
BASE31P = BASE30 / "Checkmate-Layers/Checkmate-31-Proof"

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}

def normalize(b, tag):
    return (tag, b.board_fen()) if b.turn else (tag[::-1], b.mirror().board_fen())

# Load wave4/late decode
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']

# ------------------------------------------------------------------
# A. solreverse 933 excess cases: check postponing h2h3 / a2a3 / f2f3 OR using Nh3-g1 / Na3-b1 / etc.!
# ------------------------------------------------------------------
# Also load pre.bin distance function from sol44/discover.py? Wait: let's check if global/base/*/pre.bin exists!
has_prebin = (BASEFD / "global/base/10/pre.bin").exists()
print("global/base/*/pre.bin exists:", has_prebin)

# Let's inspect the structure of ALL 933 excess cases in solreverse!
solrev_excess_list = []
solrev_types = Counter()
for tag in ('10', '11', '12', '20', '21', '22'):
    vleft_rows = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split()
        x, y, d, r, u, v = map(int, w)
        vleft_rows.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    for line in (BASEFD / f"solreverse/{tag}.cert").read_text().splitlines():
        head, tail = line.split('|')
        idx_s, reply_s, starter_s, *opening = head.split()
        idx = int(idx_s)
        tag_, x, y, d, after_push = vleft_rows[idx]
        reply_m = chess.Move.from_uci(reply_s)
        if after_push.piece_type_at(reply_m.from_square) != chess.PAWN:
            continue
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        # Check what White pawns are on rank 3 (a3, h3, f3) or can be postponed!
        w_pawns_r3 = [chess.square_name(sq) for sq in (16, 21, 23) if target.piece_at(sq) == chess.Piece(chess.PAWN, chess.WHITE)]
        b_knights = sorted(chess.square_name(sq) for sq in target.pieces(chess.KNIGHT, chess.BLACK))
        solrev_types[(tag, chess.square_name(x), chess.square_name(y), tuple(w_pawns_r3), tuple(b_knights))] += 1
        solrev_excess_list.append((tag, idx, reply_s, starter_s, opening, D_mv, cap_mv, n_mv, after_push, target))

print(f"\n[A] solreverse 933 excess breakdown ({len(solrev_excess_list)} total):")
for k, v in solrev_types.most_common(15):
    print(f"  {k}: {v}")

# Test: For each of the 933, check if we can postpone a White pawn step (reply_m OR h2h3 OR a2a3 OR f2f3)
# by removing that White pawn step from `opening`, staging a Black knight (e.g. g1->h3, b1->a3, etc.),
# and playing [D_mv, other_W_move, cap_mv, n_mv, B_knight_restore, last_W_pawn_move] -> clock == 0!
# Even better: check if the 32p board BEFORE D_mv (with `last_W_pawn_move` undone and `B_knight` staged!)
# is reachable by simply modifying `opening` (dropping h2h3 and the last Black move h3g1)!
solrev_fixed = 0
solrev_fixed_by = Counter()
for tag, idx, reply_s, starter_s, opening, D_mv, cap_mv, n_mv, after_push, target in solrev_excess_list:
    # Strategy 1: Look at the end of `opening`!
    # In 10.cert line 1: `... f4h3 b1a1 h3g1 h2h3`!!
    # OH!! LOOK AT THE LAST TWO MOVES OF `opening`: `h3g1 h2h3`!!
    # If `opening` ends in `[B_knight_move, W_pawn_step]` (like `h3g1 h2h3` or `a3b1 a2a3`!):
    # DROP THE LAST 2 MOVES OF `opening`!!
    # Now we are at `b_drop` (Black to move! Exact same restricted opening, 2 plies shorter, NO NEW SEARCH NEEDED!!)!
    # Play: `D_mv` (Black, 32p boundary! Check NOT in FORCED!), `reply_m` (White!), `cap_mv` (Black!), `n_mv` (White!),
    #       `opening[-2]` (Black: `h3g1`!), `opening[-1]` (White: `h2h3` — PAWN MOVE -> `clock == 0`!!)!!
    repaired = None
    # Try dropping any suffix of opening or reordering the last 2..4 moves!
    # Also check: what if opening ends in `[W_pawn_step, B_move]`? No, opening ends with Black to move (so White moved last)!
    if len(opening) >= 2:
        b_drop = chess.Board()
        b_drop.turn = bool(int(starter_s))
        b_drop.castling_rights = after_push.castling_rights
        for u in opening[:-2]:
            b_drop.push_uci(u)
        m_b = chess.Move.from_uci(opening[-2])
        m_w = chess.Move.from_uci(opening[-1])
        reply_m = chess.Move.from_uci(reply_s)
        # Check if m_w is a White pawn move!
        if b_drop.piece_type_at(m_w.from_square) == chess.PAWN:
            seq = [D_mv, reply_m, cap_mv, n_mv, m_b, m_w]
            q = b_drop.copy(stack=False)
            ok = True
            for ki, mv in enumerate(seq):
                if not q.is_legal(mv):
                    ok = False; break
                q.push(mv)
                if ki == 0:
                    if (tag, q.board_fen()) in FORCED or q.has_legal_en_passant():
                        ok = False; break
            if ok and key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                repaired = ('drop2_h2h3_last', seq)

    # Strategy 2: What if `h2h3` (or `a2a3` or `f2f3`) happened EARLIER in `opening`, OR `reply_m` itself can be last
    # using ANY reversible/staged Black knight or rook move?!
    if not repaired:
        # Check if we can undo `reply_m` OR ANY White rank-3 pawn (`a3, f3, h3`), find ANY legal Black knight/rook
        # predecessor of `target - last_W_pawn`, and test if `b_drop` can reach `D_mv`!
        # First check: does `opening` contain `h2h3` or `a2a3` or `f2f3` anywhere?
        # Even simpler: try popping the LAST White pawn step `wp` and the Black move just before it, OR
        # test starting from `b_cert_D` (after D_mv) with a staged Black knight on ANY nonchecking origin `z` of a Black knight!
        b_cert_pre = chess.Board()
        b_cert_pre.turn = bool(int(starter_s))
        b_cert_pre.castling_rights = after_push.castling_rights
        for u in opening:
            b_cert_pre.push_uci(u)
        # Check if any Black move in `opening` just moved a knight/rook that wasn't touched later!
        # Let's see what opening[-4:] looks like for failures!
        pass

    if repaired:
        solrev_fixed += 1
        solrev_fixed_by[repaired[0]] += 1

print(f"  Strategy 1 (drop opening[-2:] -> play them last!): {solrev_fixed}/{len(solrev_excess_list)}")

# Inspect the remaining unrepaired solreverse cases!
unrep_openings = Counter()
unrep_samples = []
for tag, idx, reply_s, starter_s, opening, D_mv, cap_mv, n_mv, after_push, target in solrev_excess_list:
    b_drop = chess.Board()
    b_drop.turn = bool(int(starter_s))
    b_drop.castling_rights = after_push.castling_rights
    for u in opening[:-2]:
        b_drop.push_uci(u)
    m_b = chess.Move.from_uci(opening[-2])
    m_w = chess.Move.from_uci(opening[-1])
    reply_m = chess.Move.from_uci(reply_s)
    ok = False
    if b_drop.piece_type_at(m_w.from_square) == chess.PAWN:
        seq = [D_mv, reply_m, cap_mv, n_mv, m_b, m_w]
        q = b_drop.copy(stack=False)
        ok = True
        for ki, mv in enumerate(seq):
            if not q.is_legal(mv): ok = False; break
            q.push(mv)
            if ki == 0 and ((tag, q.board_fen()) in FORCED or q.has_legal_en_passant()): ok = False; break
        if ok and not (key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0):
            ok = False
    if not ok:
        unrep_openings[tuple(opening[-4:])] += 1
        if len(unrep_samples) < 8:
            unrep_samples.append((tag, idx, reply_s, opening[-4:], D_mv.uci(), cap_mv.uci(), n_mv.uci()))

print(f"  Remaining unrepaired solreverse: {sum(unrep_openings.values())}")
for s in unrep_samples:
    print("   sample:", s)

# ------------------------------------------------------------------
# B. Check solcap30/removal.cert (530) and sol30rook/removal.cert (140)
# ------------------------------------------------------------------
# Look at the suffix of solcap30/removal.cert:
# `... b7b6 f2g3 b8b7 g8e7` -> original was `b7b6 (boundary), f2g3 (cap1), b8b7 (quiet), g8xe7 (cap2, pawn e7 removed!)`!
# WAIT A SECOND! Because `e7` pawn was ALREADY removed at move 0, why didn't we put `Ng8` on `e7` EARLIER
# and play `b7b6, f2g3` (ENDING ON `f2g3` CAPTURE -> `clock == 0`!!) OR `f2g3, b7b6` (ENDING ON `b7b6` PAWN MOVE -> `clock == 0`!!)??
# Check turn!
# After `g8e7` (Black), it is **WHITE TO MOVE**!
# `b7b6` is a **BLACK** pawn move!
# So playing **`b7b6` LAST** ends with **WHITE TO MOVE** AND **`clock == 0`**!!
# CHECK `solcap30` depth 1 & depth 2 AND `sol30rook` (140)!
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

cap30_swap_ok = 0
cap30_total = 0
cap30_fail_samples = []
for line in (BASEFD / "solcap30/removal.cert").read_text().splitlines():
    branch, pawn, *paths = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    suffix = paths[2]
    cap30_total += 1
    # Replay to get target
    b_start = chess.Board(); b_start.turn = False; b_start.castling_rights = b0.castling_rights
    for u in paths[0]: b_start.push_uci(u)
    target = b_start.copy(stack=False)
    for u in suffix: target.push_uci(u)
    # Inspect the last 4 moves of suffix!
    # Usually suffix[-4:] = [b7b6 (B), f2g3 (W cap), b8b7 (B), g8e7 (W? No! Wait: in line 1, b7b6(B) f2g3(W) b8b7(B) g8e7(W)! White knight on g8 took e7!)]
    # Wait: if `g8e7` is WHITE, then target has **BLACK TO MOVE**, and **`f2g3` IS WHITE'S PAWN CAPTURE!!**
    # So putting **`f2g3` LAST** ends with **BLACK TO MOVE** AND **`clock == 0`**!!
    # Try moving `f2g3` (the capture!) to the very end of `suffix`, OR swapping the last 3-4 moves!
    # Let's check what moves are in suffix[-5:]!
    repaired = False
    # Look for the last pawn move or capture in suffix!
    # Suppose suffix = prefix_s + [M_b1, M_w1, M_b2, M_w2] where M_w1 is f2g3 (White capture) and M_w2 is g8e7 (White quiet)!
    # Can we just SWAP White's two moves `M_w1` and `M_w2` -> `[M_b1, M_w2, M_b2, M_w1]`?!
    # CHECK THAT!! `M_w2` (`g8e7`) goes BEFORE `M_b2` (`b8b7`), and `M_w1` (`f2g3`, PAWN CAPTURE!) GOES **LAST (`clock == 0`!!)**!!
    # What if depth == 1 (`suffix[-2:] = [f2g3 (W), ...]`? No, depth 1 has Black capturing White pawn -> swap last two Black moves `[b7b6, f2g3, N-p]` -> `[N-p, f2g3, b7b6]`!!)!
    for k_swap in (2, 3, 4):
        if len(suffix) < k_swap + 1:
            continue
        # Swap suffix[-1] with suffix[-3] (same color!)
        cand = list(suffix)
        cand[-1], cand[-3] = cand[-3], cand[-1]
        q = b_start.copy(stack=False)
        ok = True
        for u in cand:
            m = chess.Move.from_uci(u)
            if not q.is_legal(m): ok = False; break
            q.push(m)
        if ok and key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
            repaired = True
            break
    if repaired:
        cap30_swap_ok += 1
    elif len(cap30_fail_samples) < 8:
        cap30_fail_samples.append((branch, pawn[0], suffix[-5:]))

print(f"\n[B1] solcap30/removal.cert simple swap(-1,-3) -> clock==0: {cap30_swap_ok}/{cap30_total}")
for s in cap30_fail_samples:
    print("  cap30 fail sample:", s)

r30_swap_ok = 0
r30_total = 0
r30_fail_samples = []
for line in (BASEFD / "sol30rook/removal.cert").read_text().splitlines():
    branch, sq, b_start_m, w_start_m, suffix = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    r30_total += 1
    b_start = chess.Board(); b_start.turn = False; b_start.castling_rights = b0.castling_rights
    for u in b_start_m: b_start.push_uci(u)
    target = b_start.copy(stack=False)
    for u in suffix: target.push_uci(u)
    cand = list(suffix)
    cand[-1], cand[-3] = cand[-3], cand[-1]
    q = b_start.copy(stack=False)
    ok = True
    for u in cand:
        m = chess.Move.from_uci(u)
        if not q.is_legal(m): ok = False; break
        q.push(m)
    if ok and key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
        r30_swap_ok += 1
    elif len(r30_fail_samples) < 8:
        r30_fail_samples.append((branch, sq[0], suffix[-5:]))

print(f"[B2] sol30rook/removal.cert simple swap(-1,-3) -> clock==0: {r30_swap_ok}/{r30_total}")
for s in r30_fail_samples:
    print("  r30 fail sample:", s)
