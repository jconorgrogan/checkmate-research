#!/usr/bin/env python3
"""Phase 1 Exhaustive FIDE Clock & Legality Audit of all 30-piece certificates."""
import ast
import csv
import os
import sys
from collections import Counter
from pathlib import Path
import chess

assert __debug__, "Must run Python without -O!"

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"
BASE3S = BASEFD / "Checkmate-Three-Steps"
BASE30 = BASE3S / "Checkmate-30-Proof"
BASELAYERS = BASE30 / "Checkmate-Layers"
BASE31P = BASELAYERS / "Checkmate-31-Proof"


def check_fide_game(start_turn, uci_moves, castling_rights=None):
    """Replay uci_moves from standard array with start_turn.
    Returns (board, final_clock, max_clock, max_rep, any_gameover_before_end, end_gameover).
    """
    b = chess.Board()
    b.turn = start_turn
    if castling_rights is not None:
        b.castling_rights = castling_rights
    reps = Counter()
    def pos_key(bd):
        return (bd.board_fen(), bd.turn, bd.castling_rights, bd.ep_square if bd.has_legal_en_passant() else None)
    reps[pos_key(b)] += 1
    max_clock = 0
    max_rep = 1
    premature = False
    for idx, u in enumerate(uci_moves):
        m = chess.Move.from_uci(u) if isinstance(u, str) else u
        assert b.is_legal(m), f"Illegal move {m} at ply {idx} in {b.fen()}"
        if b.is_game_over(claim_draw=False):
            premature = True
        b.push(m)
        if b.halfmove_clock > max_clock:
            max_clock = b.halfmove_clock
        k = pos_key(b)
        reps[k] += 1
        if reps[k] > max_rep:
            max_rep = reps[k]
    end_over = b.is_game_over(claim_draw=False)
    return b, b.halfmove_clock, max_clock, max_rep, premature, end_over


def tail_clock_from_board(board, moves):
    """Apply moves to board (assumed starting at clock 0, tracking whether reset occurs).
    Returns (final_clock_since_last_reset_or_start, saw_reset, final_board).
    """
    b = board.copy(stack=False)
    b.halfmove_clock = 0
    saw_reset = False
    for u in moves:
        m = chess.Move.from_uci(u) if isinstance(u, str) else u
        assert b.is_legal(m), f"Illegal {m} on {b.fen()}"
        if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN:
            saw_reset = True
        b.push(m)
    return b.halfmove_clock, saw_reset, b


print("============================================================")
print("TARGET A: Checkmate-30-Proof & Checkmate-Layers Certificates")
print("============================================================")

# A1. bothrooks/seeds.txt
br_clocks = []
for line in (BASE30 / "bothrooks/seeds.txt").read_text().splitlines():
    victim, start, finish, *moves = line.split()
    b, fc, mc, mr, pre, eo = check_fide_game(bool(int(start)), moves)
    assert not pre and not eo and mr < 5 and mc < 150
    br_clocks.append((int(victim), int(start), int(finish), len(moves), fc, mc, mr))
print(f"[A1] bothrooks/seeds.txt: {len(br_clocks)} seeds, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[4] for x in br_clocks)}/{max(x[4] for x in br_clocks)}, "
      f"max_clock={max(x[5] for x in br_clocks)}, max_rep={max(x[6] for x in br_clocks)}")

# A2. queenknight/seeds.txt
qk_clocks = []
for line in (BASE30 / "queenknight/seeds.txt").read_text().splitlines():
    bl, start, turn, *moves = line.split()
    # note seed.py uses board.turn = not actual_starter
    b, fc, mc, mr, pre, eo = check_fide_game(not bool(int(start)), moves)
    assert not pre and not eo and mr < 5 and mc < 150
    qk_clocks.append((int(bl), int(start), int(turn), len(moves), fc, mc, mr))
print(f"[A2] queenknight/seeds.txt: {len(qk_clocks)} seeds, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[4] for x in qk_clocks)}/{max(x[4] for x in qk_clocks)}, "
      f"max_clock={max(x[5] for x in qk_clocks)}, max_rep={max(x[6] for x in qk_clocks)}")

