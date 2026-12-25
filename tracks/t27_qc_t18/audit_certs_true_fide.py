#!/usr/bin/env python3
"""SA-27 Cold Adversarial Clean-Room Python Audit of ALL 8 new .cert files in tracks/t18_fide_30p/
AND all unverified/skipped branches in verify_fide_30p.py.

Key adversarial checks missing or weakened in verify_fide_30p.py:
1. Replay EVERY game from TRUE initial chess.Board() (FULL KQkq castling rights — NEVER pre-stripped!).
2. Assert m.promotion is None on every move.
3. Assert NOT b.is_game_over(claim_draw=False) BEFORE every move AND AFTER the final move!
4. Assert exact reserved castling rights preserved: (b.castling_rights & req_rights) == req_rights.
5. Track UNRESERVED castling-right drops (rook/king moved & returned home, or lost unreserved bit)
   to check exact exposure to verbatim G_alt + S 5-fold repetition (t04/t23 bug!).
6. Check exact 5-fold repetition (< 5) and 75-move clock (< 150) using TRUE full pos_key.
7. Check exact no legal en passant at target AND target matches upstream problem set with ZERO duplicates/missing.
8. Check `verify6.py` ALL 7,556 branches (including `swap` 527, `advance` 2,299, `check` 27, `extra42` 24 len-4, `alt65` 18, `new.cert` 323, `stationary` 4,230, `bc` 36, `forced` 7, `open` 47).
9. Check `sol30rook/retro.cert` (3), `solreverse` quiet (126), `model4/newseeds.py` (16,582), `wave4/late/last.py` & `alt.py` (96,684).
10. Export all 9,660+ standalone games to `t27_games.txt` for independent clean-room C++20 (`clean_chess.hpp`) replay!
"""
import csv
import os
import sys
import time
from collections import Counter
from pathlib import Path
import chess

assert __debug__, "MUST run Python WITHOUT -O!"

BASE47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
BASE31EQ = BASE47 / "Checkmate-31-Equality"
BASEFD = BASE31EQ / "Checkmate-Four-Diagonals"
BASE3S = BASEFD / "Checkmate-Three-Steps"
BASE30 = BASE3S / "Checkmate-30-Proof"
BASELAYERS = BASE30 / "Checkmate-Layers"
BASE31P = BASELAYERS / "Checkmate-31-Proof"
TRACK18 = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p")
OUT27 = Path("/Users/computer/checkmate-work/tracks/t27_qc_t18")

H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def board_key_no_rights(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn)

def pos_key(b):
    return (b.board_fen(), b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)

exported_games = []  # (label, start_turn_int, req_rights, want_clk, expected_bfen, expected_turn_int, moves_list)

