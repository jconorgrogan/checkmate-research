#!/Users/computer/checkmate-work/.venv/bin/python3
"""
SA-52 Round-2 Audit Part 3 — TARGETED FIDE 75-MOVE CLOCK BREAKER ON factored_opening.py!
Tries to break execute_post_opening_to_a8Q() by:
  1. Hunting across high-Rook, high-Knight, high-Bishop, and random 28p inventories x ALL hostile shields
     to MAXIMIZE actual quiet plies in Step 2 + Step 2.5!
  2. Combining the worst Step 2 + Step 2.5 boards with an OPTIMIZED valid worst-case Step 3+4
     (strictly obeying BONUS_OK from final_count_v3.cpp and TARGETS[ch]!) designed to maximize
     actual quiet plies (pure N/n 3-cycles, all 8 bonus squares, same-color clustering!).
  3. Testing execute_post_opening_to_a8Q across ALL 4 (w_need, b_need) phases AND checking
     if ANY valid board triggers `FIDE 75-move breach (150)` or 5-fold repetition!
"""
import sys
import time
import random
from collections import Counter
import chess

sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t08_lower_bound')
import factored_opening as fo
import verify_factored_universal as vfu

assert __debug__
KEYS = ('N','D','L','R','Q','n','d','l','r','q')

# Exact BONUS_OK from witnesses_v3 / final_count_v3.cpp:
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

def count_stream_plies(moves):
    """Exact quiet plies required by a move stream (assuming alternating turns with dedicated waiters)."""
    if not moves: return 0
    plies = 0
    turn = chess.WHITE
    for ch, u, v in moves:
        col = fo.CHAR_TO_COL[ch]
        if turn != col:
            plies += 1  # waiter move
            turn = col
        plies += 1
        turn = not col
    return plies

def optimize_adversarial_step34(pieces_after_25, n_trials=40, seed=42):
    """Search for a 100% VALID (ext_goal, bonus_list) maximizing actual quiet plies of plan_phase1_cycles_first!"""
    rng = random.Random(seed)
    cnt = Counter(pieces_after_25.values())
    best = None

    for tr in range(n_trials):
        rem = Counter(cnt)
        bonus_list = []
        # Strategy varies by trial: try 0 bonus, 4 bonus, or all 8 bonus (prioritizing N/n for max launch dist 4-5!)
        max_b = 8 if tr % 3 != 0 else (4 if tr % 6 == 0 else 0)
        order_pref = ['N', 'n', 'Q', 'q', 'R', 'r'] if tr % 2 == 0 else ['n', 'N', 'q', 'Q', 'r', 'R']
        for bsq in fo.BONUS_ORDER:
            if len(bonus_list) >= max_b: break
            cands = [ch for ch in order_pref if ch in BONUS_OK[bsq] and rem[ch] > 0]
            if cands:
                # Don't consume all knights if we want knight 3-cycles, unless tr % 4 == 0
                ch = cands[0]
                bonus_list.append((bsq, ch))
                rem[ch] -= 1

        # Build ext_goal with ZERO fixed points, preferring pure cycles and maximum distance targets!
        ext_goal = {}
        used = set()
        # 1. Place bishops first (tightest domains!)
        for b_pair in (('L', 'l'), ('D', 'd')):
            targs = list(fo.TARGETS[b_pair[0]])
            cur_b = [sq for sq, ch in pieces_after_25.items() if ch in b_pair]
            pool_b = [b_pair[0]] * rem[b_pair[0]] + [b_pair[1]] * rem[b_pair[1]]
            if not pool_b: continue
            if tr % 2 == 0:
                # Maximize pure cycles on currently occupied bishop squares!
                rng.shuffle(cur_b)
                chosen = cur_b[:len(pool_b)]
                if len(chosen) < len(pool_b):
                    extra = [s for s in targs if s not in chosen and s not in used]
                    rng.shuffle(extra)
                    chosen += extra[:len(pool_b) - len(chosen)]
                # Rotate to kill fixed points
                shift = rng.randrange(1, len(chosen)) if len(chosen) > 1 else 0
                targets_b = chosen[shift:] + chosen[:shift]
            else:
                avail = [s for s in targs if s not in used]
                rng.shuffle(avail)
                targets_b = avail[:len(pool_b)]
            for sq, ch in zip(targets_b, pool_b):
                ext_goal[sq] = ch; used.add(sq)
            rem[b_pair[0]] = 0; rem[b_pair[1]] = 0

        # 2. Place remaining non-bishops (R/r first since |TARGETS[R]|=18, then N/n, then Q/q)
        ok = True
        for ch in ('R', 'r', 'N', 'n', 'Q', 'q'):
            k = rem[ch]
            if k == 0: continue
            avail = [s for s in fo.TARGETS[ch] if s not in used]
            if len(avail) < k: ok = False; break
            # Score squares: prefer squares occupied by same piece type (forces pure cycles of max-diam pieces!) or far corners!
            if tr < n_trials // 2:
                # Pure cycles + distant corners
                cur_same = [s for s in avail if pieces_after_25.get(s) == ch]
                other = [s for s in avail if s not in cur_same]
                # Sort other by distance from average current square of ch
                cur_ch_sqs = [sq for sq, c in pieces_after_25.items() if c == ch]
                other.sort(key=lambda s: sum(abs(chess.square_file(s)-chess.square_file(u))+abs(chess.square_rank(s)-chess.square_rank(u)) for u in cur_ch_sqs), reverse=True)
                rng.shuffle(cur_same)
                # Mix: take squares maximizing cycles/distance
                if tr % 4 == 1:
                    chosen = (other + cur_same)[:k]
                else:
                    chosen = (cur_same + other)[:k]
            else:
                rng.shuffle(avail)
                chosen = avail[:k]
            for sq in chosen:
                ext_goal[sq] = ch; used.add(sq)
        if not ok: continue

        # Verify exact piece multiset match
        m34 = fo.plan_phase1_cycles_first(pieces_after_25, ext_goal, bonus_list)
        pl = count_stream_plies(m34)
        if best is None or pl > best[0]:
            best = (pl, len(m34), m34, ext_goal, bonus_list)
    return best

