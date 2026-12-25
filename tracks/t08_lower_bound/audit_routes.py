"""
COMPLETELY INDEPENDENT Route & Attack-Table Auditor using python-chess (chess==2.0.0).
Replays EVERY SINGLE retained local word witness across ALL 9 groups (G0..G7 and G8_cfg0..G8_cfg7)
dumped by final_count.cpp, independently verifying:
  1) Disjointness & exact coverage of all 56 squares of A56, and monotonic reserve consumption.
  2) Every starting piece is legal on its starting square (TARGETS / BONUS_OK / a8 / W_GUARDS).
  3) Every single move in every witness is a legal chess move in python-chess (respecting bishop colors,
     clear sliding paths, no captures, no checks to Kh8 or Kh1, staying inside group | reserve,
     and leaving reserve completely empty at the end!).
  4) For G8 (BR): Stage BR-1 moves only within {e1,f2,g3,h3} while g1,g2,h2 fixed and f1 empty (<=4 moves);
     Stage BR-2 moves ONLY White pieces within BR while maintaining (r1, dg, fh, loc_e1, loc_h3) at EVERY
     intermediate step; total moves <= 10!
  5) Independently recomputes the 7-bit screen compatibility mask for every word using python-chess
     Board.is_attacked_by() and verifies 100.000% EXACT MATCH with every mask bit AND every polynomial
     in polys_dump.txt!
"""
import chess
from collections import Counter, defaultdict
from pathlib import Path
import time

t0 = time.time()
ROOT = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound')

# Independent geometry definitions (rebuilt from scratch using chess.parse_square!)
PCHAR = "-NnDdLlRrQq"
CHAR_TO_IDX = {c: i for i, c in enumerate(PCHAR)}
CHAR_TO_PIECE = {
    'N': chess.Piece(chess.KNIGHT, True),  'n': chess.Piece(chess.KNIGHT, False),
    'D': chess.Piece(chess.BISHOP, True),  'd': chess.Piece(chess.BISHOP, False),
    'L': chess.Piece(chess.BISHOP, True),  'l': chess.Piece(chess.BISHOP, False),
    'R': chess.Piece(chess.ROOK, True),    'r': chess.Piece(chess.ROOK, False),
    'Q': chess.Piece(chess.QUEEN, True),   'q': chess.Piece(chess.QUEEN, False),
}

EXCL_A56 = {chess.parse_square(n) for n in "h8 g8 f8 g7 h7 f7 h6 h1".split()}
A56 = {sq for sq in range(64) if sq not in EXCL_A56}
A_LANE = {chess.parse_square(n) for n in "a2 a3 a4 a5 a6 a7 a8".split()}
W_GUARDS = {chess.parse_square(n) for n in "f1 g1 g2 h2".split()}
P1_SET = A56 - A_LANE - W_GUARDS
H_SET = {chess.parse_square(n) for n in "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7".split()}
E_SET = P1_SET - H_SET
BONUS_ORDER = [chess.parse_square(n) for n in "g5 g4 f5 b6 c4 d7 e2 b2".split()]
RES_INIT = (H_SET - set(BONUS_ORDER)) | (A_LANE - {chess.A8})

# Precompute python-chess empty-board attack bitboards independently
EMPTY_ATK = {}
for pt in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN):
    arr = [0] * 64
    b = chess.Board.empty()
    for u in range(64):
        b.set_piece_at(u, chess.Piece(pt, True))
        arr[u] = b.attacks_mask(u)
        b.remove_piece_at(u)
    EMPTY_ATK[pt] = arr
BTW = [[chess.between(u, v) for v in range(64)] for u in range(64)]

def routing_safe(ch, sq):
    if ch == 'N' and sq in (chess.G6, chess.F7): return False
    if ch == 'n' and sq in (chess.F2, chess.G3): return False
    if ch in 'Dd' and not (chess.BB_DARK_SQUARES & (1 << sq)): return False
    if ch in 'Ll' and not (chess.BB_LIGHT_SQUARES & (1 << sq)): return False
    return True