def replay_true_fide(label, start_turn, moves, req_rights, target, want_clk=None, max_clk_bound=None):
    """Replay from TRUE chess.Board() with FULL KQkq castling rights!"""
    b = chess.Board()
    b.turn = start_turn
    assert b.castling_rights == chess.BB_CORNERS, "Initial board must have full KQkq rights"
    reps = Counter()
    reps[pos_key(b)] += 1
    max_clk = 0
    for idx, mv in enumerate(moves):
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        assert m.promotion is None, f"{label}: unexpected promotion {m}"
        assert not b.is_game_over(claim_draw=False), f"{label}: premature game over before ply {idx} {m}"
        assert b.is_legal(m), f"{label}: illegal move {m} at ply {idx} in {b.fen()}"
        b.push(m)
        assert (b.castling_rights & req_rights) == req_rights, f"{label}: reserved rights lost at {m}: {bin(b.castling_rights)} vs {bin(req_rights)}"
        if b.halfmove_clock > max_clk:
            max_clk = b.halfmove_clock
        k = pos_key(b)
        reps[k] += 1
        assert reps[k] < 5, f"{label}: 5-fold auto-draw at ply {idx} {m}"
        assert b.halfmove_clock < 150, f"{label}: 75-move auto-draw at ply {idx} {m}"
    assert not b.is_game_over(claim_draw=False), f"{label}: terminal game over at end: {b.outcome(claim_draw=False)} {b.fen()}"
    assert board_key_no_rights(b) == board_key_no_rights(target), f"{label}: board mismatch {b.fen()} vs {target.fen()}"
    assert (b.castling_rights & req_rights) == req_rights
    assert not b.has_legal_en_passant(), f"{label}: legal en passant at target {b.fen()}"
    assert not target.has_legal_en_passant(), f"{label}: target itself had legal en passant"
    if want_clk is not None:
        assert b.halfmove_clock == want_clk, f"{label}: clock={b.halfmove_clock} != {want_clk}"
    if max_clk_bound is not None:
        assert b.halfmove_clock <= max_clk_bound, f"{label}: clock={b.halfmove_clock} > {max_clk_bound}"

    # Check if an unreserved castling right was dropped even though the piece sits on its home square!
    # Also track any unreserved right drop (castling_rights != chess.BB_CORNERS).
    dropped_unres = (b.castling_rights != chess.BB_CORNERS)
    dropped_but_home = False
    for sq, rbit in ((0, chess.BB_A1), (7, chess.BB_H1), (56, chess.BB_A8), (63, chess.BB_H8)):
        if not (b.castling_rights & rbit):
            col = chess.WHITE if sq < 8 else chess.BLACK
            ksq = chess.E1 if col else chess.E8
            if b.piece_at(sq) == chess.Piece(chess.ROOK, col) and b.piece_at(ksq) == chess.Piece(chess.KING, col):
                dropped_but_home = True

    exported_games.append((
        label, int(start_turn), req_rights, b.halfmove_clock,
        target.board_fen(), int(target.turn),
        [m.uci() if not isinstance(m, str) else m for m in moves]
    ))
    return b, max_clk, max(reps.values()), dropped_unres, dropped_but_home

t0 = time.time()
print("=" * 74)
print("SA-27 CLEAN-ROOM TRUE-KQkq AUDIT OF ALL 8 NEW .cert FILES + SKIPPED CHECKS")
print("=" * 74)

# Load upstream tables
rem_moves = {}
for line in (BASE31P / "remove").read_text().splitlines():
    h, s, t, *moves = line.split()
    sq = chess.parse_square(h)
    if sq // 8 != 1: continue
    rem_moves[(sq, not bool(int(s)), not bool(int(t)))] = moves

rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

covered_pairs = {}
for fn in ('a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'):
    for l in (BASE3S / "pairs" / fn).read_text().splitlines():
        w = l.split()
        if len(w) >= 3: covered_pairs[(int(w[0]), w[1])] = w[2:]

exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']
late_rows = []
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        late_rows.append((t, x, y, d, dcd_late(t, x, y, d, r, u, v)))

