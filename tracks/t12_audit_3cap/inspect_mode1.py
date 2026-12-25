"""Inspect exact rule coverage and every 30:anycap reliance in Mode 1 & Mode 2."""
import collections
import sys
sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t12_audit_3cap")
import verify_invariant as VI
import chess as c

# Run Mode 1 and collect stats
visited, failures, rule_hits, trans, cap3 = VI.run_verification(mode="verify_check_only", allow_any_cap_at_30=True)

print("\n=== RULE HITS (SORTED) ===")
for tag, cnt in sorted(rule_hits.items()):
    print(f"  {tag:38s}: {cnt:8d}")

# Count distinct White piece configurations reached by men count and king square
by_men_king = collections.Counter()
white_shapes_by_men = collections.defaultdict(set)
for men, w_tup, m_tup, f_tup in visited:
    wdict = dict(w_tup)
    ksq = c.square_name(VI.white_king(wdict))
    by_men_king[(men, ksq)] += 1
    white_shapes_by_men[(men, ksq)].add(w_tup)

print("\n=== REACHABLE ABSTRACT STATES & DISTINCT WHITE SHAPES ===")
for k in sorted(by_men_king):
    print(f"  men={k[0]} king={k[1]}: {by_men_king[k]:4d} abstract states, {len(white_shapes_by_men[k]):3d} distinct White shapes")

# Check whether adding ONLY the single c1 capture rule (for Bb2 shapes) eliminates ALL 64 failures in Mode 3!
print("\n=== TESTING MINIMAL STRICT NAMED RULES (+ c1 capture for Bb2) ===")
# Monkey-patch prose_policy wrapper or test directly:
orig_pp = VI.prose_policy
def pp_plus_c1(*args, **kwargs):
    # If men_before == 30 and allow_any_cap_at_30=False, also allow capturing on c1 when c1 is empty of White!
    men_before, wdict_before, must_before, forbid_before, b_pt, b_u, b_v, b_promo, is_b_cap, direct_check, disc_rays = args
    if men_before == 30 and not is_b_cap and b_v == VI.SQ['c1'] and VI.SQ['c1'] not in wdict_before:
        # Check Qd1xc1 or Ra1/Rb1xc1 or Bb2xc1
        for wu, wpt in ((VI.SQ['d1'], VI.Q), (VI.SQ['a1'], VI.R), (VI.SQ['b1'], VI.R), (VI.SQ['b2'], VI.B)):
            if wdict_before.get(wu) == wpt:
                return (wpt, wu, VI.SQ['c1'], True, f"30:xc1_{VI.PT_CHAR[wpt]}")
    return orig_pp(*args, **kwargs)

VI.prose_policy = pp_plus_c1
v3, f3, r3, t3, c3 = VI.run_verification(mode="verify_check_only", allow_any_cap_at_30=False)
print(f"Strict named rules + c1 capture (Mode 1 verify_check_only): states={len(v3)} trans={t3} FAILS={len(f3)}")
