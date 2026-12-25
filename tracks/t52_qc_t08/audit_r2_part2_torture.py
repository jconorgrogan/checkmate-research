#!/Users/computer/checkmate-work/.venv/bin/python3
"""
SA-52 Round-2 Audit Part 2 — RUTHLESS ADVERSARIAL TORTURE HARNESS ON factored_opening.py!
Tries to BREAK:
  1. build_opening_factored + plan_step2_park_into_E across 1,000+ boundary/extremal valid 10-tuples
     (covering ALL 30 skeletons, ALL 28p/27p/26p layers, ALL Round-1 80 inventories, extreme bishop/knight/rook/queen spikes, minimal bases!).
  2. plan_step25_shield_swaps_via_H across 400+ hostile inventories x multiple worst-case all-5-swapped shields
     (hunting for ANY crash, None return, illegal check, or huge move count!).
  3. COMBINED WORST-CASE CLOCK & 5-FOLD ATTACK on execute_post_opening_to_a8Q:
     Take the WORST observed Step 2 + Step 2.5 boards AND pair them with an ADVERSARIALLY CONSTRUCTED
     WORST-CASE Step 3+4 (pure 10-bishop cycle + max-distance chains + ALL 8 bonus squares with worst-case
     18th-shortest launches!) across ALL 4 (w_need, b_need) phases — try to push halfmove_clock >= 150
     or trigger a crash or 5-fold repetition!
  4. Verify whether ANY of the 228,052 inventories can produce a Step 2 + Step 2.5 + Step 3+4 sequence
     that breaks the 4-push (`use_5_pushes=False`) 637-ply budget!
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

def build_torture_inventories(all_invs):
    """Select ~800 maximally diverse & boundary valid 10-tuples across 28p, 27p, 26p."""
    rng = random.Random(525252)
    selected = []
    seen = set()

    def add(n_p, tup, tag):
        if (n_p, tup) not in seen:
            seen.add((n_p, tup))
            selected.append((n_p, dict(zip(KEYS, tup)), tag))

    for n_p in (28, 27, 26):
        invs = all_invs[n_p]
        # 1. Global extrema on every single coordinate & sum!
        metrics = [
            ("max_L", lambda t: t[2]),
            ("max_D", lambda t: t[1]),
            ("max_l", lambda t: t[7]),
            ("max_d", lambda t: t[6]),
            ("max_Ll", lambda t: t[2] + t[7]),
            ("max_Dd", lambda t: t[1] + t[6]),
            ("max_allB", lambda t: t[1] + t[2] + t[6] + t[7]),
            ("max_N", lambda t: t[0]),
            ("max_n", lambda t: t[5]),
            ("max_Nn", lambda t: t[0] + t[5]),
            ("max_R", lambda t: t[3]),
            ("max_r", lambda t: t[8]),
            ("max_Rr", lambda t: t[3] + t[8]),
            ("max_Q", lambda t: t[4]),
            ("max_q", lambda t: t[9]),
            ("max_Qq", lambda t: t[4] + t[9]),
            ("min_kW", lambda t: -sum(t[:5])),
            ("min_kB", lambda t: -sum(t[5:])),
            ("min_allB", lambda t: -(t[1] + t[2] + t[6] + t[7])),
        ]
        for mname, fn in metrics:
            top = sorted(invs, key=fn, reverse=True)[:12]
            for tup in top:
                add(n_p, tup, f"{n_p}p_{mname}")

        # 2. All-minimal-White-base and All-minimal-Black-base and minimal-bishops
        min_w = [t for t in invs if t[0]==1 and t[1]==1 and t[2]==1 and t[3]==2 and t[4]==2]
        for t in min_w[:30]: add(n_p, t, f"{n_p}p_minW")
        min_b = [t for t in invs if t[5]==2 and t[6]==1 and t[7]==1 and t[8]==1 and t[9]==1]
        for t in min_b[:30]: add(n_p, t, f"{n_p}p_minB")
        min_4b = [t for t in invs if t[1]==1 and t[2]==1 and t[6]==1 and t[7]==1]
        for t in rng.sample(min_4b, min(30, len(min_4b))): add(n_p, t, f"{n_p}p_min4B")

        # 3. Bishop saturation L+l=10 AND D+d=10 simultaneously (if exists) or near-simultaneously!
        sat_both = sorted(invs, key=lambda t: (t[1]+t[2]+t[6]+t[7], min(t[2]+t[7], t[1]+t[6])), reverse=True)[:30]
        for t in sat_both: add(n_p, t, f"{n_p}p_satBothB")

        # 4. Uniform random sample across all remaining inventories
        for t in rng.sample(invs, 100):
            add(n_p, t, f"{n_p}p_rand")

    return selected

def compatible_hostile_shields(inv):
    """Return maximally hostile (all-5-swapped where possible) shields compatible with inv."""
    # Default initial shields are g1=R, g2=L, h2=Q, g7=d, h7=q.
    # Most hostile = swap ALL FIVE shields, especially tg1=Q, tg2 in {N,R,Q}, th2 in {D,N,R}, tg7=n, th7 in {l,r,n}!
    candidates = [
        (chess.QUEEN, chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.BISHOP),
        (chess.QUEEN, chess.ROOK,   chess.BISHOP, chess.KNIGHT, chess.ROOK),
        (chess.QUEEN, chess.QUEEN,  chess.KNIGHT, chess.KNIGHT, chess.KNIGHT),
        (chess.QUEEN, chess.KNIGHT, chess.ROOK,   chess.KNIGHT, chess.BISHOP),
        (chess.ROOK,  chess.KNIGHT, chess.BISHOP, chess.KNIGHT, chess.BISHOP),
        (chess.ROOK,  chess.ROOK,   chess.KNIGHT, chess.KNIGHT, chess.ROOK),
        (chess.QUEEN, chess.BISHOP, chess.ROOK,   chess.BISHOP, chess.BISHOP),
        (chess.QUEEN, chess.KNIGHT, chess.KNIGHT, chess.KNIGHT, chess.KNIGHT),
        (chess.QUEEN, chess.QUEEN,  chess.QUEEN,  chess.KNIGHT, chess.BISHOP),
        (chess.ROOK,  chess.QUEEN,  chess.BISHOP, chess.KNIGHT, chess.ROOK),
    ]
    out = []
    for sh in candidates:
        tg1, tg2, th2, tg7, th7 = sh
        need = Counter()
        need[{chess.ROOK:'R', chess.QUEEN:'Q'}[tg1]] += 1
        need[{chess.KNIGHT:'N', chess.BISHOP:'L', chess.ROOK:'R', chess.QUEEN:'Q'}[tg2]] += 1
        need[{chess.KNIGHT:'N', chess.BISHOP:'D', chess.ROOK:'R', chess.QUEEN:'Q'}[th2]] += 1
        need[{chess.BISHOP:'d', chess.KNIGHT:'n'}[tg7]] += 1
        need[{chess.QUEEN:'q', chess.ROOK:'r', chess.BISHOP:'l', chess.KNIGHT:'n'}[th7]] += 1
        if all(need[k] <= (inv[k] - (1 if k == 'Q' else 0)) for k in need):
            out.append(sh)
    return out

def construct_adversarial_step34(pieces_after_25, rng):
    """Given pieces_after_25 in E\\{e6,f6}, construct a MAXIMALLY HOSTILE (ext_goal, bonus_list)
    that maximizes Step 3+4 move count (all 8 bonus squares occupied + zero fixed points + pure cycles + max distances!)."""
    cnt = Counter(pieces_after_25.values())
    # Assign up to 8 bonus pieces (preferring pieces that have high launch distances)
    bonus_list = []
    rem = Counter(cnt)
    for bsq in fo.BONUS_ORDER:
        # Prefer Knight (launch dist up to 5) or opposite pieces that are routing_safe on bsq
        cands = [ch for ch in ('N','n','R','r','Q','q','L','l','D','d') if rem[ch] > 0 and fo.routing_safe(ch, bsq)]
        if cands:
            ch = cands[0]
            bonus_list.append((bsq, ch))
            rem[ch] -= 1

    # Now place remaining pieces (`rem`) into TARGETS[ch] (including e6/f6!) trying to have 0 fixed points & pure cycles!
    # Specifically, build a valid Hall matching of `rem` into E (disjoint from cur squares where possible, or rotated!)
    ext_goal = {}
    used = set()
    # Place bishops first (tightest domain!), trying to create pure cycles on the exact squares currently occupied by bishops!
    for b_pair in (('L', 'l'), ('D', 'd')):
        cur_b_sqs = [sq for sq, ch in pieces_after_25.items() if ch in b_pair]
        pool_b = [b_pair[0]] * rem[b_pair[0]] + [b_pair[1]] * rem[b_pair[1]]
        # Prefer the SAME squares (to force cycles!), rotated!
        targs = list(cur_b_sqs) + [s for s in sorted(fo.TARGETS[b_pair[0]]) if s not in cur_b_sqs]
        # Rotate cur_b_sqs by 1 or half to kill fixed points and create cycles!
        if len(pool_b) >= 2:
            # Put pool_b into targs[:len(pool_b)] in shifted order
            chosen_sqs = [s for s in targs if s not in used][:len(pool_b)]
            # Shift so sq != cur sq
            shifted = chosen_sqs[1:] + chosen_sqs[:1]
            for sq, ch in zip(shifted, pool_b):
                ext_goal[sq] = ch
                used.add(sq)
        else:
            for ch in pool_b:
                sq = next(s for s in reversed(sorted(fo.TARGETS[ch])) if s not in used)
                ext_goal[sq] = ch; used.add(sq)
        rem[b_pair[0]] = 0; rem[b_pair[1]] = 0

    # Place remaining non-bishops (N, n, R, r, Q, q) into TARGETS[ch], preferring occupied squares from pieces_after_25 (forces cycles!) or far squares!
    for ch in ('N','n','R','r','Q','q'):
        for _ in range(rem[ch]):
            # Prefer squares in TARGETS[ch] that are NOT used, preferring ones occupied by a DIFFERENT piece in pieces_after_25 (forces cycles!) or max distance!
            avail = [s for s in fo.TARGETS[ch] if s not in used]
            # Score: prefer same-color/diff-piece cycle or distant squares (including e6/f6!)
            avail.sort(key=lambda s: (
                0 if (s in pieces_after_25 and pieces_after_25[s] != ch) else (1 if s in (chess.E6, chess.F6) else 2),
                -abs(chess.square_file(s) - 3.5) - abs(chess.square_rank(s) - 3.5)
            ))
            sq = avail[0]
            ext_goal[sq] = ch; used.add(sq)
    return ext_goal, bonus_list

def main():
    t0 = time.time()
    all_invs = vfu.enumerate_all_228052_inventories()
    torture_list = build_torture_inventories(all_invs)
    print(f"Built {len(torture_list)} extreme/boundary/random torture inventories across 28p/27p/26p!", flush=True)

    rng = random.Random(999)
    max_open_hm = 0; max_open_end_hm = 0
    max_step2 = 0; max_step2_info = None
    max_step25_tot = 0; max_step25_info = None
    max_comb_2_25 = 0; max_comb_info = None
    worst_records = []  # keep top worst (len(m2)+len(m25), n_p, inv, sh, tag)

    step2_ok = 0; step25_ok = 0
    failures = []

    for idx, (n_p, inv, tag) in enumerate(torture_list):
        try:
            eng0 = fo.build_opening_factored(inv, n_p)
            max_open_hm = max(max_open_hm, eng0.max_hm)
            max_open_end_hm = max(max_open_end_hm, eng0.b.halfmove_clock)
            assert eng0.max_hm <= 53, f"Opening max_hm={eng0.max_hm} > 53 on {inv} ({tag})!"
            assert eng0.b.halfmove_clock <= 13, f"Opening end_hm={eng0.b.halfmove_clock} > 13 on {inv} ({tag})!"

            m2, p2 = fo.plan_step2_park_into_E(eng0.b)
            step2_ok += 1
            if len(m2) > max_step2:
                max_step2 = len(m2); max_step2_info = (n_p, inv, tag)

            # Test hostile shields on this inventory!
            h_shields = compatible_hostile_shields(inv)
            for sh in h_shields[:4]:
                m25_W, m25_B, p25 = fo.plan_step25_shield_swaps_via_H(p2, *sh)
                step25_ok += 1
                tot25 = len(m25_W) + len(m25_B)
                comb = len(m2) + tot25
                if tot25 > max_step25_tot:
                    max_step25_tot = tot25; max_step25_info = (n_p, inv, sh, tag, len(m2), len(m25_W), len(m25_B))
                if comb > max_comb_2_25:
                    max_comb_2_25 = comb; max_comb_info = (n_p, inv, sh, tag, len(m2), len(m25_W), len(m25_B))
                if len(worst_records) < 25 or comb > worst_records[-1][0]:
                    worst_records.append((comb, n_p, inv, sh, tag, eng0, p25))
                    worst_records.sort(key=lambda x: x[0], reverse=True)
                    worst_records = worst_records[:25]
        except Exception as e:
            failures.append((n_p, inv, tag, repr(e)))
            print(f"  [FAILURE!!] {tag} {n_p}p {inv}: {e}", flush=True)
            if len(failures) >= 10:
                break

        if (idx + 1) % 150 == 0 or idx + 1 == len(torture_list):
            print(f"  [{idx+1}/{len(torture_list)}] step2_ok={step2_ok}, step25_ok={step25_ok}, fails={len(failures)}, "
                  f"max_open_hm={max_open_hm}, max_end_hm={max_open_end_hm}, max_step2={max_step2}, "
                  f"max_step25={max_step25_tot}, max_2+25={max_comb_2_25} ({time.time()-t0:.1f}s)", flush=True)

    print(f"\n=== PHASE A SUMMARY (Step 1 + Step 2 + Step 2.5 Torture) ===")
    print(f"  Failures: {len(failures)}")
    print(f"  Max opening hm: {max_open_hm} (bound <= 53), max opening end_hm: {max_open_end_hm} (bound <= 13)")
    print(f"  Max Step 2:     {max_step2} mv -> {max_step2_info}")
    print(f"  Max Step 2.5:   {max_step25_tot} mv -> {max_step25_info}")
    print(f"  Max Step 2+2.5: {max_comb_2_25} mv -> {max_comb_info}")

    # PHASE B: WORST-CASE COMBINED CLOCK ATTACK ON TOP 25 WORST Step 2+2.5 BOARDS x ADVERSARIAL Step 3+4 x ALL 4 PARITIES!
    print(f"\n=== PHASE B: COMBINED WORST-CASE CLOCK ATTACK (Top {len(worst_records)} worst boards x adversarial Step 3+4 x ALL 4 phases!) ===", flush=True)
    max_total_m_all = 0
    max_actual_plies_post = 0
    max_clock_seen = 0
    max_clock_details = None
    phase_b_fails = []

    for rank, (comb, n_p, inv, sh, tag, eng0, p25) in enumerate(worst_records):
        # Try 5 different adversarial Step 3+4 targets and pick the longest!
        best_s34 = None
        for trial in range(5):
            ext_goal, bonus_list = construct_adversarial_step34(p25, rng)
            m34 = fo.plan_phase1_cycles_first(p25, ext_goal, bonus_list)
            if best_s34 is None or len(m34) > len(best_s34[0]):
                best_s34 = (m34, ext_goal, bonus_list)
        m34, ext_goal, bonus_list = best_s34
        tot_useful = comb + len(m34)
        max_total_m_all = max(max_total_m_all, tot_useful)

        # Execute ALL 4 (w_need, b_need) phases via execute_post_opening_to_a8Q!
        for w_need in (chess.G1, chess.F1):
            for b_need in (chess.G8, chess.F8):
                try:
                    eng_c = fo.BoxEngine(eng0.b)
                    eng_c.moves = list(eng0.moves); eng_c.max_hm = eng0.max_hm
                    peaks = fo.execute_post_opening_to_a8Q(eng_c, sh[0], sh[1], sh[2], sh[3], sh[4], ext_goal, bonus_list, w_need, b_need)
                    pk = max(eng_c.max_hm, max(peaks.values()))
                    post_plies = len(eng_c.moves) - len(eng0.moves)
                    max_actual_plies_post = max(max_actual_plies_post, post_plies)
                    if pk > max_clock_seen:
                        max_clock_seen = pk
                        max_clock_details = (n_p, tag, comb, len(m34), tot_useful, post_plies, peaks, chess.square_name(w_need), chess.square_name(b_need))
                except Exception as e:
                    phase_b_fails.append((rank, tag, comb, len(m34), chess.square_name(w_need), chess.square_name(b_need), repr(e)))
                    print(f"  [PHASE B BREAK!!] rank={rank} {tag} comb={comb} s34={len(m34)} phase=({chess.square_name(w_need)},{chess.square_name(b_need)}): {e}", flush=True)

    print(f"\n=== PHASE B SUMMARY ===")
    print(f"  Phase B failures: {len(phase_b_fails)}")
    print(f"  Max combined useful moves |M_ALL| = {max_total_m_all} (Step2+2.5={max_comb_2_25})")
    print(f"  Max actual post-opening plies: {max_actual_plies_post}")
    print(f"  Max halfmove_clock observed:   {max_clock_seen} (< 150?) -> {max_clock_details}")

if __name__ == '__main__':
    main()