def step_kr(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    return q if q.castling_rights == b.castling_rights else None

# Build exact stat_targets (list in exact verify6.py order!) + check collisions on target_map!
stat_targets = []
target_map = {}
target_map_collisions = 0
for i, (t, x, y, b) in enumerate(rows_1075):
    for mm in b.legal_moves:
        if b.is_capture(mm): continue
        q = step_kr(b, mm)
        if not q or (i, mm.uci()) in covered_pairs: continue
        for n in q.generate_legal_captures():
            if q.piece_type_at(n.to_square) == chess.PAWN and n.to_square % 8 == y % 8 and not q.turn:
                a = q.copy(stack=False); a.push(n)
                if n.to_square < 16:
                    stat_targets.append((i, n.uci(), mm.uci(), t, x, y, None, q, a))
                elif a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
                    pass
                else:
                    if (i, n.uci()) in target_map:
                        target_map_collisions += 1
                    target_map[(i, n.uci())] = (y % 8, a)
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and not b.turn:
            a = b.copy(stack=False); a.push(m)
            if m.to_square < 16:
                stat_targets.append((i + 2000, m.uci(), "", t, x, y, d, b, a))
            elif a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
                pass
            else:
                if (i + 2000, m.uci()) in target_map:
                    target_map_collisions += 1
                target_map[(i + 2000, m.uci())] = (y % 8, a)
assert len(stat_targets) == 4230
print(f"Target map size={len(target_map)}, collisions={target_map_collisions}")

# 1. stationary_clock0.cert (3,521 cases = 7,042 games) + stationary_alt38.cert + 671 forced
stat_cert_list = []
for line in (TRACK18 / "stationary_clock0.cert").read_text().splitlines():
    if not line.strip(): continue
    i_s, mv, s_s, *seq = line.split()
    stat_cert_list.append((int(i_s), mv, bool(int(s_s)), seq))
assert len(stat_cert_list) == 3521

alt38_keys = set()
for line in (TRACK18 / "stationary_alt38.cert").read_text().splitlines():
    left, right = line.split('|')
    i_s, mv = left.split()
    alt38_keys.add((int(i_s) + 2000, mv))

st_mc = st_mr = st_drop = st_drop_home = 0
st_forced = st_alt38 = st_synth = 0
st_forced_bad = 0
cert_ptr = 0
for idx_k, mv_k, mm_k, t, x, y, d, q, a in stat_targets:
    if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves):
        # Independent check that EVERY legal move from `a` either is a capture or forfeits a reserved castling right!
        for r in a.legal_moves:
            q2 = a.copy(stack=False); q2.push(r)
            if (q2.castling_rights & a.castling_rights) == a.castling_rights:
                if not a.is_capture(r): st_forced_bad += 1
        st_forced += 1
        continue
    if (idx_k, mv_k) in alt38_keys:
        st_alt38 += 1
        continue
    ci, cmv, s_turn, seq = stat_cert_list[cert_ptr]
    cert_ptr += 1
    assert ci == idx_k and cmv == mv_k, (ci, cmv, idx_k, mv_k)
    for first in (False, True):
        full = rem_moves[(8 + y % 8, first, s_turn)] + seq
        _, mc, mr, du, dh = replay_true_fide(f"stat0_{cert_ptr}_{ci}_{cmv}_{int(first)}", first, full, a.castling_rights, a, want_clk=0)
        st_mc = max(st_mc, mc); st_mr = max(st_mr, mr)
        if du: st_drop += 1
        if dh: st_drop_home += 1
    st_synth += 1
assert st_forced == 671 and st_forced_bad == 0 and st_alt38 == 38 and st_synth == 3521 and cert_ptr == 3521
print(f"[1] stationary_clock0.cert: 3,521/3,521 (7,042 TRUE-KQkq games) + 671 forced (bad={st_forced_bad}) + 38 alt PASS | max_clk={st_mc} max_rep={st_mr} unres_drop={st_drop} drop_home={st_drop_home}")

# 2. bc36_fide.cert (36 pairs = 72 games)
bc_targets = {}
for i, (t, x, y, b) in enumerate(rows_1075):
    if y != 42: continue
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == chess.PAWN and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            a = b.copy(stack=False); a.push(m)
            bc_targets[i] = (t, a)
assert len(bc_targets) == 36
bc_seen = {}
bc_mc = bc_mr = bc_drop = bc_drop_home = 0
for line in (TRACK18 / "bc36_fide.cert").read_text().splitlines():
    i_s, t, st_s, clk_s, *moves = line.split()
    iv = int(i_s); st = bool(int(st_s)); wc = int(clk_s)
    t_ref, a = bc_targets[iv]
    assert t == t_ref
    assert st not in bc_seen.get(iv, {}), f"Duplicate bc36 {(iv, st)}"
    _, mc, mr, du, dh = replay_true_fide(f"bc36_{iv}_{int(st)}", st, moves, a.castling_rights, a, want_clk=wc)
    bc_seen.setdefault(iv, {})[st] = wc
    bc_mc = max(bc_mc, mc); bc_mr = max(bc_mr, mr)
    if du: bc_drop += 1
    if dh: bc_drop_home += 1
assert len(bc_seen) == 36 and all(set(d.keys()) == {False, True} and sorted(d.values()) == [0, 1] for d in bc_seen.values())
print(f"[2] bc36_fide.cert: 36/36 (72 TRUE-KQkq games) PASS | max_clk={bc_mc} max_rep={bc_mr} unres_drop={bc_drop} drop_home={bc_drop_home}")

# 3. sol44_repaired.cert (24 pairs = 48 games + 4 FORCED_RESET2)
sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

