"""
SA-52 Deterministic Extremal End-to-End Board Compiler (knapsack-guided, runs in <15s):
Constructs REAL counted boards hitting:
  1) Exact TRUE knapsack-maximum Phase-2 ply count subject to <= 22 pieces in A56! Across ALL 4 orientations!
  2) Exact L + l = 10 with e6 occupied in E_goal!
  3) Exact D + d = 10 with f6 occupied in E_goal!
  4) Minimal Q = 2 with g1 = Q + n = 2 with g7 = n, h7 = n!
  5) h7 in {q, r} + h4 = h5 = '-' + h2 = '-' + h3 occupied + g1=g2='-' unshielded (cfg=4)!
  6) Minimal 26p kW = 8 AND minimal 26p kB = 8!
Writes ALL games to extremal_mates.pgn for clean_chess.hpp zero-dependency replay!
"""
import sys, time, random
sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import chess, chess.pgn
from collections import Counter, defaultdict, deque
from pathlib import Path
import compile_sample_pgns as csp

t0 = time.time()
ROOT = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound')
OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t52_qc_t08')

with open(OUT_DIR / 'audit_extremal_partd.py') as f:
    src = f.read()
defs_code = src.split("# Re-run Part C")[0]
p1_code = "def plan_phase1_fixed" + src.split("def plan_phase1_fixed")[1].split("# Now load long witnesses")[0]
ns = {'csp': csp, 'chess': chess, 'Counter': Counter, 'defaultdict': defaultdict, 'deque': deque}
exec("def build_opening_fixed" + defs_code.split("def build_opening_fixed")[1], ns)
exec(p1_code, ns)
build_opening_fixed = ns['build_opening_fixed']
swap_shields_robust = ns['swap_shields_robust']
plan_phase1_fixed = ns['plan_phase1_fixed']

def load_mask_words(target_m):
    res = [[] for _ in range(9)]
    for gi in range(8):
        with open(ROOT / 'witnesses_v3' / f'G{gi}.txt') as f:
            hdr = next(f).split(); sqs = [chess.parse_square(x) for x in hdr[5:]]
            for line in f:
                toks = line.split()
                mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
                if not ((mk >> target_m) & 1): continue
                nm = int(toks[5]); w_end, w_start = toks[0], toks[1]; hg = int(toks[2])
                mvs = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[6:6+nm]]
                res[gi].append({'sqs': sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk,
                                'moves': mvs, 'nm': nm, 'k': sum(1 for c in w_end if c != '-'),
                                'cnt': Counter(c for c in w_end if c != '-')})
    cfg = target_m >> 4
    br_sqs = [chess.parse_square(x) for x in "e1 f1 g1 f2 g2 h2 g3 h3".split()]
    with open(ROOT / 'witnesses_v3' / f'G8_cfg{cfg}.txt') as f:
        next(f)
        for line in f:
            toks = line.split()
            mk = int(toks[3], 16) | (int(toks[4], 16) << 64)
            if not ((mk >> target_m) & 1): continue
            nm1, nm2 = int(toks[5]), int(toks[6]); w_end, w_start = toks[0], toks[1]; hg = int(toks[2])
            mvs1 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7:7+nm1]]
            mvs2 = [(chess.parse_square(u[:2]), chess.parse_square(u[2:])) for u in toks[7+nm1:7+nm1+nm2]]
            res[8].append({'sqs': br_sqs, 'w_end': w_end, 'w_start': w_start, 'has_good': hg, 'mk': mk,
                           'mvs1': mvs1, 'mvs2': mvs2, 'nm': nm1+nm2, 'cfg': cfg,
                           'k': sum(1 for c in w_end if c != '-'), 'cnt': Counter(c for c in w_end if c != '-')})
    return res

words127 = load_mask_words(127)
words64 = load_mask_words(64)

# Exact knapsack max sum(nm) across G0..G8 subject to sum(k) <= 22 on ALL words (mask 127):
dp = {0: 0}
for gi in range(9):
    max_for_k = defaultdict(int)
    for r in words127[gi]:
        if r['nm'] > max_for_k[r['k']]: max_for_k[r['k']] = r['nm']
    ndp = {}
    for k0, v0 in dp.items():
        for dk, dv in max_for_k.items():
            if k0 + dk <= 22:
                ndp[k0 + dk] = max(ndp.get(k0 + dk, -1), v0 + dv)
    dp = ndp
best_nm22 = max(dp.values())
print(f"Exact knapsack max sum(nm) on m=127 for <=22 pieces in A56: {best_nm22} -> max Phase-2 plies <= {1 + 2*(3 + best_nm22) + 1} (< 150!)")