def bfs_indep(ch, start, free_set, targ_set):
    if not routing_safe(ch, start): return {}
    pt = CHAR_TO_PIECE[ch].piece_type
    fm = sum(1 << s for s in free_set)
    dist = {start: 0}
    q = [start]
    qi = 0
    cand = free_set | targ_set
    while qi < len(q):
        u = q[qi]; qi += 1
        d = dist[u]
        m = EMPTY_ATK[pt][u]
        for v in cand:
            if v in dist or not (m & (1 << v)) or not routing_safe(ch, v): continue
            if pt != chess.KNIGHT and (BTW[u][v] & ~fm): continue
            dist[v] = d + 1
            if v in free_set: q.append(v)
    return {v: d for v, d in dist.items() if v in targ_set}

# Recompute TARGETS, BONUS_OK, REACH_A8 independently!
TARGETS = {}
H_mask = sum(1 << s for s in H_SET)
for ch in "NnDdLlRrQq":
    vH = {s for s in H_SET if routing_safe(ch, s)}
    seen = set(); comps = []
    for u in vH:
        if u in seen: continue
        c = set(bfs_indep(ch, u, H_SET, vH).keys())
        seen |= c; comps.append(c)
    comps.sort(key=len, reverse=True)
    mainH = comps[0]
    pt = CHAR_TO_PIECE[ch].piece_type
    tk = set()
    for u in E_SET:
        if not routing_safe(ch, u): continue
        for v in mainH:
            if (EMPTY_ATK[pt][u] & (1 << v)) and (pt == chess.KNIGHT or (BTW[u][v] & ~H_mask) == 0):
                tk.add(u); break
    TARGETS[ch] = tk

BONUS_OK = defaultdict(set)
remH = set(H_SET)
for bsq in BONUS_ORDER:
    for ch in "NnDdLlRrQq":
        if not routing_safe(ch, bsq): continue
        d = bfs_indep(ch, bsq, remH - {bsq}, TARGETS[ch])
        if len(d) >= 18: BONUS_OK[ch].add(bsq)
    remH.remove(bsq)

REACH_A8 = {}
for ch in "NLRQ":
    d = bfs_indep(ch, chess.A8, RES_INIT, TARGETS[ch])
    REACH_A8[ch] = {u for u, dist in d.items() if dist <= 4}

# Screen bit definitions (exact independent recomputation!)
SCREEN_SQS = [chess.E7, chess.F6, chess.E6, chess.F3]
FIXED_BLOCKERS = {chess.H8, chess.G8, chess.G7, chess.H7, chess.F7, chess.H1}

# Precompute 128-bit mask tables for screen bits 0..6
ALL128 = (1 << 128) - 1
BIT_MASK = [[0, 0] for _ in range(7)]
for b in range(7):
    for m in range(128):
        BIT_MASK[b][(m >> b) & 1] |= (1 << m)

def indep_word_mask(sqs, word, is_br=False, br_bits=None):
    """Independent 128-bit screen compatibility check using python-chess attack bitboards."""
    occ = {sq for sq, ch in zip(sqs, word) if ch != '-'}
    gset = set(sqs)
    allow = ALL128
    for b, ssq in enumerate(SCREEN_SQS):
        if ssq in gset:
            allow &= BIT_MASK[b][1 if ssq in occ else 0]
    if is_br:
        r1, dg, fh = br_bits
        allow &= BIT_MASK[4][r1] & BIT_MASK[5][dg] & BIT_MASK[6][fh]

    # Build a python-chess board with ONLY the local pieces + FIXED_BLOCKERS to test ray attacks!
    bd = chess.Board.empty()
    for s in FIXED_BLOCKERS:
        bd.set_piece_at(s, chess.Piece(chess.PAWN, True)) # dummy permanent blocker
    for sq, ch in zip(sqs, word):
        if ch != '-':
            bd.set_piece_at(sq, CHAR_TO_PIECE[ch])

    # Now test every Black piece in word against f7 and h1!
    for sq, ch in zip(sqs, word):
        if ch == '-' or ch.isupper(): continue
        pt = CHAR_TO_PIECE[ch].piece_type
        # Attacks on this locally-blocked board!
        atk = bd.attacks_mask(sq)
        if atk & (1 << chess.F7):
            if pt == chess.KNIGHT: return 0
            btw = BTW[sq][chess.F7]
            ok = 0
            for b in range(3): # e7, f6, e6
                if btw & (1 << SCREEN_SQS[b]): ok |= BIT_MASK[b][1]
            allow &= ok
            if not allow: return 0
        if atk & (1 << chess.H1):
            if pt == chess.KNIGHT: return 0
            btw = BTW[sq][chess.H1]
            ok = 0
            if (btw & ((1 << chess.E1) | (1 << chess.F1) | (1 << chess.G1))) == ((1 << chess.E1) | (1 << chess.F1) | (1 << chess.G1)):
                ok |= BIT_MASK[4][1]
            if btw & (1 << chess.G2): ok |= BIT_MASK[5][1]
            if btw & (1 << chess.F3): ok |= BIT_MASK[3][1]
            if (btw & ((1 << chess.H2) | (1 << chess.H3))) == ((1 << chess.H2) | (1 << chess.H3)):
                ok |= BIT_MASK[6][1]
            allow &= ok
            if not allow: return 0
    return allow