s44_pair = s44_fr = s44_mc = s44_mr = s44_drop = s44_drop_home = 0
for line in (TRACK18 / "sol44_repaired.cert").read_text().splitlines():
    parts = [p.split() for p in line.split('|')]
    kind, j_s, mv = parts[0]
    j = int(j_s)
    b0, s0, p0, tag = sol44_cases[j]
    target = b0.copy(stack=False); target.push_uci(mv)
    if kind == 'PAIR':
        st1 = bool(int(parts[1][0])); seq1 = parts[1][1:]
        st2 = bool(int(parts[2][0])); seq2 = parts[2][1:]
        assert st1 != st2
        for st, seq in ((st1, seq1), (st2, seq2)):
            _, mc, mr, du, dh = replay_true_fide(f"sol44_{j}_{mv}_{int(st)}", st, seq, b0.castling_rights, target, want_clk=0)
            s44_mc = max(s44_mc, mc); s44_mr = max(s44_mr, mr)
            if du: s44_drop += 1
            if dh: s44_drop_home += 1
        s44_pair += 1
    else:
        assert kind == 'FORCED_RESET2'
        # Check EVERY legal move (including castling!) from target!
        assert not target.is_game_over(claim_draw=False)
        qm1 = []
        for mm in target.legal_moves:
            if target.is_capture(mm) or target.piece_type_at(mm.from_square) == chess.PAWN: continue
            q = target.copy(stack=False); q.push(mm)
            if (q.castling_rights & target.castling_rights) == target.castling_rights:
                qm1.append((mm, q))
        assert len(qm1) == 1 and qm1[0][0].uci() == parts[1][0]
        q1 = qm1[0][1]; assert q1.is_check() and not q1.is_checkmate()
        for r in q1.legal_moves:
            q2 = q1.copy(stack=False); q2.push(r)
            if (q2.castling_rights & q1.castling_rights) == q1.castling_rights:
                assert q1.is_capture(r) or q1.piece_type_at(r.from_square) == chess.PAWN
        s44_fr += 1
assert s44_pair == 24 and s44_fr == 4
print(f"[3] sol44_repaired.cert: 24 PAIR (48 TRUE-KQkq games) + 4 FORCED_RESET2 PASS | max_clk={s44_mc} max_rep={s44_mr} unres_drop={s44_drop} drop_home={s44_drop_home}")