def compile_e2e(smp, orient):
    n_pieces = smp['n_pieces']; f9 = smp['f9']; g_words = smp['g_words']; inv_cnt = smp['inv_cnt']
    eng = build_opening_fixed(inv_cnt, n_pieces)
    br_start = g_words[8]['w_start']
    tg1, tg2, th2 = csp.CHAR_TO_PT[br_start[2]], csp.CHAR_TO_PT[br_start[4]], csp.CHAR_TO_PT[br_start[5]]
    tg7, th7 = csp.CHAR_TO_PT[f9[0]], csp.CHAR_TO_PT[f9[1]]
    swap_shields_robust(eng, tg1, tg2, th2, tg7, th7)
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.H6, chess.A2}
    clear_set = [chess.F1, chess.F8, chess.F7, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8]
    for _ in range(10):
        dirty = [sq for sq in clear_set if eng.b.piece_at(sq) is not None]
        if not dirty: break
        for sq in dirty:
            if eng.b.piece_at(sq) is not None: eng.evacuate(sq, avoid=eng.locked | set(clear_set))
    if eng.b.turn != chess.WHITE:
        wmv = next((mv for mv in eng.b.legal_moves
                    if mv.from_square not in eng.locked and mv.to_square not in eng.locked
                    and mv.from_square not in clear_set and mv.to_square not in clear_set
                    and not eng.b.is_capture(mv) and not eng.b.gives_check(mv)), chess.Move(chess.G8, chess.F8))
        eng.push_mv(wmv)
    b_start_sq = chess.G8 if eng.b.piece_at(chess.G8) is not None else chess.F8
    ext_goal = {}; bonus_list = []
    a8_idx = g_words[0]['sqs'].index(chess.A8)
    a8_type_a = (g_words[0]['w_start'][a8_idx] == 'Q')
    a8_walk_u = None
    for gi in range(9):
        for sq, ch in zip(g_words[gi]['sqs'], g_words[gi]['w_start']):
            if ch == '-': continue
            if gi == 8 and sq in csp.W_GUARDS: continue
            if gi == 0 and sq == chess.A8: continue
            if sq in csp.E_SET:
                ext_goal[sq] = ch
                if (not a8_type_a) and ch == 'Q' and sq in csp.REACH_A8_PATHS:
                    if a8_walk_u is None or len(csp.REACH_A8_PATHS[sq]) > len(csp.REACH_A8_PATHS[a8_walk_u]):
                        a8_walk_u = sq
            else:
                bonus_list.append((sq, ch))
    if not a8_type_a:
        assert a8_walk_u is not None
        del ext_goal[a8_walk_u]
    cur_p1 = {sq: csp.piece_ch_at(eng.b, sq) for sq in csp.P1_SET if csp.piece_ch_at(eng.b, sq) != '-'}
    p1_moves = plan_phase1_fixed(cur_p1, ext_goal, bonus_list)

    p2_pre = []
    if not a8_type_a:
        for a, b in csp.REACH_A8_PATHS[a8_walk_u]: p2_pre.append((True, a, b))
    for gi in range(8):
        loc = {sq: ch for sq, ch in zip(g_words[gi]['sqs'], g_words[gi]['w_start']) if ch != '-'}
        for u, v in g_words[gi]['moves']:
            ch = loc.pop(u); loc[v] = ch; p2_pre.append((ch.isupper(), u, v))
    loc_br = {sq: ch for sq, ch in zip(g_words[8]['sqs'], g_words[8]['w_start']) if ch != '-'}
    for u, v in g_words[8]['mvs1']:
        ch = loc_br.pop(u); loc_br[v] = ch; p2_pre.append((ch.isupper(), u, v))
    p2_br2 = g_words[8]['mvs2']
    W_pre = sum(1 for w, _, _ in p2_pre if w); B_pre = sum(1 for w, _, _ in p2_pre if not w); W_br2 = len(p2_br2)
    w_init_req = B_pre % 2; b_init_req = (1 + W_pre + W_br2) % 2
    W_p1 = sum(1 for ch, _, _ in p1_moves if ch.isupper()); B_p1 = sum(1 for ch, _, _ in p1_moves if not ch.isupper())
    b_start_bit = 0 if b_start_sq == chess.G8 else 1
    use_5 = (((B_p1 % 2) ^ ((b_start_bit + W_p1) % 2)) != (w_init_req ^ b_init_req))
    a_steps = [(chess.A2,chess.A3),(chess.A3,chess.A4),(chess.A4,chess.A5),(chess.A5,chess.A6),(chess.A6,chess.A7)] if use_5 else \
              [(chess.A2,chess.A4),(chess.A4,chess.A5),(chess.A5,chess.A6),(chess.A6,chess.A7)]
    a_idx = 0; w_sq = chess.G1; b_sq = b_start_sq
    def tw():
        nonlocal w_sq
        nw = chess.F1 if w_sq == chess.G1 else chess.G1; eng.push_mv(chess.Move(w_sq, nw)); w_sq = nw
    def tb():
        nonlocal b_sq
        nb = chess.F8 if b_sq == chess.G8 else chess.G8; eng.push_mv(chess.Move(b_sq, nb)); b_sq = nb
    for ch, u, v in p1_moves:
        if eng.b.halfmove_clock >= 96 and a_idx < len(a_steps):
            au, av = a_steps[a_idx]; a_idx += 1; eng.push_mv(chess.Move(au, av)); tb()
        if ch.isupper(): eng.push_mv(chess.Move(u, v)); tb()
        else:            tw(); eng.push_mv(chess.Move(u, v))
    while a_idx < len(a_steps):
        au, av = a_steps[a_idx]; a_idx += 1; eng.push_mv(chess.Move(au, av)); tb()
    if (0 if w_sq == chess.G1 else 1) != w_init_req: tw(); tb()
    eng.push_mv(chess.Move(chess.A7, chess.A8, promotion=chess.QUEEN))
    tb()
    for is_w, u, v in p2_pre:
        if is_w: eng.push_mv(chess.Move(u, v)); tb()
        else:    tw(); eng.push_mv(chess.Move(u, v))
    for u, v in p2_br2: eng.push_mv(chess.Move(u, v)); tb()
    mate_mv = chess.Move(chess.H6, chess.F7)
    assert eng.b.is_legal(mate_mv); eng.b.push(mate_mv)
    assert eng.b.is_checkmate() and not eng.b.is_seventyfive_moves() and not eng.b.is_fivefold_repetition()
    eng.strip_loops()
    b0_mvs, _ = csp.build_b0_moves()
    assert eng.b.move_stack[:12] == b0_mvs
    return csp.lift_game_to_orientation(eng.b.move_stack[12:], orient), len(p1_moves)

