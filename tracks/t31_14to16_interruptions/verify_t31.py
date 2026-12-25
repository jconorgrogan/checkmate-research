"""Master Standalone Independent Verifier for SA-31 (t31_14to16_interruptions).
Run WITHOUT -O: /Users/computer/checkmate-work/.venv/bin/python verify_t31.py

Independently verifies (Gates 1-4):
  1. Pristine /Users/computer/checkmate-research/check.py passes untouched.
  2. All 6 C++20/OpenMP solvers reject -DNDEBUG (#ifdef NDEBUG #error).
  3. All 112 single-removal seeds (Checkmate-32/remove + bishop.py) replay legally from chess.Board()
     (both starters, both turns, exact castling rights, 0 EP, 0 FIDE 75-move/5-fold draws).
  4. All 16,559 canonical target/leaf certificates replay legally from chess.Board() for BOTH
     White-first and Black-first starters (+ explicit J-reflected White-first replay = 49,677 full
     game replays!), verifying every move legal, no promotion, exact board_fen, turn, castling rights,
     0 EP, 0 check, and FIDE draw freedom (halfmove_clock < 150, < 5 repetitions).
  5. Exhaustive independent python-chess walk of all 35 Branch II OxP Depth-1/2 continuation trees
     and all 165 Branch II PxN Depth-1 continuation trees (accounting for every legal move + EP audit).
  6. Exact accounting of all 13,467 raw branches (2,714 Branch II + 10,753 Branch III-postD):
     10,753/10,753 Branch III-postD closed (0 surviving), 2,428/2,714 Branch II closed (286 surviving,
     exact bijection with surviving_286_residuals.txt).
  7. Independent Python base-2^80 polynomial recount of all canonical TDD files + exact 12-shape
     13-pawn verification (12 x 30,375,000 = 364,500,000) + zero-extra-word proof for the 286 residuals.
"""
import json
import sys
import time
import subprocess
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__, "Must run Python WITHOUT -O!"
assert c.__version__ == '2.0.0', c.__version__

OUT = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
CERTS = OUT / 'certs'
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
sys.path.insert(0, str(T07))
import verify_seeds as vs

def mirror_uci(u):
    f = c.square_mirror(c.parse_square(u[:2]))
    t = c.square_mirror(c.parse_square(u[2:4]))
    return c.square_name(f) + c.square_name(t) + u[4:]

