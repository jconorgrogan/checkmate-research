#!/Users/computer/checkmate-work/.venv/bin/python3
"""
SA-52 Round-2 Part 4:
1. TRUE Zero-Fixed-Point Max-Cycle Adversarial Step 3+4 Optimizer (putting ch2 != ch1 on every occupied square
   to defeat `common = cs & gs` and maximize actual quiet plies via long-distance cycles + 8 bonus launches!).
2. Inspect WHY `R=5, r=5` hit 152 mv (279 pl) in Step 2+2.5, and push Step 2+2.5 even higher across
   the full extremal frontier (max N+n, max R+r, max bishops, max mixed, ALL 256 shields!).
3. Test if ANY valid (inv, shield, ext_goal, bonus_list) breaks execute_post_opening_to_a8Q (hm >= 150)
   OR crashes plan_step2 / plan_step25!
"""
import sys, time, random
from collections import Counter
import chess

sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import factored_opening as fo
import verify_factored_universal as vfu

assert __debug__
KEYS = ('N','D','L','R','Q','n','d','l','r','q')

BONUS_OK = {
    chess.G5: {'N','Q','R','n','q','r'},
    chess.G4: {'N','Q','n','q'},
    chess.F5: {'N','Q','n','q'},
    chess.B6: {'N','Q','n','q'},
    chess.C4: {'N','Q','n','q'},
    chess.D7: {'N','Q','n','q'},
    chess.E2: {'N','Q','n','q'},
    chess.B2: {'N','Q','n','q'},
}

# Precompute pairwise H-distances for all piece types
HDIST = {}
for ch in 'NDLRQndlrq':
    HDIST[ch] = {}
    for u in fo.TARGETS[ch]:
        for v in fo.TARGETS[ch]:
            p = fo.strict_bfs_path(ch, u, v, fo.H_SET)
            HDIST[ch][(u, v)] = len(p)

def count_stream_plies(moves):
    if not moves: return 0
    plies = 0; turn = chess.WHITE
    for ch, u, v in moves:
        col = fo.CHAR_TO_COL[ch]
        if turn != col:
            plies += 1; turn = col
        plies += 1; turn = not col
    return plies