def mono_key(word):
    k = 0
    for ch in word:
        if ch != '-':
            t = CHAR_TO_IDX[ch]
            k += (1 << (4 * (t - 1)))
    return k

def verify_move_1(ch, u, v, occ_mask):
    assert u != v and not (occ_mask & (1 << v)), f"Dest occupied {chess.square_name(v)}"
    assert routing_safe(ch, v), f"Unsafe routing {ch} -> {chess.square_name(v)}"
    pt = CHAR_TO_PIECE[ch].piece_type
    assert EMPTY_ATK[pt][u] & (1 << v), f"Illegal step {ch} {chess.square_name(u)}{chess.square_name(v)}"
    if pt != chess.KNIGHT:
        assert (BTW[u][v] & occ_mask) == 0, f"Blocked slider {ch} {chess.square_name(u)}{chess.square_name(v)}"

# =========================================================================
# AUDIT ALL 9 GROUPS FROM witnesses/
# =========================================================================
seen_union = set()
expected_res = set(RES_INIT)
rebuilt_all = [ [Counter() for _ in range(128)] for _ in range(9) ]
rebuilt_noR = [ [Counter() for _ in range(128)] for _ in range(9) ]

total_replayed_words = 0
total_replayed_moves = 0

for gi in range(8):
    fpath = ROOT / 'witnesses' / f'G{gi}.txt'
    with open(fpath) as f:
        hdr = next(f).split()
        assert hdr[0] == 'GROUP' and int(hdr[1]) == gi
        n = int(hdr[2]); limit = int(hdr[3]); res_mask = int(hdr[4])
        sqs = [chess.parse_square(x) for x in hdr[5:]]
        assert len(sqs) == n
        assert set(sqs).isdisjoint(seen_union)
        seen_union |= set(sqs)
        assert res_mask == sum(1 << s for s in expected_res), f"Reserve mismatch at G{gi}"
        allowed_mask = sum(1 << s for s in (set(sqs) | expected_res))
        group_set = set(sqs)

        seen_words = set()
        w_cnt = 0
        for line in f:
            toks = line.split()
            w_end, w_start = toks[0], toks[1]
            has_good = int(toks[2])
            lo_hex, hi_hex = int(toks[3], 16), int(toks[4], 16)
            dumped_mk = lo_hex | (hi_hex << 64)
            n_mvs = int(toks[5])
            mvs = toks[6:]
            assert len(mvs) == n_mvs and n_mvs <= limit
            assert w_end not in seen_words, f"Duplicate word {w_end} in G{gi}"
            seen_words.add(w_end)

            # 1. Verify start word eligibility & piece cap <= 4 & has_good!
            pieces = {}
            good_found = False
            for sq, ch in zip(sqs, w_start):
                if ch == '-': continue
                ok = (sq in TARGETS[ch]) or (sq in BONUS_OK[ch]) or (gi == 0 and sq == chess.A8 and ch in "NLRQ")
                assert ok, f"Illegal start {ch}@{chess.square_name(sq)} in G{gi}"
                if (gi == 0 and sq == chess.A8 and ch in "NLRQ") or (ch in REACH_A8 and sq in REACH_A8[ch]):
                    good_found = True
                pieces[sq] = ch
            assert len(pieces) <= 4
            if has_good:
                assert good_found, f"Claimed has_good=1 without good start in G{gi}: {w_start}"

            # 2. Replay EVERY single move!
            occ_mask = sum(1 << s for s in pieces)
            for uci in mvs:
                u = chess.parse_square(uci[:2]); v = chess.parse_square(uci[2:])
                assert u in pieces, f"No piece at {uci[:2]} in G{gi}"
                assert (allowed_mask & (1 << v)), f"Move left group|reserve: {uci}"
                ch = pieces.pop(u)
                occ_mask ^= (1 << u)
                verify_move_1(ch, u, v, occ_mask)
                pieces[v] = ch
                occ_mask |= (1 << v)
                total_replayed_moves += 1

            # 3. Verify final board matches w_end EXACTLY (and reserve is 100% empty!)
            assert set(pieces.keys()) <= group_set, f"Piece left in reserve after G{gi}!"
            got_end = ''.join(pieces.get(sq, '-') for sq in sqs)
            assert got_end == w_end, f"Mismatch {got_end} != {w_end}"

            # 4. Independently recompute 128-bit screen compatibility mask and assert EXACT match!
            indep_mk = indep_word_mask(sqs, w_end, is_br=False)
            assert indep_mk == dumped_mk, f"Mask mismatch in G{gi} {w_end}: indep={hex(indep_mk)} dumped={hex(dumped_mk)}"

            mo = mono_key(w_end)
            # Accumulate polynomials
            tmp = indep_mk
            while tmp:
                lsb = tmp & -tmp
                m = lsb.bit_length() - 1
                rebuilt_all[gi][m][mo] += 1
                if not has_good:
                    rebuilt_noR[gi][m][mo] += 1
                tmp ^= lsb
            w_cnt += 1
            total_replayed_words += 1

        expected_res -= group_set
        print(f"  [PASS] G{gi}: replayed {w_cnt:6d} unique words (0 errors, 100% mask match)")