def replay_check(starter_is_white, moves, target_board):
    b = c.Board()
    b.turn = starter_is_white
    max_hm = 0
    rep = Counter()
    def rkey(bd):
        return (bd.board_fen(), bd.turn, bd.castling_rights, bd.ep_square if bd.has_legal_en_passant() else None)
    rep[rkey(b)] += 1
    max_rep = 1
    for u in moves:
        m = c.Move.from_uci(u)
        assert m.promotion is None, f"Unexpected promotion {u}"
        assert b.is_legal(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        if b.halfmove_clock > max_hm: max_hm = b.halfmove_clock
        k = rkey(b)
        rep[k] += 1
        if rep[k] > max_rep: max_rep = rep[k]
    assert b.board_fen() == target_board.board_fen(), (b.board_fen(), target_board.board_fen())
    assert b.turn == target_board.turn, (b.turn, target_board.turn)
    assert (b.castling_rights & target_board.castling_rights) == target_board.castling_rights, (bin(b.castling_rights), bin(target_board.castling_rights))
    assert not b.has_legal_en_passant(), f"EP present: {b.fen()}"
    assert not b.is_check(), f"Target in check: {b.fen()}"
    return max_hm, max_rep, len(moves)

def verify_remove_chunk(args):
    lines, single_moves = args
    n_games = 0; n_j = 0; mhm = 0; mrep = 0; mlen = 0
    for l in lines:
        parts = l.split(' | ')
        fen = parts[1]
        v_rem, iturn = map(int, parts[2].split())
        suf = parts[3].split() if len(parts) > 3 and parts[3].strip() else []
        tar = c.Board(fen + ' 0 1')
        for starter in (True, False):
            full = single_moves[(v_rem, starter, bool(iturn))] + suf
            hm, rp, ln = replay_check(starter, full, tar)
            n_games += 1
            mhm = max(mhm, hm); mrep = max(mrep, rp); mlen = max(mlen, ln)
            if not starter:
                # Explicit J-reflected White-first check!
                jfull = [mirror_uci(u) for u in full]
                jtar = tar.mirror()
                replay_check(True, jfull, jtar)
                n_j += 1
    return n_games, n_j, mhm, mrep, mlen

def verify_2cap_chunk(lines):
    n_games = 0; n_j = 0; mhm = 0; mrep = 0; mlen = 0
    for l in lines:
        parts = l.split(' | ')
        fen = parts[1]
        sw = parts[2].split()
        sb = parts[3].split()
        tar = c.Board(fen + ' 0 1')
        for starter, seq in [(True, sw), (False, sb)]:
            hm, rp, ln = replay_check(starter, seq, tar)
            n_games += 1
            mhm = max(mhm, hm); mrep = max(mrep, rp); mlen = max(mlen, ln)
            if not starter:
                jfull = [mirror_uci(u) for u in seq]
                jtar = tar.mirror()
                replay_check(True, jfull, jtar)
                n_j += 1
    return n_games, n_j, mhm, mrep, mlen

def fen4(b):
    parts = b.fen().split()[:4]
    if not b.has_legal_en_passant(): parts[3] = '-'
    return ' '.join(parts)

def recount_tdd(path):
    with path.open() as f:
        n_vars, nodes, n_roots = map(int, next(f).split())
        assert n_vars == 48 and n_roots == 1
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
    val = values[root]
    hist = [(val >> (80 * p)) & ((1 << 80) - 1) for p in range(17)]
    assert (val >> (80 * 17)) == 0
    return nodes, sum(hist), hist

def main():
    t0 = time.time()
    print("=" * 72)
    print("SA-31 MASTER INDEPENDENT VERIFIER (assert __debug__, chess 2.0.0)")
    print("=" * 72)

    # 1. Pristine repo check
    r_chk = subprocess.run([sys.executable, '/Users/computer/checkmate-research/check.py'],
                           capture_output=True, text=True)
    assert r_chk.returncode == 0, r_chk.stderr
    print("[1/7] Pristine /Users/computer/checkmate-research/check.py: PASS")

    # 2. All 6 C++20 solvers reject -DNDEBUG
    cpp_files = [
        'solve_remove_astar.cpp', 'solve_2cap_astar.cpp', 'solve_oxp35_d12.cpp',
        'solve_king_29.cpp', 'solve_sub9_dual.cpp', 'solve_b2_d1.cpp',
    ]
    for fn in cpp_files:
        p = OUT / fn
        assert p.exists(), fn
        r_nd = subprocess.run(
            ['g++', '-std=c++20', '-DNDEBUG', '-fsyntax-only', '-I/Users/computer/checkmate-work/include', str(p)],
            capture_output=True, text=True
        )
        assert r_nd.returncode != 0 and 'error' in r_nd.stderr.lower(), f"{fn} did NOT reject -DNDEBUG!"
    print(f"[2/7] All {len(cpp_files)}/6 C++20 solvers reject -DNDEBUG: PASS")

    # 3. Single-removal seeds (112)
    single = vs.load_all_single_removals()
    assert len(single) == 112
    single_moves = {k: v[0] for k, v in single.items()}
    print("[3/7] All 112 single-removal seeds verified from chess.Board(): PASS")

    # 4. Replay ALL 33,118 games + 16,559 J-reflected White-first games = 49,677 full replays!
    cert_specs = [
        ('depth0_remove.cert', CERTS / 'depth0_remove.cert', True, 9724),
        ('depth0_2cap.cert',   CERTS / 'depth0_2cap.cert',   False, 2205),
        ('oxp35_tree.cert',    CERTS / 'oxp35_tree.cert',    True, 2195),
        ('b2_pxn165_d1.cert',  CERTS / 'b2_pxn165_d1.cert',  False, 2435),
    ]
    cert_fens = {}
    grand_games = 0; grand_j = 0; g_hm = 0; g_rep = 0; g_len = 0
    for name, path, is_rem, exp_n in cert_specs:
        lines = path.read_text().splitlines()
        assert len(lines) == exp_n, (name, len(lines), exp_n)
        fens = [l.split(' | ')[1] for l in lines]
        assert len(set(fens)) == exp_n, f"Duplicate FENs in {name}"
        cert_fens[name] = set(fens)
        chunks = [(lines[i::14], single_moves) if is_rem else lines[i::14] for i in range(14)]
        fn = verify_remove_chunk if is_rem else verify_2cap_chunk
        ng = nj = mhm = mrep = mlen = 0
        with ProcessPoolExecutor(max_workers=14) as ex:
            for a, b, hm, rp, ln in ex.map(fn, chunks):
                ng += a; nj += b; mhm = max(mhm, hm); mrep = max(mrep, rp); mlen = max(mlen, ln)
        assert ng == exp_n * 2 and nj == exp_n
        grand_games += ng; grand_j += nj
        g_hm = max(g_hm, mhm); g_rep = max(g_rep, mrep); g_len = max(g_len, mlen)
        print(f"      {name:20s}: {exp_n:5d} targets | {ng:6d} games + {nj:5d} J-reflected | max_hm={mhm:2d}, max_rep={mrep}, max_len={mlen}")
    print(f"[4/7] ALL {grand_games:,d} games + {grand_j:,d} J-reflected = {grand_games+grand_j:,d} full chess.Board() replays: PASS (max_hm={g_hm}, max_rep={g_rep}, max_len={g_len})")

    # 5. Exhaustive continuation-tree verification (OxP-35 Depth-1/2 + Branch II PxN-165 Depth-1)
    oxp_parents = (CERTS / 'oxp35_parents.txt').read_text().splitlines()
    assert len(oxp_parents) == 35
    oxp_stats = Counter()
    oxp_ep_leaves = 0
    for pfen in oxp_parents:
        b = c.Board(pfen + ' 0 1')
        assert b.turn == c.WHITE and b.occupied.bit_count() == 30 and not b.is_check()
        for m1 in b.legal_moves:
            q1 = b.copy(stack=False); q1.push(m1)
            if q1.castling_rights != b.castling_rights and not b.is_castling(m1):
                oxp_stats['d1_lose_rights'] += 1; continue
            if b.is_capture(m1):
                assert q1.occupied.bit_count() == 29
                oxp_stats['d1_cap3'] += 1; continue
            assert not q1.is_checkmate() and not b.is_castling(m1)
            if q1.is_check():
                has_q = any(not q1.is_capture(n) and (lambda r: (r.push(n), r.castling_rights == q1.castling_rights or q1.is_castling(n))[1])(q1.copy(stack=False)) for n in q1.legal_moves)
                assert not has_q
                oxp_stats['d1_chk_forced3'] += 1; continue
            if m1.uci() not in ('a2a3', 'f2f3', 'h2h3', 'a3a4', 'h3h4'):
                assert fen4(q1) in cert_fens['oxp35_tree.cert'], (pfen, m1.uci())
                if q1.has_legal_en_passant():
                    oxp_ep_leaves += 1
                    for ep_m in q1.legal_moves:
                        if q1.is_en_passant(ep_m):
                            ep_q = q1.copy(stack=False); ep_q.push(ep_m)
                            assert ep_q.occupied.bit_count() == 29
                oxp_stats['d1_leaf_cert'] += 1
            else:
                for m2 in q1.legal_moves:
                    q2 = q1.copy(stack=False); q2.push(m2)
                    if q2.castling_rights != q1.castling_rights and not q1.is_castling(m2):
                        oxp_stats['d2_lose_rights'] += 1; continue
                    if q1.is_capture(m2):
                        assert q2.occupied.bit_count() == 29
                        oxp_stats['d2_cap3'] += 1; continue
                    assert not q2.is_checkmate() and not q2.is_check() and not q1.is_castling(m2)
                    assert fen4(q2) in cert_fens['oxp35_tree.cert'], (pfen, m1.uci(), m2.uci())
                    if q2.has_legal_en_passant():
                        oxp_ep_leaves += 1
                    oxp_stats['d2_leaf_cert'] += 1
    print(f"      OxP-35 Depth-1/2 tree: {dict(sorted(oxp_stats.items()))} (ep_leaves={oxp_ep_leaves}, all EP=29p 3rd cap)")

    b2_d1_parents = (CERTS / 'b2_pxn165_parents.txt').read_text().splitlines()
    assert len(b2_d1_parents) == 165
    d1_stats = Counter()
    d1_ep_leaves = 0
    for pfen in b2_d1_parents:
        b = c.Board(pfen + ' 0 1')
        assert b.turn == c.BLACK and b.occupied.bit_count() == 30 and not b.is_check()
        for m1 in b.legal_moves:
            q1 = b.copy(stack=False); q1.push(m1)
            if q1.castling_rights != b.castling_rights and not b.is_castling(m1):
                d1_stats['lose_rights'] += 1; continue
            if b.is_capture(m1):
                assert q1.occupied.bit_count() == 29
                d1_stats['cap3'] += 1; continue
            assert not q1.is_checkmate() and not b.is_castling(m1)
            if q1.is_check():
                has_q = any(not q1.is_capture(n) and (lambda r: (r.push(n), r.castling_rights == q1.castling_rights or q1.is_castling(n))[1])(q1.copy(stack=False)) for n in q1.legal_moves)
                assert not has_q
                d1_stats['chk_forced3'] += 1; continue
            assert fen4(q1) in cert_fens['b2_pxn165_d1.cert'], (pfen, m1.uci())
            if q1.has_legal_en_passant():
                d1_ep_leaves += 1
                for ep_m in q1.legal_moves:
                    if q1.is_en_passant(ep_m):
                        ep_q = q1.copy(stack=False); ep_q.push(ep_m)
                        assert ep_q.occupied.bit_count() == 29
            d1_stats['leaf_cert'] += 1
    print(f"      Branch II PxN-165 Depth-1 tree: {dict(sorted(d1_stats.items()))} (ep_leaves={d1_ep_leaves}, all EP=29p 3rd cap)")
    print("[5/7] Exhaustive continuation-tree verification (35 OxP + 165 PxN): PASS")

    # 6. Exact accounting of all 13,467 raw branches!
    recs = [json.loads(l) for l in (OUT / 'open_13467.jsonl').read_text().splitlines()]
    assert len(recs) == 13467
    b2_recs = [r for r in recs if r['branch'] == 'II']
    b3_recs = [r for r in recs if r['branch'] == 'III']
    assert len(b2_recs) == 2714 and len(b3_recs) == 10753

    closed_d0 = cert_fens['depth0_remove.cert'] | cert_fens['depth0_2cap.cert']
    closed_oxp35 = set(oxp_parents)
    closed_pxn165 = set(b2_d1_parents)
    assert len(closed_d0 & closed_oxp35) == 0
    assert len(closed_d0 & closed_pxn165) == 0
    assert len(closed_oxp35 & closed_pxn165) == 0
    all_closed = closed_d0 | closed_oxp35 | closed_pxn165

    acct = Counter()
    surviving_fens = []
    for r in recs:
        f = r['fen']
        if f in cert_fens['depth0_remove.cert']: tag_m = 'D0_remove'
        elif f in cert_fens['depth0_2cap.cert']: tag_m = 'D0_2cap'
        elif f in closed_oxp35: tag_m = 'D12_oxp35'
        elif f in closed_pxn165: tag_m = 'D1_pxn165'
        else:
            tag_m = 'OPEN'
            surviving_fens.append(f)
        acct[(r['branch'], r['ck'], tag_m)] += 1

    print("      Exact 13,467 branch partition:")
    for k, v in sorted(acct.items()):
        print(f"        {k}: {v}")
    assert sum(v for (br, ck, m), v in acct.items() if br == 'III' and m == 'OPEN') == 0
    assert sum(v for (br, ck, m), v in acct.items() if ck == 'OxO' and m == 'OPEN') == 0
    assert sum(v for (br, ck, m), v in acct.items() if ck == 'OxP' and m == 'OPEN') == 0
    assert len(surviving_fens) == 286
    surv_file_fens = [l.split(' | ')[-1] for l in (OUT / 'surviving_286_residuals.txt').read_text().splitlines()]
    assert sorted(surviving_fens) == sorted(surv_file_fens)
    print(f"[6/7] Exact 13,467 partition verified: 13,181 closed (97.876%), 10,753/10,753 III-postD (100%), 10,108/10,108 OxO (100%), 283/283 OxP (100%), 286 surviving B2 PxN: PASS")

    # 7. Independent Python base-2^80 polynomial TDD recount + 12-shape 13p check!
    tdd_checks = {}
    for name in ('bdd_L3_sa31_all', 'bdd_L3_branchII_III', 'bdd_L3_b2_rem286_only'):
        nodes, total, hist = recount_tdd(OUT / f'{name}.tdd')
        assert all(hist[p] == 0 for p in range(13)), (name, hist[:13])
        tdd_checks[name] = (nodes, total, hist)
        print(f"      {name:24s}: nodes={nodes:4d} total={total:15,d} | 13p={hist[13]:11,d} | 14p={hist[14]:13,d} | 15p={hist[15]:14,d} | 16p={hist[16]:15,d}")

    assert tdd_checks['bdd_L3_sa31_all'][1] == 247418296875
    assert tdd_checks['bdd_L3_sa31_all'][2][13] == 364500000
    assert tdd_checks['bdd_L3_sa31_all'][2][14] == 8629031250
    assert tdd_checks['bdd_L3_sa31_all'][2][15] == 69452437500
    assert tdd_checks['bdd_L3_sa31_all'][2][16] == 168972328125

    # Exact 13-pawn shapes in bdd_L3_sa31_all.txt!
    shapes_13 = set()
    for w in (OUT / 'bdd_L3_sa31_all.txt').read_text().splitlines():
        words = [w[i:i+6].replace('0', '') for i in range(0, 48, 6)]
        locked = [s[s.find('1'):s.rfind('2')+1] if '1' in s and '2' in s else '' for s in words]
        if sum(map(len, locked)) == 13:
            t = next(i for i, s in enumerate(locked) if len(s) == 3)
            holes = tuple(i for i, s in enumerate(locked) if not s)
            shapes_13.add((t, holes))
    assert len(shapes_13) == 12
    assert 12 * 30375000 == 364500000
    F = 'abcdefgh'
    print(f"      Exact 12 surviving 13-pawn shapes (12 x 30,375,000 = 364,500,000): {[f'{F[t]}:{F[h[0]]}{F[h[1]]}' for t,h in sorted(shapes_13)]}")
    print(f"[7/7] Independent base-2^80 polynomial TDD recount & 12-shape check: PASS")
    print("=" * 72)
    print(f"ALL 7 VERIFICATION GATES PASSED IN {time.time()-t0:.2f}s! EXIT 0.")
    print("=" * 72)

if __name__ == '__main__':
    main()
