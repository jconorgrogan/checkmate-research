"""SA-43 Cold Adversarial Audit #4 (100% Clean-Room Python-Chess, ZERO imports from t29!):
Independently audits ALL 95,542 post-D double-slider misses in ds_postd_v2.miss:
  - Validates EVERY SINGLE miss row lies in the exact solve_ds_postd_v2 ext==0 target domain
    (valid code, SA-24 edge-D digit >= 2, no reserved rook moved, req_bb clear, not check/mate/stale, 0 EP).
  - Independently enumerates EVERY legal non-capturing tag-preserving reply and verifies:
      CAP, CHK_FORCED, MATE_R1, R1, R3_SWAP, R5_RT, R3_ROOK, R3_OWN_ROOK.
  - Explicitly audits EVERY single MATE_R1 (2,031) and R3_ROOK / R3_OWN_ROOK witness against FULL
    from-scratch target-domain validation (valid_code + req_bb + not in miss_set + exact key equality!).
  - Verifies exact 5,000-gap set equality with ds_postd_v2.gap (0 missing, 0 extra, 0 unclosed mates!).
"""
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import time
import chess as c

assert __debug__

T29 = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
H = (56, 63, 0, 7)
POW5 = (1, 5, 25, 125)
SPEC = {
    'QQ_01': (3, 59, 0, 1), 'QQ_02': (3, 59, 0, 2), 'QQ_11': (3, 59, 1, 1),
    'QQ_12': (3, 59, 1, 2), 'QQ_22': (3, 59, 2, 2),
    'QBs_02': (3, 5, 0, 2), 'QBs_12': (3, 5, 1, 2), 'QBs_22': (3, 5, 2, 2),
    'QBo_20': (3, 61, 2, 0), 'QBo_21': (3, 61, 2, 1), 'QBo_22': (3, 61, 2, 2),
    'BB_22': (5, 61, 2, 2),
}

def exact_key(b):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks,
            b.kings, b.bishops, b.queens, b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)

