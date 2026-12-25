"""Consolidate all SA-31 verified certificates into canonical files under certs/,
dump exact surviving 286 Branch II residuals, and build canonical 30-piece TDD files!
"""
import json, sys, subprocess
from pathlib import Path
from collections import Counter, defaultdict
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
CERTS = OUT / 'certs'
CERTS.mkdir(exist_ok=True)

sys.path.insert(0, str(T07))
import collect_all_30p_words as cw

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def main():
    recs = [json.loads(l) for l in (OUT / 'open_13467.jsonl').read_text().splitlines()]
    assert len(recs) == 13467

    # 1) Canonical depth0_remove.cert (9,724 distinct targets)
    rem_lines = (OUT / 'remove_certs.txt').read_text().splitlines()
    assert len(rem_lines) == 9724
    (CERTS / 'depth0_remove.cert').write_text('\n'.join(rem_lines) + '\n')
    d0_rem_fens = {l.split(' | ')[1] for l in rem_lines}

    # 2) Canonical depth0_2cap.cert (1965 + 202 + 29 + 9 = 2,205 distinct targets)
    twocap_by_fen = {}
    for src in ('twocap_certs.txt', 'twocap_rem691_certs.txt', 'king_certs.txt', 'sub9_d0_certs.txt'):
        for l in (OUT / src).read_text().splitlines():
            parts = l.split(' | ')
            fen = parts[1]
            assert fen not in twocap_by_fen, f"Duplicate 2cap cert: {fen} in {src}"
            twocap_by_fen[fen] = l
    assert len(twocap_by_fen) == 2205, len(twocap_by_fen)
    (CERTS / 'depth0_2cap.cert').write_text('\n'.join(twocap_by_fen[f] for f in sorted(twocap_by_fen)) + '\n')
    d0_2cap_fens = set(twocap_by_fen.keys())

    # 3) Canonical oxp35_tree.cert (2,195 distinct Depth-1/2 leaves closing 35 Branch II OxP targets)
    oxp_lines = (OUT / 'oxp35_d12_certs.txt').read_text().splitlines()
    assert len(oxp_lines) == 2195
    (CERTS / 'oxp35_tree.cert').write_text('\n'.join(oxp_lines) + '\n')
    oxp35_parents = sorted({json.loads(l)['parent_fen'] for l in (OUT / 'oxp35_tree_leaves.jsonl').read_text().splitlines()})
    assert len(oxp35_parents) == 35
    (CERTS / 'oxp35_parents.txt').write_text('\n'.join(oxp35_parents) + '\n')

    # 4) Canonical b2_pxn165_d1.cert (exact Depth-1 leaves for the 165 completely-closed Branch II PxN targets)
    d1_by_fen = {}
    for src in ('b2_d1_certs_v2.txt', 'b2_d1_certs_v3.txt'):
        for l in (OUT / src).read_text().splitlines():
            fen = l.split(' | ')[1]
            d1_by_fen[fen] = l
    d1_leaves = [json.loads(l) for l in (OUT / 'b2_460_d1_leaves.jsonl').read_text().splitlines()]
    by_p = defaultdict(list)
    for lf in d1_leaves:
        if lf['parent_fen'] not in d0_2cap_fens:
            by_p[lf['parent_fen']].append(lf)
    assert len(by_p) == 451

    closed_d1_parents = []
    needed_d1_fens = set()
    for pfen, lfs in sorted(by_p.items()):
        if all(lf['leaf_fen'] in d1_by_fen for lf in lfs):
            closed_d1_parents.append(pfen)
            for lf in lfs:
                needed_d1_fens.add(lf['leaf_fen'])
    assert len(closed_d1_parents) == 165, len(closed_d1_parents)
    (CERTS / 'b2_pxn165_parents.txt').write_text('\n'.join(closed_d1_parents) + '\n')
    (CERTS / 'b2_pxn165_d1.cert').write_text('\n'.join(d1_by_fen[f] for f in sorted(needed_d1_fens)) + '\n')
    print(f"Consolidated canonical certs:")
    print(f"  depth0_remove.cert : {len(rem_lines)} targets ({len(rem_lines)*2} games)")
    print(f"  depth0_2cap.cert   : {len(twocap_by_fen)} targets ({len(twocap_by_fen)*2} games)")
    print(f"  oxp35_tree.cert    : {len(oxp_lines)} leaves for 35 OxP parents ({len(oxp_lines)*2} games)")
    print(f"  b2_pxn165_d1.cert  : {len(needed_d1_fens)} leaves for 165 PxN parents ({len(needed_d1_fens)*2} games)")
    tot_games = (len(rem_lines) + len(twocap_by_fen) + len(oxp_lines) + len(needed_d1_fens)) * 2
    print(f"  TOTAL FULL chess.Board() GAMES IN CANONICAL CERTS: {tot_games:,d}")

    # 5) Exact surviving residuals (286 Branch II PxN, 0 Branch III-postD!)
    all_closed_fens = d0_rem_fens | d0_2cap_fens | set(oxp35_parents) | set(closed_d1_parents)
    surviving = [r for r in recs if r['fen'] not in all_closed_fens]
    assert len(surviving) == 286, len(surviving)
    assert all(r['branch'] == 'II' and r['det'] == 'PxN' for r in surviving)

    with (OUT / 'surviving_286_residuals.txt').open('w') as f:
        for r in surviving:
            f.write(f"{r['row_i']} | {r['tag']} | {c.square_name(r['x'])}x{c.square_name(r['y'])} | {r['moves'][0]} | min_p={r['min_p']} | {r['fen']}\n")
    print(f"Wrote exact {len(surviving)} surviving residuals to surviving_286_residuals.txt")

    # 6) Save updated Branch II / III-postD word lists & build canonical TDD files!
    w_b2_sa31 = set()
    for r in surviving:
        b = c.Board(r['fen'] + ' 0 1')
        w_b2_sa31.add(word48(b)); w_b2_sa31.add(word48(b.mirror()))
    w_b3_sa31 = set() # EMPTY! 0 surviving in Branch III-postD!
    (OUT / 'words_b2_sa31.txt').write_text('\n'.join(sorted(w_b2_sa31)) + '\n')
    (OUT / 'words_b3_sa31.txt').write_text('')

    solved_599 = {l.split(' | ')[0] for l in (T07 / 'i_postd_599_s5.cert').read_text().splitlines()}
    ipostd_l2 = set()
    for l in (T07 / 'i_postd_small.txt').read_text().splitlines():
        fk = l.split(' | ')[0]
        if fk not in solved_599:
            b = c.Board(fk + ' 0 1')
            ipostd_l2.add(word48(b)); ipostd_l2.add(word48(b.mirror()))
    ipred_l2 = cw.gen_ipred_words(include_oxp_adv=False, include_oxo=True)
    iiipred_l2 = cw.gen_iiipred_words(exclude_boomerangs=True)

    u_all = ipred_l2 | ipostd_l2 | iiipred_l2 | w_b2_sa31 | w_b3_sa31
    u_zero = ipred_l2 | ipostd_l2 | iiipred_l2
    assert u_all == u_zero, f"Extra words found: {len(u_all - u_zero)}"
    u_b23 = iiipred_l2 | w_b2_sa31 | w_b3_sa31
    assert u_b23 == iiipred_l2, f"Extra B23 words found: {len(u_b23 - iiipred_l2)}"
    print(f"VERIFIED EXACT WORD-SET EQUALITY: surviving 286 residuals contribute ZERO (0) unique pawn words beyond (I-preD | I-postD | III-preD)!")
    print(f"  words_b2_sa31={len(w_b2_sa31)}, words_b3_sa31=0, u_all={len(u_all)}, u_b23={len(u_b23)}")

    for name, wset in [
        ('bdd_L3_sa31_all', u_all),
        ('bdd_L3_branchII_III', u_b23),
        ('bdd_L3_b2_rem286_only', w_b2_sa31),
    ]:
        txt_p = OUT / f'{name}.txt'
        tdd_p = OUT / f'{name}.tdd'
        txt_p.write_text('\n'.join(sorted(wset)) + '\n')
        res = subprocess.run([str(T07 / 'exact_pawn_bounds'), str(tdd_p)], input=txt_p.read_text(), text=True, capture_output=True, check=True)
        print(f"=== {name} ===")
        print(res.stdout.strip())

if __name__ == '__main__':
    main()