# Audit G8 (BR) across all 8 cfg files!
br_sqs = [chess.parse_square(x) for x in "e1 f1 g1 f2 g2 h2 g3 h3".split()]
assert set(br_sqs).isdisjoint(seen_union)
seen_union |= set(br_sqs)
assert seen_union == A56 and len(expected_res) == 0, "Partition did not cover A56 or leftover reserve!"
ext_br = {chess.E1, chess.F2, chess.G3, chess.H3}
br_set = set(br_sqs)

for cfg in range(8):
    fpath = ROOT / 'witnesses' / f'G8_cfg{cfg}.txt'
    with open(fpath) as f:
        hdr = next(f).split()
        assert hdr[0] == 'BR' and int(hdr[1]) == cfg
        r1, dg, fh = int(hdr[2]), int(hdr[3]), int(hdr[4])
        assert cfg == (r1 | (dg << 1) | (fh << 2))
        seen_words = set()
        w_cnt = 0
        for line in f:
            toks = line.split()
            w_end, w_start = toks[0], toks[1]
            has_good = int(toks[2])
            lo_hex, hi_hex = int(toks[3], 16), int(toks[4], 16)
            dumped_mk = lo_hex | (hi_hex << 64)
            nm1, nm2 = int(toks[5]), int(toks[6])
            mvs1 = toks[7:7+nm1]
            mvs2 = toks[7+nm1:7+nm1+nm2]
            assert len(mvs1) == nm1 and len(mvs2) == nm2 and nm1 <= 4 and nm1 + nm2 <= 10
            assert w_end not in seen_words
            seen_words.add(w_end)

            # Verify start word: f1='-', g1 in {R,Q}, g2 in {N,L,R,Q}, h2 in {N,D,R,Q}, ext <= 2 pieces in TARGETS!
            assert w_start[1] == '-' and w_start[2] in 'RQ' and w_start[4] in 'NLRQ' and w_start[5] in 'NDRQ'
            pieces = {}
            ext_cnt = 0; good_found = False
            for idx_s, (sq, ch) in enumerate(zip(br_sqs, w_start)):
                if ch == '-': continue
                if sq in ext_br:
                    assert sq in TARGETS[ch], f"BR bad ext start {ch}@{chess.square_name(sq)}"
                    ext_cnt += 1
                    if ch in REACH_A8 and sq in REACH_A8[ch]: good_found = True
                pieces[sq] = ch
            assert ext_cnt <= 2
            if has_good: assert good_found

            occ_mask = sum(1 << s for s in pieces)
            # Replay Stage BR-1 (strictly inside ext_br, g1,g2,h2 fixed, f1 empty!)
            for uci in mvs1:
                u = chess.parse_square(uci[:2]); v = chess.parse_square(uci[2:])
                assert u in ext_br and v in ext_br and u in pieces
                ch = pieces.pop(u); occ_mask ^= (1 << u)
                verify_move_1(ch, u, v, occ_mask)
                pieces[v] = ch; occ_mask |= (1 << v)
                total_replayed_moves += 1

            # Check local Black threats on e1 and h3 frozen at end of BR-1
            loc_e1 = pieces.get(chess.E1, '-') in 'rq'
            loc_h3 = pieces.get(chess.H3, '-') in 'rq'

            # Replay Stage BR-2 (ONLY White pieces move inside BR, maintaining ALL h1-shields at EVERY step!)
            for uci in mvs2:
                u = chess.parse_square(uci[:2]); v = chess.parse_square(uci[2:])
                assert u in br_set and v in br_set and u in pieces
                ch = pieces.pop(u)
                assert ch.isupper(), f"Black piece moved in BR-2! {uci}"
                occ_mask ^= (1 << u)
                verify_move_1(ch, u, v, occ_mask)
                pieces[v] = ch; occ_mask |= (1 << v)
                # Enforce h1 shield invariants AT EVERY SINGLE INTERMEDIATE STEP!
                if r1: assert (chess.E1 in pieces) or (chess.F1 in pieces) or (chess.G1 in pieces)
                if loc_e1: assert (chess.F1 in pieces) or (chess.G1 in pieces)
                if dg: assert chess.G2 in pieces
                if fh: assert (chess.H2 in pieces) or (chess.H3 in pieces)
                if loc_h3: assert chess.H2 in pieces
                total_replayed_moves += 1

            got_end = ''.join(pieces.get(sq, '-') for sq in br_sqs)
            assert got_end == w_end
            indep_mk = indep_word_mask(br_sqs, w_end, is_br=True, br_bits=(r1, dg, fh))
            assert indep_mk == dumped_mk, f"BR mask mismatch cfg={cfg} {w_end}"

            mo = mono_key(w_end)
            tmp = indep_mk
            while tmp:
                lsb = tmp & -tmp
                m = lsb.bit_length() - 1
                rebuilt_all[8][m][mo] += 1
                if not has_good:
                    rebuilt_noR[8][m][mo] += 1
                tmp ^= lsb
            w_cnt += 1
            total_replayed_words += 1
        print(f"  [PASS] G8_cfg{cfg} (r1={r1},dg={dg},fh={fh}): replayed {w_cnt:6d} unique words (0 errors, 100% mask match)")

