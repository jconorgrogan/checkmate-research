"""SA-43 Cold Adversarial Audit #5:
100% Independent Verification of:
  1) Exact 1-to-1 bijection between:
     - real83 extracted from ipred_on_nc443.txt (360 unreachable + 83 real),
     - parent positions of tracks/t07_30p_14to16/real83_replies.txt (1,145 lines!),
     - root positions of close83.cert (83 indices 0..82)!
  2) Independent check of ALL 83 continuation trees in close83.cert:
     - Verify EVERY EXPAND node (0 checkmates, 0 stalemates, ALL legal tag-preserving moves covered),
     - Verify EVERY CAP leaf (truly 3rd capture -> 29 men),
     - Verify EVERY CHK_FORCED leaf (truly in check, NOT checkmate, ZERO quiet tag-preserving replies!),
     - CRITICAL CHECK: Does ANY leaf (JOIN, CAP, CHK_FORCED) or EXPAND node have board.has_legal_en_passant() == True?!
       (Because verify_t29.py line 566 only asserted `not bf.has_legal_en_passant()` and NOT `not board.has_legal_en_passant()`!)
"""
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T29 = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
HCORN = (56, 63, 0, 7)

print("=== 1. INDEPENDENT AUDIT OF ipred_on_nc443.txt (360 UNREACHABLE + 83 REAL) ===")
nc_lines = (T07 / 'ipred_on_nc443.txt').read_text().splitlines()
assert len(nc_lines) == 443, len(nc_lines)

real83 = []
unreach360 = []
for l in nc_lines:
    fen, meta = l.split(' | ')
    tag, vc = meta.split()
    b = c.Board(fen + ' 0 1')
    assert b.occupied.bit_count() == 30 and not b.is_check() and not b.is_checkmate()
    vcol = b.turn
    cap_col = not vcol
    # Independent brute-force check of EVERY possible incoming Capture-2 (O x N) by cap_col
    # that stays strictly inside pre-D and preserves exact castling rights!
    has_inc = False
    # (a) Any cap_col officer currently on board could have captured victim's knight at its current square!
    for dst in c.scan_forward(b.occupied_co[cap_col]):
        pt = b.piece_type_at(dst)
        if pt == c.PAWN:
            continue # Capture 2 in O x N is an OFFICER capturing a knight!
        # Find all pre-D legal origins `src` from which `pt` could move to `dst`
        if pt == c.KNIGHT:
            srcs = list(c.scan_forward(c.BB_KNIGHT_ATTACKS[dst] & ~b.occupied))
        elif pt == c.ROOK:
            # Unreserved rook only moves between corner h, h^1, h^8
            srcs = []
            for j, h in enumerate(HCORN):
                if (j >= 2) != cap_col: continue
                if b.castling_rights & (1 << h): continue
                if dst in (h, h ^ 1, h ^ 8):
                    for z in (h, h ^ 1, h ^ 8):
                        if z != dst and b.piece_at(z) is None and (dst == h or z == h):
                            srcs.append(z)
        elif pt == c.KING:
            srcs = []
            if tag[0] == 'Q' and tag[2] == '0' and cap_col == c.WHITE:
                z = c.D1 if dst == c.E1 else (c.E1 if dst == c.D1 else -1)
                if z >= 0 and b.piece_at(z) is None:
                    srcs.append(z)
        else:
            # Home bishops and queens cannot move pre-D!
            srcs = []
        for src in srcs:
            pre = b.copy(stack=False)
            pre.set_piece_at(src, pre.remove_piece_at(dst))
            pre.set_piece_at(dst, c.Piece(c.KNIGHT, vcol))
            pre.turn = cap_col
            if pre.is_valid() and not pre.is_check() and pre.is_legal(c.Move(src, dst)):
                chk = pre.copy(stack=False); chk.push(c.Move(src, dst))
                if chk.castling_rights == b.castling_rights:
                    has_inc = True
                    break
        if has_inc:
            break
    if has_inc:
        real83.append((fen, tag, vc))
    else:
        unreach360.append((fen, tag, vc))

print(f"  ipred_on_nc443: real={len(real83)}, unreachable={len(unreach360)}")
assert len(real83) == 83 and len(unreach360) == 360

print("\n=== 2. EXACT 1-TO-1 MATCH AGAINST tracks/t07_30p_14to16/real83_replies.txt ===")
# Generate ALL legal tag-preserving depth-1 replies of our 83 positions (matching real83_replies format!)
r83_file_lines = (T07 / 'real83_replies.txt').read_text().splitlines()
print(f"  real83_replies.txt lines: {len(r83_file_lines)}")
file_replies = set()
file_tags = Counter()
for l in r83_file_lines:
    fen4, meta, n_s = l.split(' | ')
    _, tag, to_sq = meta.split()
    file_replies.add((fen4, tag, int(to_sq)))
    file_tags[tag] += 1
assert len(file_replies) == len(r83_file_lines), "Duplicate lines in real83_replies.txt!"