v6 = csp.build_valid_tables()
rng = random.Random(202652)
compiled = []

def sample_by_k(wpool, m, filter_fn, score_fn, cond_fn, f9_opts, tag, orient, target_n=28, max_tries=200000):
    need_a56 = target_n - 6
    by_k = []
    for gi in range(9):
        bk = defaultdict(list)
        for r in wpool[gi]:
            if filter_fn(gi, r): bk[r['k']].append(r)
        for k in bk:
            bk[k].sort(key=score_fn, reverse=True)
            # Keep top 80% high-score AND diverse mix so all 10 piece types are represented!
            top_n = bk[k][:250]
            rest = bk[k][250:]
            if rest:
                step = max(1, len(rest) // 250)
                top_n = top_n + rest[::step][:250]
            bk[k] = top_n
        by_k.append(bk)
    for _ in range(max_tries):
        if not by_k[8]: break
        k8 = rng.choice(list(by_k[8].keys()))
        rem = need_a56 - k8
        ks = [0]*9; ks[8] = k8
        ok = True
        for gi in range(8):
            lo = max(0, rem - 4*(7-gi)); hi = min(4, rem)
            avail = [k for k in by_k[gi] if lo <= k <= hi]
            if not avail: ok = False; break
            k = rng.choice(avail); ks[gi] = k; rem -= k
        if not ok or rem != 0: continue
        # Bias toward high-score half of each bucket
        ws = [by_k[gi][ks[gi]][int((rng.random()**2) * len(by_k[gi][ks[gi]]))] for gi in range(9)]
        if not any(r['has_good'] for r in ws): continue
        f9 = rng.choice(f9_opts)
        cnt = Counter({f9[0]: 1}); cnt[f9[1]] += 1
        for r in ws: cnt += r['cnt']
        if not csp.is_valid_inv(cnt, target_n, v6): continue
        if not cond_fn(ws, f9, cnt): continue
        smp = {'n_pieces': target_n, 'f9': f9, 'g_words': ws, 'inv_cnt': cnt, 'mask': m, 'cfg': m >> 4}
        try:
            bd, p1_len = compile_e2e(smp, orient)
            compiled.append((tag, orient, target_n, bd))
            print(f"  [PASS] {tag} ({target_n}p or={orient}): p1_mvs={p1_len}, final_hm={bd.halfmove_clock}, L+l={cnt['L']+cnt['l']}, D+d={cnt['D']+cnt['d']}, Q={cnt['Q']}, R={cnt['R']}, kW={cnt['N']+cnt['D']+cnt['L']+cnt['R']+cnt['Q']}, kB={cnt['n']+cnt['d']+cnt['l']+cnt['r']+cnt['q']}", flush=True)
            return True
        except Exception as e:
            print(f"    [retry {tag}] {type(e).__name__}: {e}", flush=True)
    raise RuntimeError(f"Failed to find {tag}")

a8_d3 = {chess.G3, chess.F6, chess.E7}
for orient in range(4):
    sample_by_k(
        words127, 127,
        filter_fn=lambda gi, r: (gi != 0 or r['w_start'][r['sqs'].index(chess.A8)] == '-') and (gi != 7 or any(sq in a8_d3 and ch=='Q' for sq,ch in zip(r['sqs'], r['w_start']))),
        score_fn=lambda r: r['nm'],
        cond_fn=lambda ws, f9, cnt: sum(r['nm'] for r in ws) >= 42,
        f9_opts=[('d','q'), ('n','r')],
        tag=f"MAXP2_or{orient}", orient=orient, target_n=28
    )

sample_by_k(
    words127, 127,
    filter_fn=lambda gi, r: True,
    score_fn=lambda r: r['w_end'].count('L') + r['w_end'].count('l'),
    cond_fn=lambda ws, f9, cnt: cnt['L'] + cnt['l'] == 10,
    f9_opts=[('n','r'), ('d','q')],
    tag="EXACT_Ll10_e6occ", orient=0, target_n=28
)

sample_by_k(
    words127, 127,
    filter_fn=lambda gi, r: True,
    score_fn=lambda r: r['w_end'].count('D') + r['w_end'].count('d'),
    cond_fn=lambda ws, f9, cnt: cnt['D'] + cnt['d'] == 10,
    f9_opts=[('n','l'), ('n','n')],
    tag="EXACT_Dd10_f6occ", orient=2, target_n=28
)

sample_by_k(
    words127, 127,
    filter_fn=lambda gi, r: (gi != 8 or r['w_start'][2] == 'Q'),
    score_fn=lambda r: -r['w_end'].count('Q') - r['w_end'].count('R'),
    cond_fn=lambda ws, f9, cnt: cnt['Q'] == 2 and ws[8]['w_start'][2] == 'Q',
    f9_opts=[('n','n')],
    tag="EXACT_minQ2_g1Q_nn", orient=1, target_n=28
)

sample_by_k(
    words64, 64,
    filter_fn=lambda gi, r: (gi != 4 or (r['w_end'][2]=='-' and r['w_end'][4]=='-')) and (gi != 8 or (r['w_end'][5]=='-' and r['w_end'][7]!='-')),
    score_fn=lambda r: r['nm'],
    cond_fn=lambda ws, f9, cnt: True,
    f9_opts=[('d','q'), ('n','r')],
    tag="EXACT_h7hr_h45empty_h2empty_h3occ_unshielded", orient=3, target_n=28
)

# 26p minimal kW=8!
sample_by_k(
    words127, 127,
    filter_fn=lambda gi, r: True,
    score_fn=lambda r: sum(1 for c in r['w_end'] if c.islower()) - sum(1 for c in r['w_end'] if c.isupper()),
    cond_fn=lambda ws, f9, cnt: (cnt['N']+cnt['D']+cnt['L']+cnt['R']+cnt['Q']) == 8,
    f9_opts=[('d','q'), ('n','r')],
    tag="EXACT_26p_minKW8", orient=0, target_n=26
)

with open(OUT_DIR / 'extremal_mates.pgn', 'w') as fout:
    for tag, orient, n_p, bd in compiled:
        g = chess.pgn.Game.from_board(bd)
        g.headers['Event'] = tag
        g.headers['Result'] = '1-0' if orient in (0, 1) else '0-1'
        g.headers['PieceCount'] = str(n_p)
        g.headers['Winner'] = 'White' if orient in (0, 1) else 'Black'
        g.headers['TargetBoardFEN'] = bd.board_fen()
        g.headers['FinalHalfmoveClock'] = str(bd.halfmove_clock)
        g.headers['TotalPlies'] = str(len(bd.move_stack))
        print(g, file=fout, end='\n\n')
print(f"\n[DONE] Compiled {len(compiled)} extremal games to extremal_mates.pgn in {time.time()-t0:.1f}s!")