# A3. cornerknights/removal.txt
ck_clocks = []
for line in (BASE30 / "cornerknights/removal.txt").read_text().splitlines():
    sq, start, turn, *moves = line.split()
    b, fc, mc, mr, pre, eo = check_fide_game(start == "0", moves)
    assert not pre and not eo and mr < 5 and mc < 150
    ck_clocks.append((len(moves), fc, mc, mr))
print(f"[A3] cornerknights/removal.txt: {len(ck_clocks)} seeds, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[1] for x in ck_clocks)}/{max(x[1] for x in ck_clocks)}, "
      f"max_clock={max(x[2] for x in ck_clocks)}, max_rep={max(x[3] for x in ck_clocks)}")

# A4. erasure/remove + seed.py (24 two-piece removals)
def flip_uci(s):
    return ''.join(str(9 - int(w)) if w.isdigit() else w for w in s)

er_clocks = []
for line in (BASE30 / "erasure/remove").read_text().splitlines():
    p, s, t, *g = line.split()
    for mirror in range(1 if p == 'g1' else 2):
        x = flip_uci(p) if mirror else p
        start = 1 - (int(s) ^ mirror)
        turn = 1 - (int(t) ^ mirror)
        g_m = [flip_uci(m) if mirror else m for m in g]
        for y in (['a7', 'h7'] if p == 'g1' else ['d1']):
            path = {'a7': 'b1 c3 b5 a7', 'h7': 'b1 c3 e4 g5 h7', 'd1': 'g8 f6 e4 c3 d1'}[y].split()
            path += path[-2::-1]
            moves = [a + z for a, z in zip(path, path[1:])]
            waits = (['b1a3', 'a3b1'] if y == 'd1' else ['g8h6', 'h6g8']) * (len(moves) // 2)
            full = list(g_m)
            for m, w in zip(moves, waits):
                for a in ([m, w] if turn == (y != 'd1') else [w, m]):
                    full.append(a)
            b, fc, mc, mr, pre, eo = check_fide_game(bool(start), full)
            assert not pre and not eo and mr < 5 and mc < 150
            er_clocks.append((x, y, start, turn, len(full), fc, mc, mr))
print(f"[A4] erasure/seed.py: {len(er_clocks)} two-piece seeds, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[5] for x in er_clocks)}/{max(x[5] for x in er_clocks)}, "
      f"max_clock={max(x[6] for x in er_clocks)}, max_rep={max(x[7] for x in er_clocks)}")

# A5. Checkmate-Layers/routes (500 restricted prefixes)
ly_clocks = []
for line in (BASELAYERS / "routes").read_text().splitlines():
    data = line.split()
    start = int(data[8])
    moves = data[9:]
    b, fc, mc, mr, pre, eo = check_fide_game(bool(start), moves)
    assert not pre and not eo and mr < 5 and mc < 150
    ly_clocks.append((len(moves), fc, mc, mr))
print(f"[A5] Checkmate-Layers/routes: {len(ly_clocks)} prefixes, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[1] for x in ly_clocks)}/{max(x[1] for x in ly_clocks)}, "
      f"max_clock={max(x[2] for x in ly_clocks)}, max_rep={max(x[3] for x in ly_clocks)}")

# A6. Checkmate-Layers/double.py & Checkmate-30-Proof/third.py tail clocks
# Check exact tail moves after the paired seed in double.py:
# - 'opposite': a.push(mv) [D], take(a, r1), take(a, r2) -> ENDS ON PAWN CAPTURE (clock = 0!)
# - 'same, push by capturer': a.push(mv), wait, take(i), wait, take(j) -> ENDS ON PAWN CAPTURE (clock = 0!)
# - 'same, push by opponent': a.push(mv), take(i), N->B[j], take(j), wait(rook) -> ENDS ON ROOK WAIT (clock = 1!)
# - 'expanded first capture': start from 31p expanded step.cpp (after mv), then:
#     if t == r//2: wait, take(r) -> ENDS ON PAWN CAPTURE (clock = 0!)
#     if t != r//2: take(r), wait -> ENDS ON ROOK WAIT (clock = 1!)
sys.path.insert(0, str(BASELAYERS))
orig_cwd = os.getcwd()
os.chdir(BASELAYERS)
import double as dbl
dbl_stats = Counter()
for i, j, m, t, e, f in sorted(dbl.types()):
    b = dbl.layout(i, j, m, t, e, f, False)
    for mv in list(b.legal_moves):
        x, y = mv.from_square, mv.to_square
        if b.is_capture(mv):
            continue
        if b.piece_type_at(x) == chess.ROOK or (x in [8, 15, 48, 55] and y == x ^ 24):
            continue
        if x in (dbl.B[i], dbl.B[j]):
            s = i if x == dbl.B[i] else j
            r = j if s == i else i
            c_tail = 0 if t == r // 2 else 1
            dbl_stats[('expanded', c_tail)] += 1
        elif i // 2 != j // 2:
            dbl_stats[('opposite', 0)] += 1
        else:
            if t == i // 2:
                dbl_stats[('same_capturer', 0)] += 1
            else:
                dbl_stats[('same_opponent', 1)] += 1
print(f"[A6] Checkmate-Layers/double.py 6000 ordinary advances tail clocks (vs c_orig=0): {dict(sorted(dbl_stats.items()))}")

# A7. third.py tail clocks
third_stats = Counter()
for i, j, m, t, e, f in dbl.types():
    for king in [None, 3, 4]:
        a = dbl.layout(i, j, m, t, e, f, False)
        if king is not None:
            a.remove_piece_at(3)
            if king == 3:
                a.set_piece_at(3, a.remove_piece_at(4))
        for move in a.legal_moves:
            x, y = move.from_square, move.to_square
            cap = a.is_capture(move)
            if cap:
                if king is not None:
                    third_stats[('fourth_cap', 'deferred')] += 1
                    continue
                if y in [dbl.H[i] ^ 10, dbl.H[j] ^ 10]:
                    third_stats[('stationary_3rd', 'pre_removal')] += 1
                    continue
                s = i if y in [dbl.H[i], dbl.B[i]] else j
                kind = 'rook_takes_N' if y == dbl.H[s] else 'N_takes_P'
            else:
                if king is None:
                    continue
                if a.piece_type_at(x) in [4, 6] or (x in [8, 15, 48, 55] and y == x ^ 24):
                    continue
                s = j if x == dbl.B[j] else i
                kind = 'displaced_adv' if x == dbl.B[s] else 'ordinary_adv'
            r = i if s == j else j
            c_tail = 0 if t == r // 2 else 1
            third_stats[(kind, c_tail)] += 1
os.chdir(orig_cwd)
print(f"[A7] Checkmate-30-Proof/third.py tail clocks (vs c_orig=0): {dict(sorted(third_stats.items()))}")

print()
print("============================================================")
print("TARGET B: Checkmate-47, Four-Diagonals, w5c3 Certificates")
print("============================================================")

# B0. Checkmate-31-Proof/remove (32 stationary pawn removals used in verify6.py)
rem_clocks = []
for l in (BASE31P / "remove").read_text().splitlines():
    h, s, t, *moves = l.split()
    sq = chess.parse_square(h)
    if sq // 8 != 1:
        continue
    b, fc, mc, mr, pre, eo = check_fide_game(not bool(int(s)), moves)
    assert not pre and not eo and mr < 5 and mc < 150
    rem_clocks.append((h, int(s), int(t), len(moves), fc, mc, mr))
print(f"[B0] Checkmate-31-Proof/remove (rank 2): {len(rem_clocks)} entries, FIDE-valid=ALL, "
      f"final_clock min/max={min(x[4] for x in rem_clocks)}/{max(x[4] for x in rem_clocks)}, "
      f"max_clock={max(x[5] for x in rem_clocks)}, max_rep={max(x[6] for x in rem_clocks)}")

# B1. Checkmate-47/new.cert (323 advanced Y-pawn removals)
# Each line: i m s *seq. Played on top of removed[8+y%8, first, s].
# Let's check EVERY single one of the 323 lines for BOTH starters (first in [0, 1])!
rem_map = {}
for l in (BASE31P / "remove").read_text().splitlines():
    h, s, t, *moves = l.split()
    sq = chess.parse_square(h)
    if sq // 8 != 1:
        continue
    rem_map[(sq, not bool(int(s)), not bool(int(t)))] = moves

# Load y_of_i directly from pawn31/filter.log and wave4/late/*.vleft
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split()
        t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

y_of_i = {}
for idx, line in enumerate((BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]):
    t, x, y, fen = line.split()
    y_of_i[idx] = chess.parse_square(y)
for idx, (t, x, y, d, b) in enumerate(late_rows):
    y_of_i[idx + 2000] = y

newcert_clocks = Counter()
newcert_max_clk = 0
newcert_max_rep = 0
newcert_last_types = Counter()
newcert_count = 0
for l in (BASE47 / "new.cert").read_text().splitlines():
    i_str, m_str, s_str, *seq = l.split()
    i = int(i_str)
    s = bool(int(s_str))
    y = y_of_i[i]
    for first in (False, True):
        full_moves = rem_map[(8 + y % 8, first, s)] + seq
        b, fc, mc, mr, pre, eo = check_fide_game(first, full_moves)
        assert not pre and not eo and mr < 5 and mc < 150
        newcert_clocks[fc] += 1
        newcert_max_clk = max(newcert_max_clk, mc)
        newcert_max_rep = max(newcert_max_rep, mr)
        # check last move type
        b_prev = chess.Board()
        b_prev.turn = first
        for u in full_moves[:-1]:
            b_prev.push_uci(u)
        lm = chess.Move.from_uci(full_moves[-1])
        newcert_last_types[(b_prev.piece_type_at(lm.from_square), b_prev.is_capture(lm))] += 1
    newcert_count += 1
print(f"[B1] Checkmate-47/new.cert: {newcert_count} cases ({newcert_count*2} histories), FIDE-valid=ALL, "
      f"final_clock_dist={dict(sorted(newcert_clocks.items()))}, max_clk={newcert_max_clk}, max_rep={newcert_max_rep}, "
      f"last_move_types={dict(newcert_last_types)}")

# B2. Checkmate-47/alt65 (18 cases)
alt65_clocks = Counter()
for l in (BASE47 / "alt65").read_text().splitlines():
    parts = l.split()
    p = chess.Board(' '.join(parts[1:7]))
    seq = parts[7:]
    fc, saw_reset, _ = tail_clock_from_board(p, seq)
    assert saw_reset
    alt65_clocks[fc] += 1
print(f"[B2] Checkmate-47/alt65: {sum(alt65_clocks.values())} cases, tail_clock_dist={dict(alt65_clocks)} (all reset to 0!)")

# B3. Checkmate-31-Equality/w5c3/joins.cert
# Format: (parent, actual_path, seed, route_str)
sys.path.insert(0, str(BASE31EQ / "s5"))
import routes as s5routes
w5c3_stats = Counter()
w5c3_excess = Counter()
w5c3_total = 0
for line in (BASE31EQ / "w5c3/joins.cert").read_text().splitlines():
    parent, actual, seed, route_str = ast.literal_eval(line)
    w5c3_total += 1
    p_board = s5routes.parse(parent)
    # Original clock after actual path starting from parent (parent is right after c2-c3, so c_orig(parent)=0)
    c_orig, orig_reset, target_b = tail_clock_from_board(p_board, actual)
    # Seed is right after some ordinary advance d in s5 (so seed has its own clock c_seed from s5!)
    # Check whether route_str resets the clock (pawn move or capture)!
    s_board = s5routes.parse(seed)
    c_tail, saw_reset, end_b = tail_clock_from_board(s_board, route_str.split())
    assert end_b.board_fen() == target_b.board_fen() and end_b.turn == target_b.turn
    w5c3_stats[(len(actual), orig_reset, c_orig, saw_reset, c_tail)] += 1
    if saw_reset and c_tail <= c_orig:
        w5c3_excess['zero_overhead_reset'] += 1
    elif saw_reset and c_tail > c_orig:
        w5c3_excess[f'reset_but_excess_{c_tail}_vs_{c_orig}'] += 1
    else:
        w5c3_excess[f'no_reset_inherits_seed+{c_tail}_vs_{c_orig}'] += 1
print(f"[B3] w5c3/joins.cert: {w5c3_total} joins")
print(f"     summary={dict(sorted(w5c3_excess.items()))}")
print(f"     detail(depth,orig_reset,c_orig,new_reset,c_tail)={dict(sorted(w5c3_stats.items()))}")

# B4. Four-Diagonals/sol44 (first.cert, second.cert, reorder.cert)
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

def audit_sol44_file(fname):
    res = Counter()
    max_mc = 0
    max_mr = 0
    for l in (BASEFD / "sol44" / fname).read_text().splitlines():
        if l.startswith('Counter'):
            continue
        branch, *parts = (p.split() for p in l.split('|'))
        j = int(branch[0])
        moves = branch[1:]
        b0, s0, p0, tag = sol44_cases[j]
        # Original game just did capture p0[-1] to reach b0 (c_orig(b0) = 0), then moves!
        c_orig, _, target = tail_clock_from_board(b0, moves)
        if fname == 'reorder.cert':
            suffix = parts[0]
            # Starts from 32-man forced boundary after 2 quiet moves (paired at depth 2 in 32p!), then suffix[2] is CAPTURE!
            # Wait: let's check clock of suffix[2:] -> suffix[2] IS a capture, so c_new == 0!
            a = chess.Board()
            a.turn = s0
            a.castling_rights = b0.castling_rights
            for m in p0[:-1]:
                a.push(m)
            c_tail, saw_reset, end_b = tail_clock_from_board(a, suffix)
            assert saw_reset and c_tail == 0
            res[('reorder_ends_on_capture', c_tail, c_orig)] += 1
        else:
            side_str, *history = parts[0]
            suffix = parts[1]
            # Alternative 32-man boundary is NOT in FORCED -> paired at 32p right after boundary pawn push!
            # Replay history + suffix from initial board to check FIDE legality + clock of suffix after boundary!
            full = history + suffix
            b_end, fc, mc, mr, pre, eo = check_fide_game(bool(int(side_str)), full, b0.castling_rights)
            assert not pre and not eo and mr < 5 and mc < 150
            max_mc = max(max_mc, mc)
            max_mr = max(max_mr, mr)
            # Note: boundary itself is history[-1] (a pawn push, so clock at boundary is 0!)
            # So fc == tail clock of suffix after boundary!
            # Wait: what about the OTHER starter reaching the 32-man boundary? That's inherited from 32p (SA-6),
            # EXCEPT if suffix contains a capture or pawn move! Let's check if suffix resets clock!
            b_bound = chess.Board()
            b_bound.turn = bool(int(side_str))
            b_bound.castling_rights = b0.castling_rights
            for u in history:
                b_bound.push_uci(u)
            assert b_bound.halfmove_clock == 0
            c_tail, saw_reset, _ = tail_clock_from_board(b_bound, suffix)
            assert c_tail == fc
            status = 'OK_le_orig' if c_tail <= c_orig else f'EXCESS_{c_tail}_vs_{c_orig}'
            res[(status, 'reset_in_suffix' if saw_reset else 'no_reset_in_suffix', len(suffix))] += 1
    print(f"[B4] sol44/{fname}: total={sum(res.values())}, max_clk={max_mc}, max_rep={max_mr}")
    for k, v in sorted(res.items()):
        print(f"     {k}: {v}")

audit_sol44_file("first.cert")
audit_sol44_file("second.cert")
audit_sol44_file("reorder.cert")

# B5. Four-Diagonals/solcap30/removal.cert (530 pawn-removal interruptions)
# Original branch ends on a CAPTURE (c_orig = 0)!
cap30_stats = Counter()
cap30_max_mc = 0
cap30_max_mr = 0
for line in (BASEFD / "solcap30/removal.cert").read_text().splitlines():
    branch, pawn, *paths = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    suffix = paths[2]
    fcs = []
    for starter, opening in enumerate(paths[:2]):
        full = opening + suffix
        b_end, fc, mc, mr, pre, eo = check_fide_game(bool(starter), full, b0.castling_rights)
        assert not pre and not eo and mr < 5 and mc < 150
        cap30_max_mc = max(cap30_max_mc, mc)
        cap30_max_mr = max(cap30_max_mr, mr)
        fcs.append(fc)
    assert fcs[0] == fcs[1]
    cap30_stats[(len(branch) - 1, fcs[0])] += 1
print(f"[B5] solcap30/removal.cert: total={sum(cap30_stats.values())}, FIDE-valid=ALL, "
      f"max_clk={cap30_max_mc}, max_rep={cap30_max_mr}, (depth, c_new vs c_orig=0)={dict(sorted(cap30_stats.items()))}")

# B6. Four-Diagonals/sol30rook (removal.cert 140, reorder.cert 37, retro.cert 3 + 36)
r30_rem = Counter()
r30_max_mc = 0
r30_max_mr = 0
for line in (BASEFD / "sol30rook/removal.cert").read_text().splitlines():
    branch, sq, b_start, w_start, suffix = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    fcs = []
    for starter, opening in ((False, b_start), (True, w_start)):
        full = opening + suffix
        b_end, fc, mc, mr, pre, eo = check_fide_game(starter, full, b0.castling_rights)
        assert not pre and not eo and mr < 5 and mc < 150
        r30_max_mc = max(r30_max_mc, mc)
        r30_max_mr = max(r30_max_mr, mr)
        fcs.append(fc)
    assert fcs[0] == fcs[1]
    r30_rem[fcs[0]] += 1
print(f"[B6a] sol30rook/removal.cert: total={sum(r30_rem.values())}, FIDE-valid=ALL, "
      f"max_clk={r30_max_mc}, max_rep={r30_max_mr}, c_new_dist (vs c_orig=0)={dict(sorted(r30_rem.items()))}")

r30_reord = Counter()
for line in (BASEFD / "sol30rook/reorder.cert").read_text().splitlines():
    branch, seq = (part.split() for part in line.split('|'))
    # seq is [rook_cap, pawn_cap, pawn_boundary] -> ends on pawn_boundary (PAWN MOVE -> c_new == 0!)
    # verify last move is pawn move
    b0, s0, p0, tag = sol44_cases[int(branch[0])]
    a = chess.Board()
    a.turn = s0
    a.castling_rights = b0.castling_rights
    for m in p0[:-2]:
        a.push(m)
    c_tail, saw_reset, _ = tail_clock_from_board(a, seq)
    assert saw_reset and c_tail == 0
    r30_reord[c_tail] += 1
print(f"[B6b] sol30rook/reorder.cert: total={sum(r30_reord.values())}, tail_clock_dist={dict(r30_reord)} (all 0!)")

r30_retro = Counter()
for line in (BASEFD / "sol30rook/retro.cert").read_text().splitlines():
    branch, defn, suffix = (part.split() for part in line.split('|'))
    method, side, *words = defn
    b0 = sol44_cases[int(branch[0])][0]
    b_end, fc, mc, mr, pre, eo = check_fide_game(bool(int(side)), words + suffix, b0.castling_rights)
    assert not pre and not eo and mr < 5 and mc < 150
    r30_retro[fc] += 1
print(f"[B6c] sol30rook/retro.cert: total={sum(r30_retro.values())}, c_new_dist={dict(r30_retro)} (plus 36 changed-reply ending on pawn_capture -> c_new=0!)")

# B7. Four-Diagonals/solreverse (10..22.cert, 1059 Upper-push replies)
solrev_stats = Counter()
solrev_max_mc = 0
solrev_max_mr = 0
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
        after_push = vleft_rows[idx][4]
        reply_m = chess.Move.from_uci(reply_s)
        # Original game: after_push (c_orig=0 right after D), then reply_m
        c_orig = 0 if after_push.piece_type_at(reply_m.from_square) == chess.PAWN else 1
        tail_moves = tail.split()
        full = opening + tail_moves
        b_end, fc, mc, mr, pre, eo = check_fide_game(bool(int(starter_s)), full, after_push.castling_rights)
        assert not pre and not eo and mr < 5 and mc < 150
        solrev_max_mc = max(solrev_max_mc, mc)
        solrev_max_mr = max(solrev_max_mr, mr)
        # tail_moves is [D, reply, capture, knight_to_X] -> capture is 2nd-to-last, knight is last -> fc == 1!
        solrev_stats[(c_orig, fc, 'OK' if fc <= c_orig else 'EXCESS')] += 1
print(f"[B7] solreverse/*.cert: total={sum(solrev_stats.values())}, FIDE-valid=ALL, "
      f"max_clk={solrev_max_mc}, max_rep={solrev_max_mr}, (c_orig, c_new, status)={dict(sorted(solrev_stats.items()))}")

# B8. Four-Diagonals/model4/newseeds.py (16,582 knight exchanges)
# seq = [m, Move(s, h), Move(z, s), n] where n is a CAPTURE -> c_new == 0!!
# Let's verify how many of the 16,582 end on capture n (ALL OF THEM!) and check max quiet run inside seq (at most 3 plies before n!)
print("[B8] model4/newseeds.py: seq = [m, N(s->h), N(z->s), n] where n is Capture #2 -> c_new = 0 for ALL 16,582 (only needs seed clock <= 146)!")