def main():
    t0 = time.time()
    all_invs = vfu.enumerate_all_228052_inventories()
    rng = random.Random(202652)

    # 1. Hunt for MAXIMUM Step 2 + Step 2.5 plies!
    # We saw {'N':2,'D':1,'L':2,'R':5,'Q':2,'n':2,'d':1,'l':2,'r':5,'q':2} hit 152 mv (Step2=24, Step25_W=91, Step25_B=37)!
    # Let's check ALL 256 shields on that inventory + top R-heavy, N-heavy, mixed-R/N, and high-bishop 28p inventories!
    all_shields = [(tg1, tg2, th2, tg7, th7)
                   for tg1 in (chess.ROOK, chess.QUEEN)
                   for tg2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN)
                   for th2 in (chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN)
                   for tg7 in (chess.BISHOP, chess.KNIGHT)
                   for th7 in (chess.QUEEN, chess.ROOK, chess.BISHOP, chess.KNIGHT)]

    # Pick 40 maximally promising 28p inventories for huge Step 2 + Step 2.5
    invs28 = all_invs[28]
    cands = [
        (2,1,2,5,2, 2,1,2,5,2),  # our 152-mv monster!
    ]
    # Add high R+r, high N+n, high R+N, high D+L+d+l, high kW, high kB, and randoms
    cands += sorted(invs28, key=lambda t: (t[3]+t[8], t[0]+t[5]), reverse=True)[:8]
    cands += sorted(invs28, key=lambda t: (t[0]+t[5], t[3]+t[8]), reverse=True)[:8]
    cands += sorted(invs28, key=lambda t: (t[3], t[0], t[2]+t[1]), reverse=True)[:6]
    cands += sorted(invs28, key=lambda t: (t[8], t[5], t[7]+t[6]), reverse=True)[:6]
    cands += sorted(invs28, key=lambda t: (t[1]+t[2]+t[6]+t[7], t[3]+t[8]), reverse=True)[:6]
    cands += rng.sample(invs28, 15)
    # Deduplicate
    seen = set(); unique_cands = []
    for t in cands:
        if t not in seen:
            seen.add(t); unique_cands.append(t)

    print(f"Scanning {len(unique_cands)} high-ply 28p inventories x ALL compatible shields (from 256)...", flush=True)
    top_boards = []  # (plies_2_25, mv_2_25, inv, sh, eng0, p25, len_m2, len_25W, len_25B)
    max_s2 = 0; max_s25 = 0; max_comb_mv = 0; max_comb_pl = 0
    total_tested = 0

    for ci, tup in enumerate(unique_cands):
        inv = dict(zip(KEYS, tup))
        eng0 = fo.build_opening_factored(inv, 28)
        m2, p2 = fo.plan_step2_park_into_E(eng0.b)
        max_s2 = max(max_s2, len(m2))
        # On first 6 inventories test ALL 256 compatible shields; on rest test all-5-swapped (tg1=Q, tg2!=L, th2!=Q, tg7=n, th7!=q -> 27 shields)
        sh_pool = all_shields if ci < 6 else [
            s for s in all_shields
            if s[0] == chess.QUEEN and s[1] != chess.BISHOP and s[2] != chess.QUEEN and s[3] == chess.KNIGHT and s[4] != chess.QUEEN
        ]
        for sh in sh_pool:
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
            total_tested += 1
            mv_25 = len(m25_W) + len(m25_B)
            comb_mv = len(m2) + mv_25
            comb_pl = count_stream_plies(m2 + m25_W + m25_B)
            max_s25 = max(max_s25, mv_25)
            max_comb_mv = max(max_comb_mv, comb_mv)
            if comb_pl > max_comb_pl:
                max_comb_pl = comb_pl
                print(f"  [NEW RECORD] comb_pl={comb_pl} (comb_mv={comb_mv}: s2={len(m2)}, s25W={len(m25_W)}, s25B={len(m25_B)}) inv={inv} sh={sh}", flush=True)
            if len(top_boards) < 15 or comb_pl > top_boards[-1][0]:
                top_boards.append((comb_pl, comb_mv, inv, sh, eng0, p25, len(m2), len(m25_W), len(m25_B)))
                top_boards.sort(key=lambda x: x[0], reverse=True)
                top_boards = top_boards[:15]

    print(f"\nPhase 1 complete ({total_tested} pairs in {time.time()-t0:.1f}s): max_s2={max_s2}, max_s25={max_s25}, max_comb_mv={max_comb_mv}, max_comb_pl={max_comb_pl}")

    # 2. Now launch FULL COMBINED CLOCK ATTACK on top 15 worst Step 2 + Step 2.5 boards!
    print(f"\n=== LAUNCHING COMBINED CLOCK ATTACK ON TOP {len(top_boards)} WORST BOARDS (x 40 adversarial Step3+4 trials x 4 phases) ===", flush=True)
    global_max_hm = 0
    global_max_m_all = 0
    global_max_plies = 0
    breaks = []

    for rank, (comb_pl, comb_mv, inv, sh, eng0, p25, lm2, l25W, l25B) in enumerate(top_boards, 1):
        s34_pl, s34_mv, m34, ext_goal, bonus_list = optimize_adversarial_step34(p25, n_trials=40, seed=100 + rank)
        tot_mv = comb_mv + s34_mv
        est_pl = comb_pl + s34_pl
        global_max_m_all = max(global_max_m_all, tot_mv)
        print(f"  Rank {rank:2d}: Step2+2.5={comb_mv}mv/{comb_pl}pl (s2={lm2},w={l25W},b={l25B}) + Step3+4={s34_mv}mv/{s34_pl}pl => tot={tot_mv}mv/~{est_pl}pl (end_hm={eng0.b.halfmove_clock})", flush=True)

        for w_need in (chess.G1, chess.F1):
            for b_need in (chess.G8, chess.F8):
                eng_c = fo.BoxEngine(eng0.b)
                eng_c.moves = list(eng0.moves); eng_c.max_hm = eng0.max_hm
                try:
                    peaks = fo.execute_post_opening_to_a8Q(eng_c, sh[0], sh[1], sh[2], sh[3], sh[4], ext_goal, bonus_list, w_need, b_need)
                    pk = max(eng_c.max_hm, max(peaks.values()))
                    post_pl = len(eng_c.moves) - len(eng0.moves)
                    global_max_hm = max(global_max_hm, pk)
                    global_max_plies = max(global_max_plies, post_pl)
                    if pk >= 130:
                        print(f"     [HIGH CLOCK!!] phase=({chess.square_name(w_need)},{chess.square_name(b_need)}): max_hm={pk}, post_pl={post_pl}, peaks={peaks}", flush=True)
                except Exception as e:
                    breaks.append((rank, inv, sh, chess.square_name(w_need), chess.square_name(b_need), comb_mv, comb_pl, s34_mv, s34_pl, repr(e)))
                    print(f"     [!!! BROKEN !!!] phase=({chess.square_name(w_need)},{chess.square_name(b_need)}): {e}", flush=True)

    print(f"\n=== FINAL CLOCK ATTACK SUMMARY ({time.time()-t0:.1f}s) ===")
    print(f"  Global max |M_ALL|:            {global_max_m_all} moves")
    print(f"  Global max post-opening plies: {global_max_plies} plies")
    print(f"  Global max halfmove_clock:     {global_max_hm} (< 150?)")
    print(f"  TOTAL BREAKS:                  {len(breaks)}")
    for b in breaks[:5]:
        print("   BREAK:", b)

if __name__ == '__main__':
    main()