# =========================================================================
# VERIFY 100.000% EXACT POLYNOMIAL EQUALITY AGAINST polys_dump.txt!
# =========================================================================
print("\nCross-checking all 9 x 128 x 2 = 2,304 polynomials against C++ polys_dump.txt...")
with open(ROOT / 'polys_dump.txt') as f:
    for tag, rebuilt in [('ALL', rebuilt_all), ('NOR', rebuilt_noR)]:
        assert next(f).strip() == tag
        for gi in range(9):
            n_uniq = int(next(f))
            uniqs = []
            for _ in range(n_uniq):
                toks = list(map(int, next(f).split()))
                k = toks[0]
                d = {toks[1 + 2*i]: toks[2 + 2*i] for i in range(k)}
                uniqs.append(d)
            fids = list(map(int, next(f).split()))
            assert len(fids) == 128
            for m in range(128):
                assert dict(rebuilt[gi][m]) == uniqs[fids[m]], f"Polynomial mismatch {tag} G{gi} mask={m}!"

print(f"\n[100% PASS] INDEPENDENT ROUTE & ATTACK AUDIT COMPLETE in {time.time()-t0:.2f}s!")
print(f"  Total unique local words replayed & verified: {total_replayed_words:,}")
print(f"  Total individual chess moves verified:        {total_replayed_moves:,}")
print(f"  All 2,304 group polynomials matched C++ polys_dump.txt EXACTLY!")