def valid_code(cn, d, code):
    S1, S2, tu, tl = SPEC[cn]
    tarr = (tu, tl)
    pusher = 1 if d < 32 else 0
    s = (8 if pusher else 48) + (d % 8)
    if code < 0 or code >= 5000: return False
    r = code % 625
    rem = code // 625
    fu = rem & 1; fl = (rem >> 1) & 1; km = (rem >> 2) & 1
    allow_ku = (S2 == 59 and tu == 0)
    allow_kl = (S1 == 3 and tl == 0)
    if km and not (allow_ku or allow_kl): return False
    if fu and (tu == 0 or s == 53): return False
    if fl and (tl == 0 or s == 13): return False
    for j in range(4):
        dj = (r // POW5[j]) % 5
        if tarr[j // 2] == (j % 2 + 1) and dj not in (0, 2): return False
        if (H[j] ^ 8) == s and dj < 2: return False
    return True

def req_bb_of(cn, d):
    _, _, tu, tl = SPEC[cn]
    pusher = 1 if d < 32 else 0
    s = (8 if pusher else 48) + (d % 8)
    dbl = abs(d - s) == 16
    tval = tl if pusher else tu
    split = dbl and (s % 8 in (0, 7) or (s % 8 == 5 and tval != 0))
    return (0 if split else (1 << s)) | ((1 << ((s + d) // 2)) if dbl else 0)

def build_board(cn, d, code, u, v):
    assert valid_code(cn, d, code), (cn, d, code)
    S1, S2, tu, tl = SPEC[cn]
    pusher = 1 if d < 32 else 0
    s = (8 if pusher else 48) + (d % 8)
    r = code % 625; rem = code // 625
    fu = rem & 1; fl = (rem >> 1) & 1; km = (rem >> 2) & 1
    ku = km if (S2 == 59 and tu == 0) else 0
    kl = km if (S1 == 3 and tl == 0) else 0
    b = c.Board()
    for sq in (1, 6, 57, 62, S1, S2): b.remove_piece_at(sq)
    if kl: b.set_piece_at(3, b.remove_piece_at(4))
    if ku: b.set_piece_at(59, b.remove_piece_at(60))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        dj = (r // POW5[j]) % 5
        if (h ^ 8) != s and dj >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if dj in (1, 3): b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        if dj == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    if fu: b.set_piece_at(45, b.remove_piece_at(53))
    if fl: b.set_piece_at(21, b.remove_piece_at(13))
    assert not (b.occupied & (u | v)) and not (u & v)
    assert u.bit_count() == 2 and v.bit_count() == 2
    for sq in c.scan_forward(u): b.set_piece_at(sq, c.Piece(c.KNIGHT, c.BLACK))
    for sq in c.scan_forward(v): b.set_piece_at(sq, c.Piece(c.KNIGHT, c.WHITE))
    b.turn = (pusher == 0)
    rights = 0
    if tl == 2: rights |= c.BB_H1
    elif tl == 1: rights |= c.BB_A1
    if tu == 2: rights |= c.BB_H8
    elif tu == 1: rights |= c.BB_A8
    b.castling_rights = rights
    assert b.occupied.bit_count() == 30 and b.is_valid() and not b.is_check() and not b.was_into_check()
    assert not b.has_legal_en_passant() and not ((u | v) & req_bb_of(cn, d))
    return b

def replay_check(a, seq, target):
    q = a.copy(stack=False)
    for m in seq:
        if not q.is_legal(m) or q.is_capture(m): return False
        q.push(m)
    return exact_key(q) == exact_key(target)

def adj_rooks(cn, d, code, side_w):
    _, _, tu, tl = SPEC[cn]
    tarr = (tu, tl)
    r = code % 625
    out = []
    for j in ((2, 3) if side_w else (0, 1)):
        if tarr[j // 2] == (j % 2 + 1): continue
        h = H[j]; dj = (r // POW5[j]) % 5
        if dj in (0, 2): out.append((code + POW5[j], h, h ^ 1))
        if dj in (1, 3): out.append((code - POW5[j], h ^ 1, h))
        if dj == 2: out.append((code + 2 * POW5[j], h, h ^ 8))
        if dj == 4: out.append((code - 2 * POW5[j], h ^ 8, h))
    return out

def audit_group(args):
    cn, d, rows = args
    miss_set = set(rows)
    rmask = req_bb_of(cn, d)
    st = Counter()
    gaps = []
    bits = c.scan_forward

    for code, u, v in rows:
        b = build_board(cn, d, code, u, v)
        assert not b.is_checkmate() and not b.is_stalemate()
        own = b.turn; opp = not own; req_r = b.castling_rights

        def is_paired_strict(a, acode):
            if not valid_code(cn, d, acode): return False
            if (rmask & a.knights) or a.is_check() or a.was_into_check() or a.has_legal_en_passant():
                return False
            au = a.occupied_co[0] & a.knights
            av = a.occupied_co[1] & a.knights
            if au.bit_count() != 2 or av.bit_count() != 2: return False
            if (acode, au, av) in miss_set: return False
            return True

        moves = {}
        for m in b.legal_moves:
            if b.is_capture(m):
                st['CAP'] += 1; continue
            p = b.copy(stack=False); p.push(m)
            assert not p.has_legal_en_passant()
            if b.is_castling(m):
                opp_r = req_r & (c.BB_RANK_8 if own == c.WHITE else c.BB_RANK_1)
                if (p.castling_rights & opp_r) != opp_r: continue
                creq = opp_r
            else:
                if p.castling_rights != req_r: continue
                creq = req_r
            if p.is_check() and not p.is_checkmate():
                has_q = False
                for m2 in p.legal_moves:
                    if p.is_capture(m2): continue
                    assert not p.is_castling(m2)
                    q2 = p.copy(stack=False); q2.push(m2)
                    if (q2.castling_rights & creq) == creq:
                        has_q = True; break
                if not has_q:
                    st['CHK_FORCED'] += 1; continue
            # R1 / MATE_R1
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~rmask):
                    a = b.copy(stack=False)
                    a.set_piece_at(z, a.remove_piece_at(m.from_square))
                    if is_paired_strict(a, code) and replay_check(a, [c.Move(z, m.to_square)], p):
                        if p.is_checkmate():
                            # EXTRA STRICT check on ALL 2,031 MATE_R1: rebuild a from build_board!
                            au = a.occupied_co[0] & a.knights
                            av = a.occupied_co[1] & a.knights
                            a_chk = build_board(cn, d, code, au, av)
                            assert exact_key(a_chk) == exact_key(a)
                            assert replay_check(a_chk, [c.Move(z, m.to_square)], p)
                            st['MATE_R1'] += 1
                        else:
                            st['R1'] += 1
                        closed = True; break
                if closed: continue
            if p.is_checkmate():
                st['GAP_MATE'] += 1
                gaps.append(f"{cn} {d} {code} {u} {v} {m.uci()} {b.board_fen()} MATE")
                continue
            moves[m] = p

        if not moves: continue
        own_ks = list(b.pieces(c.KNIGHT, own))
        opp_ks = list(b.pieces(c.KNIGHT, opp))

        # R3_SWAP
        for x in own_ks:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied & ~rmask):
                if not moves: break
                for k in opp_ks:
                    if not moves: break
                    z_mask = c.BB_KNIGHT_ATTACKS[k] & (~b.occupied | (1 << x)) & ~rmask & ~(1 << w)
                    for z in bits(z_mask):
                        a = b.copy(stack=False)
                        a.set_piece_at(w, a.remove_piece_at(x))
                        a.set_piece_at(z, a.remove_piece_at(k))
                        if not is_paired_strict(a, code): continue
                        for m, p in list(moves.items()):
                            if m.from_square == x: continue
                            if replay_check(a, [m, c.Move(z, k), c.Move(w, x)], p):
                                st['R3_SWAP'] += 1; del moves[m]
                        if not moves: break
        if not moves: continue

        # R5_RT
        for x in own_ks:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                if not moves: break
                for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~rmask):
                    a = b.copy(stack=False)
                    a.set_piece_at(z, a.remove_piece_at(x))
                    if not is_paired_strict(a, code): continue
                    q = a.copy(stack=False); q.turn = opp
                    for wait in q.legal_moves:
                        if q.piece_type_at(wait.from_square) == c.PAWN or q.is_capture(wait) or q.is_castling(wait): continue
                        qt = q.copy(stack=False); qt.push(wait)
                        if qt.castling_rights != q.castling_rights: continue
                        rev_w = c.Move(wait.to_square, wait.from_square)
                        for m, p in list(moves.items()):
                            if m.from_square == x: continue
                            if replay_check(a, [m, wait, c.Move(z, w), rev_w, c.Move(w, x)], p):
                                st['R5_RT'] += 1; del moves[m]
                        if not moves: break
                    if not moves: break
        if not moves: continue

        # R3_ROOK (STRICT: rebuild from build_board!)
        for x in own_ks:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied & ~rmask):
                if not moves: break
                for ncode, r_cur, r_alt in adj_rooks(cn, d, code, opp):
                    if (b.occupied & (1 << r_alt)) and r_alt != x: continue
                    if r_alt == w: continue
                    a = b.copy(stack=False)
                    a.set_piece_at(w, a.remove_piece_at(x))
                    a.set_piece_at(r_alt, a.remove_piece_at(r_cur))
                    if not is_paired_strict(a, ncode): continue
                    au = a.occupied_co[0] & a.knights; av = a.occupied_co[1] & a.knights
                    a_chk = build_board(cn, d, ncode, au, av)
                    assert exact_key(a_chk) == exact_key(a)
                    for m, p in list(moves.items()):
                        if m.from_square == x: continue
                        if replay_check(a_chk, [m, c.Move(r_alt, r_cur), c.Move(w, x)], p):
                            st['R3_ROOK'] += 1; del moves[m]
                    if not moves: break
        if not moves: continue

        # R3_OWN_ROOK
        for ncode, r_cur, r_alt in adj_rooks(cn, d, code, own):
            if not moves: break
            if b.occupied & (1 << r_alt): continue
            for k in opp_ks:
                if not moves: break
                z_mask = c.BB_KNIGHT_ATTACKS[k] & (~b.occupied | (1 << r_cur)) & ~rmask & ~(1 << r_alt)
                for z in bits(z_mask):
                    a = b.copy(stack=False)
                    a.set_piece_at(r_alt, a.remove_piece_at(r_cur))
                    a.set_piece_at(z, a.remove_piece_at(k))
                    if not is_paired_strict(a, ncode): continue
                    au = a.occupied_co[0] & a.knights; av = a.occupied_co[1] & a.knights
                    a_chk = build_board(cn, d, ncode, au, av)
                    assert exact_key(a_chk) == exact_key(a)
                    for m, p in list(moves.items()):
                        if m.from_square == r_cur: continue
                        if replay_check(a_chk, [m, c.Move(z, k), c.Move(r_alt, r_cur)], p):
                            st['R3_OWN_ROOK'] += 1; del moves[m]
                    if not moves: break

        for m, p in moves.items():
            st['GAP'] += 1
            gaps.append(f"{cn} {d} {code} {u} {v} {m.uci()} {b.board_fen()}")

    return st, gaps

if __name__ == '__main__':
    t0 = time.time()
    by_grp = defaultdict(list)
    miss_lines = (T29 / 'ds_postd_v2.miss').read_text().splitlines()
    assert len(miss_lines) == 95542
    for l in miss_lines:
        cn, d, code, u, v = l.split()
        by_grp[(cn, int(d))].append((int(code), int(u), int(v)))
    tasks = [(cn, d, rows) for (cn, d), rows in sorted(by_grp.items())]
    grand = Counter()
    all_gaps = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for st, gaps in ex.map(audit_group, tasks):
            grand.update(st)
            all_gaps.extend(gaps)
    saved_gaps = (T29 / 'ds_postd_v2.gap').read_text().splitlines()
    assert grand['GAP_MATE'] == 0
    assert len(all_gaps) == len(saved_gaps) == 5000
    assert set(all_gaps) == set(saved_gaps)
    print(f"PASS AUDIT 4 ({time.time()-t0:.1f}s): ALL 95,542 misses & exact 5,000 gaps verified clean-room!")
    for k, v in sorted(grand.items()):
        print(f"  {k:12s}: {v:,d}")