def build_max_step34(p25, n_trials=200, seed=52):
    """Hill-climb / randomized search for a 100% VALID (ext_goal, bonus_list) maximizing Step 3+4 quiet plies!
    Explicitly avoids fixed points (`ext_goal[u] != p25[u]`) and pushes pieces to maximally distant squares & cycles!"""
    rng = random.Random(seed)
    cnt = Counter(p25.values())
    cur_occ = set(p25.keys())
    best = None

    for tr in range(n_trials):
        rem = Counter(cnt)
        bonus_list = []
        # Try 8 bonus (maximizes Step 4) or 0..7 bonus (maximizes Step 3 cycles)
        target_nb = [8, 8, 7, 6, 4, 0][tr % 6]
        # Prefer knights/rooks/queens on bonus squares
        for bsq in fo.BONUS_ORDER:
            if len(bonus_list) >= target_nb: break
            cands = [ch for ch in ('N','n','R','r','Q','q') if ch in BONUS_OK[bsq] and rem[ch] > 0]
            if cands:
                # Pick randomly among top knight/rook/queen candidates
                ch = cands[0] if tr % 2 == 0 else rng.choice(cands)
                bonus_list.append((bsq, ch))
                rem[ch] -= 1

        # Build ext_goal with ZERO fixed points!
        # Order piece types from tightest domain to loosest: L, l, D, d, R, r, n, N, Q, q
        ext_goal = {}
        used = set()
        ok = True
        types_order = ['L','l','D','d','R','r','n','N','Q','q']
        for ch in types_order:
            k = rem[ch]
            if k == 0: continue
            cur_same = [sq for sq, c in p25.items() if c == ch]
            avail = [s for s in fo.TARGETS[ch] if s not in used]
            if len(avail) < k: ok = False; break
            # Score every available target square s:
            # - HUGE penalty if p25.get(s) == ch (would be a FIXED POINT!)
            # - BONUS if s is occupied by a DIFFERENT piece type in p25 (creates cycles!)
            # - BONUS for large min/avg HDIST from cur_same!
            scored = []
            for s in avail:
                is_fp = (p25.get(s) == ch)
                is_cross_occ = (s in cur_occ and not is_fp)
                avg_d = sum(HDIST[ch][(u, s)] for u in cur_same) / max(1, len(cur_same))
                # Add jitter so trials explore diverse cycle structures
                jitter = rng.random() * (0.5 if tr < n_trials // 2 else 2.0)
                score = (-100 if is_fp else 0) + (3.0 if is_cross_occ else 0.0) + avg_d + jitter
                scored.append((score, s))
            scored.sort(reverse=True)
            for _, s in scored[:k]:
                ext_goal[s] = ch; used.add(s)
        if not ok: continue
        m34 = fo.plan_phase1_cycles_first(p25, ext_goal, bonus_list)
        pl = count_stream_plies(m34)
        if best is None or pl > best[0]:
            best = (pl, len(m34), m34, ext_goal, bonus_list)
    return best

def main():
    t0 = time.time()
    all_invs = vfu.enumerate_all_228052_inventories()

    # 1. Inspect the 152-mv board AND search even harder across high-N, high-R, high-D/L inventories!
    all_shields = [(tg1, tg2, th2, tg7, th7)
                   for tg1 in (chess.ROOK, chess.QUEEN)
                   for tg2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN)
                   for th2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN)
                   for tg7 in (chess.BISHOP, chess.KNIGHT)
                   for th7 in (chess.QUEEN, chess.ROOK, chess.BISHOP, chess.KNIGHT)]
    all5_shields = [s for s in all_shields if s[0]==chess.QUEEN and s[1]!=chess.BISHOP and s[2]!=chess.QUEEN and s[3]==chess.KNIGHT and s[4]!=chess.QUEEN]

    # Targeted high-ply inventory grid
    invs28 = all_invs[28]
    cands = [
        (2,1,2,5,2, 2,1,2,5,2),
        (5,1,1,5,2, 5,1,1,2,1), # high N + R
        (8,1,1,2,2, 6,1,1,1,1), # max N + n
    ]
    # Add max N+n, max R+r, max R+N, max bishops+R
    cands += sorted(invs28, key=lambda t: (t[0]+t[5], t[3]+t[8]), reverse=True)[:10]
    cands += sorted(invs28, key=lambda t: (t[3]+t[8], t[1]+t[2]+t[6]+t[7]), reverse=True)[:10]
    cands += sorted(invs28, key=lambda t: (min(t[0]+t[3], t[5]+t[8]), t[0]+t[5]), reverse=True)[:10]
    # Also scan 200 random 28p inventories with the #1 worst shield (5,2,4,2,3) = (Q, N, R, n, l)!
    rng = random.Random(314159)
    cands += rng.sample(invs28, 120)
    # Filter to valid
    vset = set(invs28)
    unique_cands = []
    seen = set()
    for t in cands:
        if t in vset and t not in seen:
            seen.add(t); unique_cands.append(t)

    top_boards = []
    for ci, tup in enumerate(unique_cands):
        inv = dict(zip(KEYS, tup))
        eng0 = fo.build_opening_factored(inv, 28)
        m2, p2 = fo.plan_step2_park_into_E(eng0.b)
        sh_list = all5_shields if ci < 25 else [(chess.QUEEN, chess.KNIGHT, chess.ROOK, chess.KNIGHT, chess.BISHOP),
                                                (chess.QUEEN, chess.ROOK, chess.KNIGHT, chess.KNIGHT, chess.ROOK),
                                                (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.BISHOP)]
        for sh in sh_list:
            tg1, tg2, th2, tg7, th7 = sh
            need = Counter()
            need[{chess.ROOK:'R', chess.QUEEN:'Q'}[tg1]] += 1
            need[{chess.KNIGHT:'N', chess.BISHOP:'L', chess.ROOK:'R', chess.QUEEN:'Q'}[tg2]] += 1
            need[{chess.KNIGHT:'N', chess.BISHOP:'D', chess.ROOK:'R', chess.QUEEN:'Q'}[th2]] += 1
            need[{chess.BISHOP:'d', chess.KNIGHT:'n'}[tg7]] += 1
            need[{chess.QUEEN:'q', chess.ROOK:'r', chess.BISHOP:'l', chess.KNIGHT:'n'}[th7]] += 1
            if any(need[k] > (inv[k] - (1 if k == 'Q' else 0)) for k in need):
                continue
            m25_W, m25_B, p25 = fo.plan_step25_shield_swaps_via_H(p2, *sh)
            comb_mv = len(m2) + len(m25_W) + len(m25_B)
            comb_pl = count_stream_plies(m2 + m25_W + m25_B)
            if len(top_boards) < 12 or comb_pl > top_boards[-1][0]:
                top_boards.append((comb_pl, comb_mv, inv, sh, eng0, p25, len(m2), len(m25_W), len(m25_B)))
                top_boards.sort(key=lambda x: x[0], reverse=True)
                top_boards = top_boards[:12]

    # Also add max-(N+n) inventory explicitly so we test max-Step-3+4 too!
    max_nn_tup = max(invs28, key=lambda t: (t[0]+t[5], t[3]+t[8]))
    inv_nn = dict(zip(KEYS, max_nn_tup))
    eng_nn = fo.build_opening_factored(inv_nn, 28)
    m2_nn, p2_nn = fo.plan_step2_park_into_E(eng_nn.b)
    sh_nn = (chess.QUEEN, chess.KNIGHT, chess.ROOK, chess.KNIGHT, chess.BISHOP)
    m25W_nn, m25B_nn, p25_nn = fo.plan_step25_shield_swaps_via_H(p2_nn, *sh_nn)
    top_boards.append((count_stream_plies(m2_nn+m25W_nn+m25B_nn), len(m2_nn)+len(m25W_nn)+len(m25B_nn),
                       inv_nn, sh_nn, eng_nn, p25_nn, len(m2_nn), len(m25W_nn), len(m25B_nn)))

    print(f"Found top {len(top_boards)} worst Step2+2.5 boards (max={top_boards[0][0]} pl / {top_boards[0][1]} mv) in {time.time()-t0:.1f}s!", flush=True)
    print(f"Running TRUE zero-fixed-point max-cycle Step 3+4 attack (250 trials each x 4 phases)...", flush=True)

    global_max_hm = 0; global_max_m_all = 0; global_max_post_pl = 0; breaks = []
    for rank, (comb_pl, comb_mv, inv, sh, eng0, p25, lm2, l25W, l25B) in enumerate(top_boards, 1):
        s34_pl, s34_mv, m34, ext_goal, bonus_list = build_max_step34(p25, n_trials=250, seed=500 + rank)
        tot_mv = comb_mv + s34_mv
        est_pl = comb_pl + s34_pl
        global_max_m_all = max(global_max_m_all, tot_mv)
        print(f"  Rank {rank:2d}: inv={tuple(inv[k] for k in KEYS)} s2+25={comb_mv}mv/{comb_pl}pl (s2={lm2},w={l25W},b={l25B}) + s34={s34_mv}mv/{s34_pl}pl => tot={tot_mv}mv/~{est_pl}pl (end_hm={eng0.b.halfmove_clock})", flush=True)

        for w_need in (chess.G1, chess.F1):
            for b_need in (chess.G8, chess.F8):
                eng_c = fo.BoxEngine(eng0.b)
                eng_c.moves = list(eng0.moves); eng_c.max_hm = eng0.max_hm
                try:
                    peaks = fo.execute_post_opening_to_a8Q(eng_c, sh[0], sh[1], sh[2], sh[3], sh[4], ext_goal, bonus_list, w_need, b_need)
                    pk = max(eng_c.max_hm, max(peaks.values()))
                    post_pl = len(eng_c.moves) - len(eng0.moves)
                    global_max_hm = max(global_max_hm, pk)
                    global_max_post_pl = max(global_max_post_pl, post_pl)
                    if pk >= 129 or post_pl >= 480:
                        print(f"     [STRESS] phase=({chess.square_name(w_need)},{chess.square_name(b_need)}): max_hm={pk}, post_pl={post_pl}, peaks={peaks}", flush=True)
                except Exception as e:
                    breaks.append((rank, inv, sh, chess.square_name(w_need), chess.square_name(b_need), comb_mv, comb_pl, s34_mv, s34_pl, repr(e)))
                    print(f"     [!!! BROKEN !!!] phase=({chess.square_name(w_need)},{chess.square_name(b_need)}): {e}", flush=True)

    print(f"\n=== TRUE CLOCK ATTACK SUMMARY ({time.time()-t0:.1f}s) ===")
    print(f"  Global max Step 2+2.5 plies:   {max(x[0] for x in top_boards)} pl ({max(x[1] for x in top_boards)} mv)")
    print(f"  Global max |M_ALL|:            {global_max_m_all} moves")
    print(f"  Global max post-opening plies: {global_max_post_pl} plies")
    print(f"  Global max halfmove_clock:     {global_max_hm} (< 150?)")
    print(f"  TOTAL BREAKS:                  {len(breaks)}")
    for b in breaks[:5]: print("   BREAK:", b)

if __name__ == '__main__':
    main()
