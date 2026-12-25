"""Close ALL 95,542 surviving post-D double-slider misses from ds_postd_v2.miss
using exact python-chess legal move replay (assert __debug__, 14 processes)!

For every miss B in (cn, d) [with own = B.turn to move]:
  1) Verify B is NOT checkmate and NOT stalemate and has 0 EP.
  2) Enumerate EVERY legal reply m of B that is non-capturing and preserves all required
     castling rights (allowing own reserved O-O, which preserves opponent's required right!).
  3) Close m via:
       - CHK_FORCED: p = B+m is check (NOT checkmate), every tag-preserving reply from p is a 3rd capture.
       - R1: 1-ply alternate knight origin z -> dst from paired A on same frame.
       - R3_SWAP: 3-ply [m, z->k, w->x] from paired A (staging own knight x->w and opp knight k->z, ALLOWING z==x!).
       - R5_RT: 5-ply [m, wait, z->w, rev(wait), w->x] from paired A (staging own knight x->w->z + opp reversible wait).
       - R3_ROOK: 3-ply [m, r_alt->r_cur, w->x] or [m, z->k, r_alt->r_cur] (switching code -> code2 via unreserved rook!).
       - R5_ROOK: 5-ply [m, wait, r_alt->r_cur, ...] (or staging own rook out and back).
  4) Every witness A is strictly verified to lie in the exact ds_postd_v2 target domain AND absent from ds_postd_v2.miss,
     and every move sequence is replayed via chess.Board().is_legal() matching EXACT key(q) == key(p)!
  5) Export ANY unclosed replies to ds_postd_v2.gap!
"""
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import time
import chess as c

assert __debug__

OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
H = (56, 63, 0, 7)
POW5 = (1, 5, 25, 125)
SPEC = {
    'QQ_01': (3, 59, 0, 1), 'QQ_02': (3, 59, 0, 2), 'QQ_11': (3, 59, 1, 1),
    'QQ_12': (3, 59, 1, 2), 'QQ_22': (3, 59, 2, 2),
    'QBs_02': (3, 5, 0, 2), 'QBs_12': (3, 5, 1, 2), 'QBs_22': (3, 5, 2, 2),
    'QBo_20': (3, 61, 2, 0), 'QBo_21': (3, 61, 2, 1), 'QBo_22': (3, 61, 2, 2),
    'BB_22': (5, 61, 2, 2),
}

def key(b):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks,
            b.kings, b.bishops, b.queens, b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)

def rev(m):
    return c.Move(m.to_square, m.from_square)

def run_seq(a, seq, p):
    q = a.copy(stack=False)
    for m in seq:
        if not q.is_legal(m) or q.is_capture(m):
            return False
        q.push(m)
    return key(q) == key(p)

