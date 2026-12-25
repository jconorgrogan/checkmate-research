"""Generate ALL Depth-1 (331 quiet) + Depth-2 (1,612 quiet from {a2a3, f2f3, h2h3})
leaf targets for the 35 remaining Branch II OxP targets (27 BxP + 8 RxP),
and verify EVERY non-quiet branch is either:
  - 3rd capture (drops to 29 pieces),
  - loses reserved castling rights, or
  - check forcing a 3rd capture (0 quiet tag-preserving replies).
"""
from pathlib import Path
from collections import Counter
import json
import chess as c

assert __debug__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
H = [56, 63, 0, 7]

def fen4(b):
    parts = b.fen().split()[:4]
    if not b.has_legal_en_passant():
        parts[3] = '-'
    return ' '.join(parts)

def main():
    solved = {int(l.split(' | ')[0]) for l in (OUT / 'remove_certs.txt').read_text().splitlines()}
    rem35 = []
    for l in (OUT / 'remove_jobs.txt').read_text().splitlines():
        p1 = l.find(' | '); p2 = l.find(' | ', p1+3)
        toks = l[:p1].split()
        jid = int(toks[0])
        if jid not in solved:
            rem35.append((jid, toks, l[p1+3:p2], l[p2+3:]))
    assert len(rem35) == 35

    leaves = [] # Each leaf: dict with parent_id, parent_fen, path, leaf_fen, v_rem, x_home, x, y, ...
    stats = Counter()

    for jid, toks, pfen, meta in rem35:
        v_rem = int(toks[1])
        x_home, x, y = int(toks[3]), int(toks[4]), int(toks[5])
        is_bxp = ('BxP' in meta)
        b = c.Board(pfen + ' 0 1')
        assert b.turn == c.WHITE

        for m1 in b.legal_moves:
            q1 = b.copy(stack=False); q1.push(m1)
            if q1.castling_rights != b.castling_rights and not b.is_castling(m1):
                stats['d1_lose_rights'] += 1; continue
            if b.is_capture(m1):
                stats['d1_cap3'] += 1; continue
            assert not q1.is_checkmate()
            if q1.is_check():
                has_q = any(not q1.is_capture(n) and (lambda r: (r.push(n), r.castling_rights == q1.castling_rights or q1.is_castling(n))[1])(q1.copy(stack=False)) for n in q1.legal_moves)
                assert not has_q, f"Unexpected quiet check reply on {pfen} {m1.uci()}"
                stats['d1_chk_forced3'] += 1; continue

            if m1.uci() not in ('a2a3', 'f2f3', 'h2h3', 'a3a4', 'h3h4'):
                # Depth-1 leaf!
                stats['d1_leaf'] += 1
                leaves.append({
                    'parent_id': jid, 'parent_fen': pfen, 'meta': meta,
                    'path': [m1.uci()], 'leaf_fen': fen4(q1),
                    'v_rem': v_rem, 'x_home': x_home, 'x': x, 'y': y,
                    'is_bxp': int(is_bxp), 'm1': m1.uci(), 'm2': '',
                })
            else:
                # Expand Depth-2 Black replies!
                for m2 in q1.legal_moves:
                    q2 = q1.copy(stack=False); q2.push(m2)
                    if q2.castling_rights != q1.castling_rights and not q1.is_castling(m2):
                        stats['d2_lose_rights'] += 1; continue
                    if q1.is_capture(m2):
                        stats['d2_cap3'] += 1; continue
                    assert not q2.is_checkmate() and not q2.is_check(), f"Unexpected d2 check on {pfen} {m1.uci()} {m2.uci()}"
                    stats['d2_leaf'] += 1
                    leaves.append({
                        'parent_id': jid, 'parent_fen': pfen, 'meta': meta,
                        'path': [m1.uci(), m2.uci()], 'leaf_fen': fen4(q2),
                        'v_rem': v_rem, 'x_home': x_home, 'x': x, 'y': y,
                        'is_bxp': int(is_bxp), 'm1': m1.uci(), 'm2': m2.uci(),
                    })

    print("OxP-35 tree stats:", dict(sorted(stats.items())))
    uniq_leaves = {}
    for lf in leaves:
        uniq_leaves.setdefault(lf['leaf_fen'], lf)
    print(f"Total leaves: {len(leaves)}, distinct leaf FENs: {len(uniq_leaves)}")
    with (OUT / 'oxp35_tree_leaves.jsonl').open('w') as f:
        for lf in leaves:
            f.write(json.dumps(lf) + '\n')

if __name__ == '__main__':
    main()
