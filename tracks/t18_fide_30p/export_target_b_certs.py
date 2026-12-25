#!/usr/bin/env python3
"""Export ALL repaired zero-overhead FIDE certificates for Target B (`Four-Diagonals` + `Checkmate-47`):
  1. `sol44_repaired.cert`: 24 explicit 2-starter clock==0 pairs + 4 verified forced-reset (<=2 plies) for the 28 sol44/first.cert excess cases
  2. `solcap30_repaired.cert`: 491 swapped clock==0 + 39 forced-3rd-cap = 530/530
  3. `sol30rook_repaired.cert`: 140 swapped clock==0 = 140/140
  4. `solreverse_repaired.cert`: 933 repaired clock==0 (630 Strategy 1 + 303 explicit 2-starter Strategy 2) = 933/933
  5. `extra42_repaired.cert`: 18 alt-origin clock==0 from valid.cpp = 18/18
  6. `stationary_alt38.cert`: 38 alt-origin clock==0 from valid.cpp = 38/38
"""
import csv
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
OUT = Path("/Users/computer/checkmate-work/tracks/t18_fide_30p")

def key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def verify_fide_zero(start_turn, moves, rights, target):
    bd = chess.Board(); bd.turn = start_turn; bd.castling_rights = rights
    reps = Counter()
    def pk(x):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    reps[pk(bd)] += 1
    for mv in moves:
        m = chess.Move.from_uci(mv) if isinstance(mv, str) else mv
        if not bd.is_legal(m) or bd.is_game_over(claim_draw=False): return False
        bd.push(m)
        if bd.castling_rights != rights: return False
        k = pk(bd); reps[k] += 1
        if reps[k] >= 5 or bd.halfmove_clock >= 150: return False
    return key(bd) == key(target) and not bd.has_legal_en_passant() and bd.halfmove_clock == 0

FORCED = {(r['rights'], r['normalized_board']) for r in csv.DictReader(open(BASEFD / "sol44/forced.csv"))}
exec_ns = {}
exec((BASEFD / "wave4/late/runner.py").read_text().split("def key")[0], exec_ns)
dcd_late = exec_ns['decode']

late_rows = []
late_bad_set = set()
for f in sorted((BASEFD / "wave4/late").glob("*.vleft")):
    for l in f.read_text().splitlines():
        t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
        b = dcd_late(t, x, y, d, r, u, v)
        late_rows.append((t, x, y, d, b))
        late_bad_set.add((t, x, y, d, key(b)))