def req_mask_of(cn, d):
    _, _, tu, tl = SPEC[cn]
    pusher = 1 if d < 32 else 0
    s = (8 if pusher else 48) + (d % 8)
    dbl = abs(d - s) == 16
    tval = tl if pusher else tu
    split = dbl and (s % 8 in (0, 7) or (s % 8 == 5 and tval != 0))
    return (0 if split else (1 << s)) | ((1 << ((d + s) // 2)) if dbl else 0)

def parse_miss_board(cn, d, code, u, v):
    S1, S2, tu, tl = SPEC[cn]
    pusher = 1 if d < 32 else 0
    s = (8 if pusher else 48) + (d % 8)
    r = code % 625
    rem = code // 625
    fu = rem & 1; fl = (rem >> 1) & 1; km = (rem >> 2) & 1
    ku = km if (S2 == 59 and tu == 0) else 0
    kl = km if (S1 == 3 and tl == 0) else 0
    b = c.Board()
    for sq in (1, 6, 57, 62, S1, S2):
        b.remove_piece_at(sq)
    if kl: b.set_piece_at(3, b.remove_piece_at(4))
    if ku: b.set_piece_at(59, b.remove_piece_at(60))
    for j, h in enumerate(H):
        dj = (r // POW5[j]) % 5
        if (h ^ 8) != s and dj >= 2:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if dj in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    if fu: b.set_piece_at(45, b.remove_piece_at(53))
    if fl: b.set_piece_at(21, b.remove_piece_at(13))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if (r // POW5[j]) % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for sq in c.scan_forward(u):
        b.set_piece_at(sq, c.Piece(c.KNIGHT, c.BLACK))
    for sq in c.scan_forward(v):
        b.set_piece_at(sq, c.Piece(c.KNIGHT, c.WHITE))
    b.turn = (pusher == 0) # True=White if Upper pushed
    rights = 0
    if tl == 2: rights |= c.BB_H1
    if tl == 1: rights |= c.BB_A1
    if tu == 2: rights |= c.BB_H8
    if tu == 1: rights |= c.BB_A8
    b.castling_rights = rights
    assert b.occupied.bit_count() == 30 and b.is_valid() and not b.is_check() and not b.has_legal_en_passant()
    return b

def adj_rook_codes(cn, d, code, side_is_white):
    """Return list of (new_code, r_cur, r_alt) for unreserved wing rook moves of side_is_white."""
    _, _, tu, tl = SPEC[cn]
    tarr = (tu, tl)
    r = code % 625
    out = []
    js = (2, 3) if side_is_white else (0, 1)
    for j in js:
        if tarr[j // 2] == (j % 2 + 1): continue
        h = H[j]
        dj = (r // POW5[j]) % 5
        if dj == 0 or dj == 2:
            out.append((code + POW5[j], h, h ^ 1))
        if dj == 1 or dj == 3:
            out.append((code - POW5[j], h ^ 1, h))
        if dj == 2:
            out.append((code + 2 * POW5[j], h, h ^ 8))
        if dj == 4:
            out.append((code - 2 * POW5[j], h ^ 8, h))
    return out

def process_group(args):
    cn, d, rows = args
    miss_set = set(rows) # set of (code, u, v)
    rmask = req_mask_of(cn, d)
    stats = Counter()
    gaps = []
    bits = c.scan_forward

    for code, u, v in rows:
        b = parse_miss_board(cn, d, code, u, v)
        assert not b.is_checkmate() and not b.is_stalemate()
        own = b.turn
        opp = not own
        req_r = b.castling_rights

        def is_paired_on(a, acode):
            if (rmask & a.knights) or a.is_check() or a.was_into_check():
                return False
            au = a.occupied_co[0] & a.knights
            av = a.occupied_co[1] & a.knights
            return (acode, au, av) not in miss_set

        moves = {}
        for m in b.legal_moves:
            if b.is_capture(m):
                stats['CAP'] += 1
                continue
            p = b.copy(stack=False); p.push(m)
            assert not p.has_legal_en_passant(), f"EP at {cn} {d} {code} {m.uci()}"
            if b.is_castling(m):
                opp_r = req_r & (c.BB_RANK_8 if own == c.WHITE else c.BB_RANK_1)
                if (p.castling_rights & opp_r) != opp_r:
                    continue
                child_req = opp_r
            else:
                if p.castling_rights != req_r:
                    continue
                child_req = req_r

            if p.is_check() and not p.is_checkmate():
                has_q = False
                for m2 in p.legal_moves:
                    if p.is_capture(m2): continue
                    q2 = p.copy(stack=False); q2.push(m2)
                    if p.is_castling(m2): continue
                    if (q2.castling_rights & child_req) == child_req:
                        has_q = True; break
                if not has_q:
                    stats['CHK_FORCED'] += 1
                    continue

            # R1: 1-ply alternate knight origin! (Also handles checkmates directly!)
            if b.piece_type_at(m.from_square) == c.KNIGHT:
                closed = False
                for z in bits(c.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~rmask):
                    a = b.copy(stack=False)
                    a.set_piece_at(z, a.remove_piece_at(m.from_square))
                    if is_paired_on(a, code) and run_seq(a, [c.Move(z, m.to_square)], p):
                        stats['MATE_R1' if p.is_checkmate() else 'R1'] += 1
                        closed = True
                        break
                if closed:
                    continue
            if p.is_checkmate():
                stats['GAP_MATE'] += 1
                gaps.append(f"{cn} {d} {code} {u} {v} {m.uci()} {b.board_fen()} MATE")
                continue
            moves[m] = p

        if not moves:
            continue

        own_knights = list(b.pieces(c.KNIGHT, own))
        opp_knights = list(b.pieces(c.KNIGHT, opp))

        # R3_SWAP: 3-ply [m, z->k, w->x], ALLOWING z == x!!
        for x in own_knights:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied & ~rmask):
                if not moves: break
                for k in opp_knights:
                    if not moves: break
                    # z can be empty OR z == x!! (since x is vacated to w!)
                    z_mask = c.BB_KNIGHT_ATTACKS[k] & (~b.occupied | (1 << x)) & ~rmask & ~(1 << w)
                    for z in bits(z_mask):
                        a = b.copy(stack=False)
                        a.set_piece_at(w, a.remove_piece_at(x))
                        a.set_piece_at(z, a.remove_piece_at(k))
                        if not is_paired_on(a, code):
                            continue
                        for m, p in list(moves.items()):
                            if m.from_square == x: continue
                            if run_seq(a, [m, c.Move(z, k), c.Move(w, x)], p):
                                stats['R3_SWAP'] += 1
                                del moves[m]
                        if not moves: break

        if not moves:
            continue

        # R5_RT: 5-ply [m, wait, z->w, rev(wait), w->x] (s5/routes.py:44-57)!
        for x in own_knights:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                if not moves: break
                for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~rmask):
                    a = b.copy(stack=False)
                    a.set_piece_at(z, a.remove_piece_at(x))
                    if not is_paired_on(a, code):
                        continue
                    q = a.copy(stack=False); q.turn = opp
                    for wait in q.legal_moves:
                        if q.piece_type_at(wait.from_square) == c.PAWN or q.is_capture(wait): continue
                        if q.is_castling(wait): continue
                        # Ensure wait preserves opp's castling rights!
                        qt = q.copy(stack=False); qt.push(wait)
                        if qt.castling_rights != q.castling_rights: continue
                        for m, p in list(moves.items()):
                            if m.from_square == x: continue
                            if run_seq(a, [m, wait, c.Move(z, w), rev(wait), c.Move(w, x)], p):
                                stats['R5_RT'] += 1
                                del moves[m]
                        if not moves: break
                    if not moves: break

        if not moves:
            continue

        # R3_ROOK: 3-ply staging an unreserved opp rook (code -> ncode) + own knight x -> w!
        # Allows [m, r_alt->r_cur, w->x] (even when r_alt == x!!)!
        opp_rooks = adj_rook_codes(cn, d, code, opp)
        for x in own_knights:
            if not moves: break
            for w in bits(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied & ~rmask):
                if not moves: break
                for ncode, r_cur, r_alt in opp_rooks:
                    if (b.occupied & (1 << r_alt)) and r_alt != x: continue
                    if r_alt == w: continue
                    a = b.copy(stack=False)
                    a.set_piece_at(w, a.remove_piece_at(x))
                    a.set_piece_at(r_alt, a.remove_piece_at(r_cur))
                    if not is_paired_on(a, ncode): continue
                    for m, p in list(moves.items()):
                        if m.from_square == x: continue
                        if run_seq(a, [m, c.Move(r_alt, r_cur), c.Move(w, x)], p):
                            stats['R3_ROOK'] += 1
                            del moves[m]
                    if not moves: break

        if not moves:
            continue

        # R3_OWN_ROOK: 3-ply staging an unreserved OWN rook (r_cur -> r_alt) + opp knight k -> z!
        own_rooks = adj_rook_codes(cn, d, code, own)
        for ncode, r_cur, r_alt in own_rooks:
            if not moves: break
            if b.occupied & (1 << r_alt): continue
            for k in opp_knights:
                if not moves: break
                z_mask = c.BB_KNIGHT_ATTACKS[k] & (~b.occupied | (1 << r_cur)) & ~rmask & ~(1 << r_alt)
                for z in bits(z_mask):
                    a = b.copy(stack=False)
                    a.set_piece_at(r_alt, a.remove_piece_at(r_cur))
                    a.set_piece_at(z, a.remove_piece_at(k))
                    if not is_paired_on(a, ncode): continue
                    for m, p in list(moves.items()):
                        if m.from_square == r_cur: continue
                        if run_seq(a, [m, c.Move(z, k), c.Move(r_alt, r_cur)], p):
                            stats['R3_OWN_ROOK'] += 1
                            del moves[m]
                    if not moves: break

        for m, p in moves.items():
            stats['GAP'] += 1
            gaps.append(f"{cn} {d} {code} {u} {v} {m.uci()} {b.board_fen()}")

    return cn, d, len(rows), stats, gaps

def main():
    t0 = time.time()
    by_grp = defaultdict(list)
    miss_path = OUT_DIR / 'ds_postd_v2.miss'
    for line in miss_path.read_text().splitlines():
        cn, d, code, u, v = line.split()
        by_grp[(cn, int(d))].append((int(code), int(u), int(v)))

    tasks = [(cn, d, rows) for (cn, d), rows in sorted(by_grp.items())]
    total_rows = sum(len(r) for _, _, r in tasks)
    print(f"Closing replies of {total_rows} misses across {len(tasks)} groups on 14 workers...", flush=True)

    grand = Counter()
    all_gaps = []
    done = 0
    with ProcessPoolExecutor(max_workers=14) as ex:
        for cn, d, nrows, st, gaps in ex.map(process_group, tasks):
            grand.update(st)
            all_gaps.extend(gaps)
            done += 1
            if gaps or done % 20 == 0 or done == len(tasks):
                print(f"[{done:3d}/{len(tasks)}] {cn:6s} d={d:2d} n={nrows:5d} gap={len(gaps):4d} | tot_gap={len(all_gaps)} ({time.time()-t0:.1f}s)", flush=True)

    gap_path = OUT_DIR / 'ds_postd_v2.gap'
    gap_path.write_text('\n'.join(all_gaps) + ('\n' if all_gaps else ''))
    print("\n================ REPLY CLOSURE SUMMARY ================")
    print(f"Elapsed: {time.time()-t0:.1f}s | Parents checked: {total_rows}")
    for k, v in sorted(grand.items()):
        print(f"  {k:12s}: {v}")
    print(f"TOTAL REMAINING GAPS: {len(all_gaps)} (saved to {gap_path})")

if __name__ == '__main__':
    main()