gen_replies = set()
gen_by_parent = defaultdict(set)
for idx, (fen, tag, vc) in enumerate(real83):
    b = c.Board(fen + ' 0 1')
    req_r = b.castling_rights
    for m in b.legal_moves:
        q = b.copy(stack=False); q.push(m)
        if b.is_castling(m):
            opp_r = req_r & (c.BB_RANK_8 if b.turn == c.WHITE else c.BB_RANK_1)
            if (q.castling_rights & opp_r) != opp_r: continue
        else:
            if (q.castling_rights & req_r) != req_r: continue
        if b.is_capture(m): continue
        if q.is_check():
            # Wait: check whether real83_replies excludes forced checks or includes all quiet replies!
            has_q = False
            for m2 in q.legal_moves:
                if q.is_capture(m2) or q.is_castling(m2): continue
                q2 = q.copy(stack=False); q2.push(m2)
                creq = (req_r & (c.BB_RANK_8 if b.turn == c.WHITE else c.BB_RANK_1)) if b.is_castling(m) else req_r
                if (q2.castling_rights & creq) == creq:
                    has_q = True; break
            if not has_q:
                continue
        f4 = ' '.join(q.fen().split()[:4])
        # Wait: check if real83_replies.txt uses board_fen + turn + castling + '-'!
        f4_noep = f"{q.board_fen()} {'w' if q.turn else 'b'} {q.castling_xfen()} -"
        gen_replies.add((f4_noep, tag, m.to_square))
        gen_by_parent[idx].add((f4_noep, tag, m.to_square))

print(f"  Generated quiet non-forced replies from 83 parents: {len(gen_replies)}")
only_in_file = file_replies - gen_replies
only_in_gen = gen_replies - file_replies
print(f"  only_in_file={len(only_in_file)}, only_in_gen={len(only_in_gen)}")
if only_in_file:
    print("  Sample only_in_file:", list(only_in_file)[:5])
if only_in_gen:
    print("  Sample only_in_gen:", list(only_in_gen)[:5])
# Also check exact parent count covered by real83_replies.txt
parents_hit = [idx for idx in range(83) if gen_by_parent[idx] & file_replies]
print(f"  Parents out of 83 hitting real83_replies.txt: {len(parents_hit)} / 83")

print("\n=== 3. CRITICAL EN PASSANT & TREE STRUCTURE AUDIT OF close83.cert ===")
cert_lines = (T29 / 'close83.cert').read_text().splitlines()
by_idx = defaultdict(dict)
for l in cert_lines:
    idx_s, path_s, st_s, suf_s = l.split(' | ')
    idx = int(idx_s)
    path = tuple(path_s.split())
    assert path not in by_idx[idx], f"Duplicate path {idx} {path}"
    by_idx[idx][path] = (int(st_s), suf_s.split())

assert set(by_idx.keys()) == set(range(83)), set(range(83)) ^ set(by_idx.keys())

stats = Counter()
ep_at_join = []
ep_at_expand = []
ep_at_chk_forced = []
ep_at_cap = []
castling_in_tree = Counter()

for idx, (fen, tag, vc) in enumerate(real83):
    b0 = c.Board(fen + ' 0 1')
    certs = by_idx[idx]
    used = set()

    def walk(board, req_r, path):
        assert not board.is_checkmate() and not board.is_stalemate(), (idx, path)
        if path in certs:
            used.add(path)
            stats[('JOIN', len(path))] += 1
            if board.has_legal_en_passant():
                ep_at_join.append((idx, path, board.fen()))
            return
        if board.has_legal_en_passant():
            ep_at_expand.append((idx, path, board.fen()))
        assert len(path) < 6, f"Uncovered depth {len(path)}: {idx} {path}"
        stats[('EXPAND', len(path))] += 1
        for m in board.legal_moves:
            q = board.copy(stack=False); q.push(m)
            if board.is_castling(m):
                opp_r = req_r & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
                if (q.castling_rights & opp_r) != opp_r: continue
                creq = opp_r
                castling_in_tree[(tag, m.uci(), len(path) + 1)] += 1
            else:
                if (q.castling_rights & req_r) != req_r: continue
                creq = req_r
            if board.is_capture(m):
                assert q.occupied.bit_count() == 29
                stats[('CAP', len(path) + 1)] += 1
                if q.has_legal_en_passant():
                    ep_at_cap.append((idx, path + (m.uci(),)))
                continue
            if q.is_check():
                assert not q.is_checkmate(), f"MATE in 83-tree: {idx} {path} {m.uci()}"
                has_q = False
                for m2 in q.legal_moves:
                    q2 = q.copy(stack=False); q2.push(m2)
                    assert not q.is_castling(m2), "Castling out of check?!"
                    if (q2.castling_rights & creq) != creq: continue
                    if not q.is_capture(m2):
                        has_q = True; break
                if not has_q:
                    stats[('CHK_FORCED', len(path) + 1)] += 1
                    if q.has_legal_en_passant():
                        ep_at_chk_forced.append((idx, path + (m.uci(),), q.fen()))
                    continue
            walk(q, creq, path + (m.uci(),))

    walk(b0, b0.castling_rights, ())
    assert len(used) == len(certs), f"Unused certs at idx={idx}: {len(certs) - len(used)}"

print(f"  Tree stats: {dict(sorted(stats.items()))}")
print(f"  Castling moves in tree: {dict(castling_in_tree)}")
print(f"  EP at JOIN leaves:       {len(ep_at_join)}")
print(f"  EP at EXPAND nodes:      {len(ep_at_expand)}")
print(f"  EP at CHK_FORCED leaves: {len(ep_at_chk_forced)}")
if ep_at_join:
    print("  *** ALERT! EP AT JOIN LEAVES (first 10): ***")
    for x in ep_at_join[:10]:
        print("   ", x)
if ep_at_expand:
    print("  Sample EP at EXPAND (first 5):", ep_at_expand[:5])
if ep_at_chk_forced:
    print("  Sample EP at CHK_FORCED (first 5):", ep_at_chk_forced[:5])