def good_late(t, x, y, d, b):
    s = (8 if d < 32 else 48) + d % 8
    if (s % 8 not in [0, 7] and not (s % 8 == 5 and t[int(d < 32)] != '0')) and b.piece_at(s): return False
    if abs(s - d) == 16 and b.piece_at((s + d) // 2): return False
    if x != 53 and int(t[0]) != (1 if x == 48 else 2) and b.piece_type_at(x + 8) != 2: return False
    return b.is_valid() and not b.is_check() and (t, x, y, d, key(b)) not in late_bad_set

sys.path.insert(0, str(BASEFD / "sol44"))
import common as sol44_common
sol44_cases = {}
for (j, b, s, p), r in zip(sol44_common.rows(), csv.DictReader(open(BASEFD / "sol44/exceptions.csv")), strict=True):
    sol44_cases[j] = (b, s, p, r['tag'])

# 1. sol44/first.cert (28 excess)
sol44_lines = []
c_s44 = Counter()
for l in (BASEFD / "sol44/first.cert").read_text().splitlines():
    if l.startswith('Counter'): continue
    branch, div, suf = (p.split() for p in l.split('|'))
    j = int(branch[0]); mv = branch[1]
    b0, s0, p0, tag = sol44_cases[j]
    m = chess.Move.from_uci(mv)
    c_orig = 0 if b0.piece_type_at(m.from_square) == chess.PAWN else 1
    bd = chess.Board(); bd.turn = bool(int(div[0])); bd.castling_rights = b0.castling_rights
    for u in div[1:] + suf: bd.push_uci(u)
    if bd.halfmove_clock <= c_orig: continue
    target = b0.copy(stack=False); target.push(m)
    div_st = bool(int(div[0]))
    h_orig = [mm.uci() for mm in p0] + [mv]
    h_swap = list(div[1:-1]) + [suf[1], suf[0], div[-1]]
    if s0 != div_st and verify_fide_zero(s0, h_orig, b0.castling_rights, target) and verify_fide_zero(div_st, h_swap, b0.castling_rights, target):
        sol44_lines.append(f"PAIR {j} {mv} | {int(s0)} {' '.join(h_orig)} | {int(div_st)} {' '.join(h_swap)}")
        c_s44['pair_clk0'] += 1
    else:
        qm1 = []
        for mm in target.legal_moves:
            if target.is_capture(mm) or target.piece_type_at(mm.from_square) == chess.PAWN or target.is_castling(mm): continue
            q = target.copy(stack=False); q.push(mm)
            if q.castling_rights == target.castling_rights: qm1.append((mm, q))
        assert len(qm1) == 1
        mm1, q1 = qm1[0]
        assert q1.is_check() and not q1.is_checkmate()
        for r in q1.legal_moves:
            q2 = q1.copy(stack=False); q2.push(r)
            if q2.castling_rights == q1.castling_rights:
                assert q1.is_capture(r) or q1.piece_type_at(r.from_square) == chess.PAWN
        sol44_lines.append(f"FORCED_RESET2 {j} {mv} | {mm1.uci()}")
        c_s44['forced_reset_2ply'] += 1
(OUT / "sol44_repaired.cert").write_text('\n'.join(sol44_lines) + '\n')
assert c_s44['pair_clk0'] == 24 and c_s44['forced_reset_2ply'] == 4
print("1. sol44_repaired.cert:", dict(c_s44))

# 2. solcap30/removal.cert (530 -> 491 swapped clock==0 + 39 forced 3rd cap)
sc30_lines = []
c_sc30 = Counter()
for idx, line in enumerate((BASEFD / "solcap30/removal.cert").read_text().splitlines()):
    branch, pawn, *paths = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    suffix = paths[2]
    b_start = chess.Board(); b_start.turn = False; b_start.castling_rights = b0.castling_rights
    for u in paths[0]: b_start.push_uci(u)
    target = b_start.copy(stack=False)
    for u in suffix: target.push_uci(u)
    cand = list(suffix)
    cand[-1], cand[-3] = cand[-3], cand[-1]
    ok_both = True
    for st_i, pre_m in ((False, paths[0]), (True, paths[1])):
        if not verify_fide_zero(st_i, pre_m + cand, b0.castling_rights, target):
            ok_both = False; break
    if ok_both:
        sc30_lines.append(f"SWAP {idx} {branch[0]} {pawn[0]} | {' '.join(cand)}")
        c_sc30['swap_clk0'] += 1
    else:
        assert target.is_check() and not target.is_checkmate()
        for r in target.legal_moves:
            q = target.copy(stack=False); q.push(r)
            if q.castling_rights == target.castling_rights:
                assert target.is_capture(r)
        sc30_lines.append(f"FORCED_3RD_CAP {idx} {branch[0]} {pawn[0]}")
        c_sc30['forced_3rd_cap'] += 1
(OUT / "solcap30_repaired.cert").write_text('\n'.join(sc30_lines) + '\n')
assert c_sc30['swap_clk0'] == 491 and c_sc30['forced_3rd_cap'] == 39
print("2. solcap30_repaired.cert:", dict(c_sc30))

# 3. sol30rook/removal.cert (140 -> 140 swapped clock==0)
r30_lines = []
for idx, line in enumerate((BASEFD / "sol30rook/removal.cert").read_text().splitlines()):
    branch, sq, b_start_m, w_start_m, suffix = (part.split() for part in line.split('|'))
    b0 = sol44_cases[int(branch[0])][0]
    b_start = chess.Board(); b_start.turn = False; b_start.castling_rights = b0.castling_rights
    for u in b_start_m: b_start.push_uci(u)
    target = b_start.copy(stack=False)
    for u in suffix: target.push_uci(u)
    cand = list(suffix)
    cand[-1], cand[-3] = cand[-3], cand[-1]
    assert verify_fide_zero(False, b_start_m + cand, b0.castling_rights, target)
    assert verify_fide_zero(True, w_start_m + cand, b0.castling_rights, target)
    r30_lines.append(f"SWAP {idx} {branch[0]} {sq[0]} | {' '.join(cand)}")
(OUT / "sol30rook_repaired.cert").write_text('\n'.join(r30_lines) + '\n')
assert len(r30_lines) == 140
print("3. sol30rook_repaired.cert: 140/140")

# 4. solreverse/*.cert (933 excess -> 630 Strategy 1 + 303 explicit 2-starter Strategy 2 = 933/933)
sr_lines = []
c_sr = Counter()
for tag in ('10', '11', '12', '20', '21', '22'):
    vleft_rows = []
    for l in (BASEFD / f"wave4/late/{tag}.vleft").read_text().splitlines():
        t, *w = l.split(); x, y, d, r, u, v = map(int, w)
        vleft_rows.append((t.zfill(2), x, y, d, dcd_late(t.zfill(2), x, y, d, r, u, v)))
    for l_idx, line in enumerate((BASEFD / f"solreverse/{tag}.cert").read_text().splitlines()):
        head, tail = line.split('|')
        idx_s, reply_s, starter_s, *opening = head.split()
        idx = int(idx_s)
        tag_, x, y, d, after_push = vleft_rows[idx]
        reply_m = chess.Move.from_uci(reply_s)
        if after_push.piece_type_at(reply_m.from_square) != chess.PAWN: continue
        target = after_push.copy(stack=False); target.push(reply_m)
        D_mv, _, cap_mv, n_mv = map(chess.Move.from_uci, tail.split())
        st0 = bool(int(starter_s))
        rights = after_push.castling_rights

        # Strategy 1: drop opening[-2:] -> play [D, reply, cap, n, opening[-2], opening[-1]]
        b_drop = chess.Board(); b_drop.turn = st0; b_drop.castling_rights = rights
        for u in opening[:-2]: b_drop.push_uci(u)
        ok1 = False
        if b_drop.piece_type_at(chess.Move.from_uci(opening[-1]).from_square) == chess.PAWN:
            seq1 = [D_mv, reply_m, cap_mv, n_mv, chess.Move.from_uci(opening[-2]), chess.Move.from_uci(opening[-1])]
            q = b_drop.copy(stack=False); ok1 = True
            for ki, mv in enumerate(seq1):
                if not q.is_legal(mv): ok1 = False; break
                q.push(mv)
                if ki == 0 and ((tag, q.board_fen()) in FORCED or q.has_legal_en_passant()): ok1 = False; break
            if ok1 and key(q) == key(target) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                sr_lines.append(f"DROP2 {tag} {idx} {reply_s} | {int(st0)} {' '.join(opening[:-2])} | {' '.join(m.uci() for m in seq1)}")
                c_sr['strat1_drop2'] += 1
                continue

        # Strategy 2: explicit 2-starter clock==0 via double-push split!
        d_from, d_to = D_mv.from_square, D_mv.to_square
        mid = (d_from + d_to) // 2
        d1, d2 = chess.Move(d_from, mid), chess.Move(mid, d_to)
        h1 = list(opening) + [cap_mv.uci(), n_mv.uci(), D_mv.uci(), reply_s]
        assert verify_fide_zero(st0, h1, rights, target)
        h2 = None
        if st0:
            cand = [d1.uci()] + list(opening) + [cap_mv.uci(), n_mv.uci(), d2.uci(), reply_s]
            if verify_fide_zero(False, cand, rights, target):
                h2 = cand
            else:
                for k in range(1, len(opening), 2):
                    sh = []
                    for j in range(0, k, 2): sh.extend([opening[j + 1], opening[j]])
                    cand = sh + [d1.uci()] + list(opening[k + 1:]) + [cap_mv.uci(), n_mv.uci(), d2.uci(), reply_s]
                    if verify_fide_zero(False, cand, rights, target):
                        h2 = cand; break
        else:
            b_init = chess.Board(); b_init.turn = True; b_init.castling_rights = rights
            w_waits = [m for m in b_init.legal_moves if b_init.piece_type_at(m.from_square) == chess.KNIGHT]
            for w0 in w_waits:
                rw0 = chess.Move(w0.to_square, w0.from_square)
                cand = [w0.uci(), d1.uci(), rw0.uci()] + list(opening) + [cap_mv.uci(), n_mv.uci(), d2.uci(), reply_s]
                if verify_fide_zero(True, cand, rights, target):
                    h2 = cand; break
            if h2 is None:
                n_pairs = len(opening) // 2
                Bs = [opening[2 * ii] for ii in range(n_pairs)]
                Ws = [opening[2 * ii + 1] for ii in range(n_pairs)]
                for w0 in w_waits:
                    rw0 = chess.Move(w0.to_square, w0.from_square)
                    for k in range(1, n_pairs):
                        seq = [w0.uci(), Bs[0], rw0.uci()]
                        for ii in range(1, k + 1): seq.extend([Bs[ii], Ws[ii - 1]])
                        seq.extend([d1.uci(), Ws[k]])
                        seq.extend(opening[2 * (k + 1):])
                        seq.extend([cap_mv.uci(), n_mv.uci(), d2.uci(), reply_s])
                        if verify_fide_zero(True, seq, rights, target):
                            h2 = seq; break
                    if h2 is not None: break
            if h2 is None:
                for w0 in w_waits:
                    rw0 = chess.Move(w0.to_square, w0.from_square)
                    for m_idx in range(2, len(opening) + 1, 2):
                        cand = [w0.uci()] + list(opening[:m_idx]) + [d1.uci(), rw0.uci()] + list(opening[m_idx:]) + [cap_mv.uci(), n_mv.uci(), d2.uci(), reply_s]
                        if verify_fide_zero(True, cand, rights, target):
                            h2 = cand; break
                    if h2 is not None: break
        assert h2 is not None
        sr_lines.append(f"PAIR2 {tag} {idx} {reply_s} | {int(st0)} {' '.join(h1)} | {int(not st0)} {' '.join(h2)}")
        c_sr['strat2_pair2'] += 1
(OUT / "solreverse_repaired.cert").write_text('\n'.join(sr_lines) + '\n')
assert c_sr['strat1_drop2'] + c_sr['strat2_pair2'] == 933
print("4. solreverse_repaired.cert:", dict(c_sr))

# 5. extra42 length-7 (18 -> 18 alt-origin clock==0)
ex18_lines = []
for i, (t, x, y, d, b) in enumerate(late_rows):
    if b.turn or x != 53 or d != 29: continue
    for m in b.generate_legal_moves(from_mask=b.knights, to_mask=1 << 21):
        if b.is_capture(m): continue
        a = b.copy(stack=False); a.push(m)
        n = chess.Move(8 + y % 8, 21)
        if not a.is_legal(n): continue
        a.push(n)
        if list(a.pieces(chess.KNIGHT, chess.BLACK)) != [13]: continue
        found = None
        for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[21] & ~b.occupied):
            if z == m.from_square: continue
            bp = b.copy(stack=False); bp.set_piece_at(z, bp.remove_piece_at(m.from_square))
            if not good_late(t, x, y, d, bp): continue
            m1 = chess.Move(z, 21)
            if not bp.is_legal(m1) or bp.is_capture(m1): continue
            q = bp.copy(stack=False); q.push(m1)
            if not q.is_legal(n) or not q.is_capture(n): continue
            q.push(n)
            if key(q) == key(a) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                found = (z, m1.uci(), n.uci()); break
        assert found is not None
        ex18_lines.append(f"{i} {m.uci()} {n.uci()} | {chess.square_name(found[0])} {found[1]} {found[2]}")