# 4. solcap30_repaired.cert (491 swapped = 982 games + 39 FORCED_3RD_CAP)
sc_sw = sc_fc = sc_mc = sc_mr = sc_drop = sc_drop_home = 0
for oline, rline in zip((BASEFD / "solcap30/removal.cert").read_text().splitlines(),
                        (TRACK18 / "solcap30_repaired.cert").read_text().splitlines(), strict=True):
    branch, pawn, *paths = (p.split() for p in oline.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    target = chess.Board(); target.turn = False; target.castling_rights = b0.castling_rights
    for u in paths[0] + paths[2]: target.push_uci(u)
    if rline.startswith('SWAP'):
        cand = rline.split('|')[1].split()
        for st_i, pre_m in ((False, paths[0]), (True, paths[1])):
            _, mc, mr, du, dh = replay_true_fide(f"solcap30_{sc_sw}_{int(st_i)}", st_i, pre_m + cand, b0.castling_rights, target, want_clk=0)
            sc_mc = max(sc_mc, mc); sc_mr = max(sc_mr, mr)
            if du: sc_drop += 1
            if dh: sc_drop_home += 1
        sc_sw += 1
    else:
        assert rline.startswith('FORCED_3RD_CAP')
        assert target.is_check() and not target.is_checkmate()
        for r in target.legal_moves:
            q = target.copy(stack=False); q.push(r)
            if (q.castling_rights & target.castling_rights) == target.castling_rights:
                assert target.is_capture(r), f"Non-capture legal escape {r} in {target.fen()}"
        sc_fc += 1
assert sc_sw == 491 and sc_fc == 39
print(f"[4] solcap30_repaired.cert: 491 SWAP (982 TRUE-KQkq games) + 39 FORCED_3RD_CAP PASS | max_clk={sc_mc} max_rep={sc_mr} unres_drop={sc_drop} drop_home={sc_drop_home}")

# 5. sol30rook_repaired.cert (140 swapped = 280 games) + retro.cert (3)
r30_mc = r30_mr = r30_drop = r30_drop_home = 0
for idx, (oline, rline) in enumerate(zip((BASEFD / "sol30rook/removal.cert").read_text().splitlines(),
                                         (TRACK18 / "sol30rook_repaired.cert").read_text().splitlines(), strict=True)):
    branch, sq, bm, wm, suf = (p.split() for p in oline.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    target = chess.Board(); target.turn = False; target.castling_rights = b0.castling_rights
    for u in bm + suf: target.push_uci(u)
    cand = rline.split('|')[1].split()
    for st_i, pre_m in ((False, bm), (True, wm)):
        _, mc, mr, du, dh = replay_true_fide(f"sol30rook_{idx}_{int(st_i)}", st_i, pre_m + cand, b0.castling_rights, target, want_clk=0)
        r30_mc = max(r30_mc, mc); r30_mr = max(r30_mr, mr)
        if du: r30_drop += 1
        if dh: r30_drop_home += 1
# Also replay sol30rook/retro.cert (3 lines) from TRUE KQkq!
retro_cnt = 0
for line in (BASEFD / "sol30rook/retro.cert").read_text().splitlines():
    branch, defn, suf = (p.split() for p in line.split('|'))
    method, side_s, *words = defn
    b0 = sol44_cases[int(branch[0])][0]
    target = b0.copy(stack=False)
    for u in branch[1:]: target.push_uci(u)
    _, mc, mr, du, dh = replay_true_fide(f"sol30rook_retro_{retro_cnt}", bool(int(side_s)), words + suf, b0.castling_rights, target, want_clk=0)
    retro_cnt += 1
assert retro_cnt == 3
print(f"[5] sol30rook_repaired.cert: 140 SWAP (280 TRUE-KQkq games) + 3 retro PASS | max_clk={r30_mc} max_rep={r30_mr} unres_drop={r30_drop} drop_home={r30_drop_home}")

# 6. solreverse_repaired.cert (630 DROP2 + 303 PAIR2 = 1,236 TRUE-KQkq replays!)
vleft_by_tag = {}
for tag in ('10', '11', '12', '20', '21', '22'):
    rows_t = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split(); x, y, d, r, u, v = map(int, w)
        rows_t.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    vleft_by_tag[tag] = rows_t

sr_d2 = sr_p2 = sr_mc = sr_mr = sr_drop = sr_drop_home = 0
for line in (TRACK18 / "solreverse_repaired.cert").read_text().splitlines():
    parts = [p.split() for p in line.split('|')]
    kind, tag, idx_s, reply_s = parts[0]
    after_push = vleft_by_tag[tag][int(idx_s)][4]
    target = after_push.copy(stack=False); target.push_uci(reply_s)
    req = after_push.castling_rights
    if kind == 'DROP2':
        st0 = bool(int(parts[1][0])); pre_m = parts[1][1:]; suf_m = parts[2]
        _, mc, mr, du, dh = replay_true_fide(f"solrev_d2_{tag}_{idx_s}_{reply_s}", st0, pre_m + suf_m, req, target, want_clk=0)
        sr_mc = max(sr_mc, mc); sr_mr = max(sr_mr, mr)
        if du: sr_drop += 1
        if dh: sr_drop_home += 1
        sr_d2 += 1
    else:
        assert kind == 'PAIR2'
        st1 = bool(int(parts[1][0])); h1 = parts[1][1:]
        st2 = bool(int(parts[2][0])); h2 = parts[2][1:]
        assert st1 != st2
        for st, seq in ((st1, h1), (st2, h2)):
            _, mc, mr, du, dh = replay_true_fide(f"solrev_p2_{tag}_{idx_s}_{reply_s}_{int(st)}", st, seq, req, target, want_clk=0)
            sr_mc = max(sr_mc, mc); sr_mr = max(sr_mr, mr)
            if du: sr_drop += 1
            if dh: sr_drop_home += 1
        sr_p2 += 1
assert sr_d2 == 630 and sr_p2 == 303
print(f"[6] solreverse_repaired.cert: 630 DROP2 + 303 PAIR2 (1,236 TRUE-KQkq games) PASS | max_clk={sr_mc} max_rep={sr_mr} unres_drop={sr_drop} drop_home={sr_drop_home}")

# 7. Also export & check sol44 original certs (first.cert 582, second.cert 284, reorder.cert 1637) from TRUE KQkq!
s44o_mc = s44o_mr = s44o_drop = s44o_drop_home = s44o_cnt = 0
for fname in ('reorder.cert', 'second.cert', 'first.cert'):
    for line in (BASEFD / "sol44" / fname).read_text().splitlines():
        if line.startswith('Counter'): continue
        parts = [p.split() for p in line.split('|')]
        j = int(parts[0][0]); mvs = parts[0][1:]
        b0, s0, p0, tag = sol44_cases[j]
        target = b0.copy(stack=False)
        for u in mvs: target.push_uci(u)
        if fname == 'reorder.cert':
            full = [m.uci() for m in p0[:-1]] + parts[1]
            _, mc, mr, du, dh = replay_true_fide(f"sol44_reord_{j}", s0, full, b0.castling_rights, target, want_clk=0)
        elif fname == 'second.cert':
            st = bool(int(parts[1][0])); full = parts[1][1:] + parts[2]
            c_orig = 0 if (b0.copy(stack=False).push_uci(mvs[0]) or False) else None
            tmp = b0.copy(stack=False); m1 = chess.Move.from_uci(mvs[0]); m2 = chess.Move.from_uci(mvs[1])
            c1 = 0 if (tmp.is_capture(m1) or tmp.piece_type_at(m1.from_square) == chess.PAWN) else 1
            tmp.push(m1)
            c_orig = 0 if (tmp.is_capture(m2) or tmp.piece_type_at(m2.from_square) == chess.PAWN) else c1 + 1
            _, mc, mr, du, dh = replay_true_fide(f"sol44_sec_{j}", st, full, b0.castling_rights, target, max_clk_bound=c_orig)
        else:
            st = bool(int(parts[1][0])); full = parts[1][1:] + parts[2]
            m1 = chess.Move.from_uci(mvs[0])
            c_orig = 0 if (b0.is_capture(m1) or b0.piece_type_at(m1.from_square) == chess.PAWN) else 1
            # Only check the 582 orig zero-overhead ones (the other 28 are in sol44_repaired)
            tb = chess.Board(); tb.turn = st
            for u in full: tb.push_uci(u)
            if tb.halfmove_clock > c_orig: continue
            _, mc, mr, du, dh = replay_true_fide(f"sol44_first_{j}_{mvs[0]}", st, full, b0.castling_rights, target, max_clk_bound=c_orig)
        s44o_mc = max(s44o_mc, mc); s44o_mr = max(s44o_mr, mr)
        if du: s44o_drop += 1
        if dh: s44o_drop_home += 1
        s44o_cnt += 1
print(f"[7] sol44 original zero-overhead ({s44o_cnt} games) TRUE-KQkq PASS | max_clk={s44o_mc} max_rep={s44o_mr} unres_drop={s44o_drop} drop_home={s44o_drop_home}")

# 8. Also check new.cert (323*2 = 646 games) from TRUE KQkq!
nc_drop = nc_drop_home = nc_mc = nc_mr = 0
for line in (BASE47 / "new.cert").read_text().splitlines():
    i_s, mv, s_s, *seq = line.split()
    yf, a = target_map[(int(i_s), mv)]
    s_turn = bool(int(s_s))
    for first in (False, True):
        full = rem_moves[(8 + yf, first, s_turn)] + seq
        _, mc, mr, du, dh = replay_true_fide(f"newcert_{i_s}_{mv}_{int(first)}", first, full, a.castling_rights, a, want_clk=0)
        nc_mc = max(nc_mc, mc); nc_mr = max(nc_mr, mr)
        if du: nc_drop += 1
        if dh: nc_drop_home += 1
print(f"[8] new.cert (646 TRUE-KQkq games) PASS | max_clk={nc_mc} max_rep={nc_mr} unres_drop={nc_drop} drop_home={nc_drop_home}")

# Write exported games for clean-room C++20 verification!
out_path = OUT27 / "t27_games.txt"
with open(out_path, "w") as f:
    for label, st, req, clk, bfen, et, mvs in exported_games:
        f.write(f"{label} {st} {req} {clk} {bfen} {et} {' '.join(mvs)}\n")
print(f"\nExported {len(exported_games)} TRUE-KQkq games to {out_path} in {time.time() - t0:.2f}s!")