(OUT / "extra42_repaired.cert").write_text('\n'.join(ex18_lines) + '\n')
assert len(ex18_lines) == 18
print("5. extra42_repaired.cert: 18/18")

# 6. stationary_alt38 (38 -> 38 alt-origin clock==0)
st38_lines = []
for i, (t, x, y, d, b) in enumerate(late_rows):
    for m in b.generate_legal_captures():
        if not (b.piece_type_at(m.to_square) == chess.PAWN and m.to_square % 8 == y % 8 and b.turn == chess.BLACK and m.to_square < 16): continue
        a = b.copy(stack=False); a.push(m)
        if a.is_check() and not a.is_checkmate() and all(a.is_capture(r) or (a.piece_type_at(r.from_square) == chess.KING and t[1] != '0') for r in a.legal_moves): continue
        if not a.piece_at(x) and a.piece_at(y) == chess.Piece(chess.PAWN, chess.BLACK):
            pre = a.copy(stack=False); pre.set_piece_at(x, pre.remove_piece_at(y)); pre.set_piece_at(y, chess.Piece(chess.KNIGHT, chess.WHITE)); pre.turn = chess.BLACK
            if pre.is_valid() and not pre.was_into_check() and pre.is_legal(chess.Move(x, y)): continue
        bp_ok = False
        for sq in chess.scan_forward(a.pawns & a.occupied_co[chess.BLACK]):
            if sq // 8 == 6: continue
            for src in ([sq + 8, sq + 16] if sq // 8 == 4 and not a.piece_at(sq + 8) and not a.piece_at(sq + 16) else ([sq + 8] if not a.piece_at(sq + 8) else [])):
                pre = a.copy(stack=False); pre.set_piece_at(src, pre.remove_piece_at(sq)); pre.turn = chess.BLACK
                mv_p = chess.Move(src, sq)
                if pre.is_valid() and not pre.was_into_check() and pre.is_legal(mv_p):
                    qt = pre.copy(stack=False); qt.push(mv_p)
                    if not qt.has_legal_en_passant(): bp_ok = True; break
            if bp_ok: break
        if bp_ok: continue
        found = None
        for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied):
            if z == m.from_square: continue
            bp = b.copy(stack=False); bp.set_piece_at(z, bp.remove_piece_at(m.from_square))
            if not good_late(t, x, y, d, bp): continue
            m1 = chess.Move(z, m.to_square)
            if not bp.is_legal(m1) or not bp.is_capture(m1): continue
            q = bp.copy(stack=False); q.push(m1)
            if key(q) == key(a) and not q.has_legal_en_passant() and q.halfmove_clock == 0:
                found = (z, m1.uci()); break
        assert found is not None
        st38_lines.append(f"{i} {m.uci()} | {chess.square_name(found[0])} {found[1]}")
(OUT / "stationary_alt38.cert").write_text('\n'.join(st38_lines) + '\n')
assert len(st38_lines) == 38
print("6. stationary_alt38.cert: 38/38")
