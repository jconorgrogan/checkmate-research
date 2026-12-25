"""Close ALL 599 distinct non-O×N I-postD targets (28 NxR, 63 NxP, 508 PxN) by
backward quiet-move BFS (on the 30-piece board, reversing knight, unreserved rook,
and safe pawn steps) to find ANY legal sequence from an independently-proved paired
31-piece s5 state (outside s5/*.out) -> Capture 2 -> quiet path -> exact target!

Every discovered witness (paired_s5_seed, move_sequence) is independently replayed
forward with python-chess (assert __debug__), checking:
  1. Seed is a valid, non-checking s5 target OUTSIDE s5/*.out (so paired by Checkmate-31-Equality!).
  2. Every move in move_sequence is legal, preserves reserved castling rights, and ends at the EXACT target FEN (turn, rights, 0 EP)!
"""
import sys
import time
from pathlib import Path
from collections import deque, Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

EQ31 = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality')
S5_DIR = EQ31 / 's5'
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5

IN_FILE = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16/i_postd_small.txt')
OUT_CERT = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16/i_postd_599_s5.cert')

bits = c.scan_forward
HCORN = [56, 63, 0, 7]

def key(b):
    return (
        b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns,
        b.rooks, b.kings, b.bishops, b.queens,
        b.turn, b.castling_rights,
        b.ep_square if b.has_legal_en_passant() else None,
    )

def banned(tag, d):
    s = (8 if d < 32 else 48) + d % 8
    double = abs(d - s) == 16
    split = double and (s % 8 in (0, 7) or (s % 8 == 5 and tag[1 + int(d < 32)] != '0'))
    return (0 if split else 1 << s) | (1 << ((d + s) // 2) if double else 0)

def reservation(tag):
    res = 0
    if tag[1] == '1': res |= c.BB_A8
    elif tag[1] == '2': res |= c.BB_H8
    if tag[2] == '1': res |= c.BB_A1
    elif tag[2] == '2': res |= c.BB_H1
    return res

def is_valid_s5_frame(tag, d, r):
    """Exact s5/plus.cpp:32-34, 52-59 domain validity check for base frames (0 <= r < 5000)."""
    Q = (tag[0] == 'Q')
    tarr = (int(tag[1]), int(tag[2]))
    t = 1 if d < 32 else 0
    s = (8 if t else 48) + d % 8
    if not (16 <= d < 48): return False
    if (s % 8 in (0, 7) or (s % 8 == 5 and tarr[t])) and abs(d - s) == 8: return False
    if not (0 <= r < 5000): return False
    if r >= 2500 and not (Q and tarr[1] == 0): return False
    P = (1, 5, 25, 125)
    for j in range(4):
        dig = (r // P[j]) % 5
        if tarr[j // 2] == (j % 2 + 1) and dig not in (0, 2): return False
        if (HCORN[j] ^ 8) == s and dig < 2: return False
    for j in (0, 1):
        if ((r // 625) >> j) & 1:
            if tarr[j] == 0 or s == (13 if j else 53): return False
    return True

def encode_s5_r(b, tag, d):
    """If b is a valid 31-piece s5 frame for (tag, d), return r (int); else None!
    Checks exact equivalence with parse5!"""
    if b.occupied.bit_count() != 31: return None
    if b.turn != (d >= 32): return None
    if b.castling_rights != reservation(tag): return None
    if b.is_check() or b.was_into_check(): return None
    if b.has_legal_en_passant(): return None
    if banned(tag, d) & b.knights: return None
    # Check kings, queens, bishops
    s = (8 if d < 32 else 48) + d % 8
    kd1 = 0
    if b.king(c.WHITE) == c.D1:
        if tag[0] != 'Q' or tag[2] != '0': return None
        kd1 = 1
    elif b.king(c.WHITE) != c.E1: return None
    if b.king(c.BLACK) != c.E8: return None
    # Check bishops & queens home (except d1 or f1 missing!)
    if tag[0] == 'Q':
        if b.queens != (1 << c.D8) or b.bishops != ((1<<c.C1)|(1<<c.F1)|(1<<c.C8)|(1<<c.F8)): return None
    else:
        if b.queens != ((1 << c.D1)|(1 << c.D8)) or b.bishops != ((1<<c.C1)|(1<<c.C8)|(1<<c.F8)): return None
    # Check 2 knights per side
    if len(b.pieces(c.KNIGHT, c.WHITE)) != 2 or len(b.pieces(c.KNIGHT, c.BLACK)) != 2: return None
    # Check the D pawn is at d
    d_col = (d < 32)
    if b.piece_at(d) != c.Piece(c.PAWN, d_col): return None
    # Decode wing digits
    r = 0
    for j, h in enumerate(HCORN):
        rcol = (j >= 2)
        is_d_wing = ((h ^ 8) == s)
        # Where is rook on wing j?
        if b.piece_at(h) == c.Piece(c.ROOK, rcol): rpos = 0
        elif b.piece_at(h ^ 1) == c.Piece(c.ROOK, rcol): rpos = 1
        elif b.piece_at(h ^ 8) == c.Piece(c.ROOK, rcol): rpos = 4
        else: return None
        # Check reservation
        if int(tag[1 + j // 2]) == (j % 2 + 1) and rpos != 0: return None
        if rpos == 4:
            if not is_d_wing and b.piece_at(h ^ 16) != c.Piece(c.PAWN, rcol): return None
            digit = 4
        else:
            if is_d_wing:
                # s5/plus.cpp:56 enforces digit >= 2 whenever (h ^ 8) == s!
                digit = rpos + 2
            else:
                if b.piece_at(h ^ 8) == c.Piece(c.PAWN, rcol): pstep = 0
                elif b.piece_at(h ^ 16) == c.Piece(c.PAWN, rcol): pstep = 1
                else: return None
                digit = 2 * pstep + rpos
        r += digit * (5 ** j)
    # Check f-pawns
    for j, h in enumerate([53, 13]):
        fcol = (j == 1)
        if h == s:
            continue
        if b.piece_at(h) == c.Piece(c.PAWN, fcol): pass
        elif b.piece_at(h ^ 24) == c.Piece(c.PAWN, fcol):
            if tag[1 + j] == '0': return None
            r += 625 << j
        else: return None
    r += 2500 * kd1
    if not is_valid_s5_frame(tag, d, r):
        return None
    # Check ALL remaining pawns (non-a/f/h, non-s) are home!
    # Quick exact check via parse5!
    u = b.occupied_co[0] & b.knights
    v = b.occupied_co[1] & b.knights
    sline = f"{tag} {d} {r} {u} {v}"
    try:
        chk = parse5(sline)
    except Exception:
        return None
    if chk.board_fen() != b.board_fen() or chk.turn != b.turn or chk.castling_rights != b.castling_rights:
        return None
    return r, u, v, sline

def load_s5_miss(tag, d):
    p = S5_DIR / f'{tag}.{d}.out'
    if not p.exists(): return None
    return {tuple(map(int, l.split()[2:])) for l in p.read_text().splitlines()}

# Cache miss sets per worker
MISS_CACHE = {}
def is_paired_s5(b, tag, d):
    """Return sline if b is a VALID PAIRED 31-piece state in s5 (tag, d), else None."""
    if (tag, d) not in MISS_CACHE:
        MISS_CACHE[(tag, d)] = load_s5_miss(tag, d)
    miss = MISS_CACHE[(tag, d)]
    if miss is None: return None
    enc = encode_s5_r(b, tag, d)
    if enc is None: return None
    r, u, v, sline = enc
    assert is_valid_s5_frame(tag, d, r)
    if (r, u, v) not in miss:
        return sline
    return None

def try_uncapture_to_s5(b, tag, d, det, mv_hint):
    """Given a 30-piece board `b`, try reversing Capture 2 (and optional checking knight move before Capture 2!)
    to land on a PAIRED 31-piece s5 state for (tag, d) (or ANY valid d for this tag!)!
    Returns (seed_sline, forward_moves_from_seed_to_b) or None!
    """
    # Check what piece is missing besides d1/f1:
    #   - det == 'PxN': a knight of color `b.turn` (Wait: if b.turn just moved? No, in backward BFS `b` can have EITHER turn!)
    #     Wait: the missing piece type is fixed by `b`! Count pieces in `b`:
    kn_w = len(b.pieces(c.KNIGHT, c.WHITE))
    kn_b = len(b.pieces(c.KNIGHT, c.BLACK))
    r_w = len(b.pieces(c.ROOK, c.WHITE))
    r_b = len(b.pieces(c.ROOK, c.BLACK))
    p_w = len(b.pieces(c.PAWN, c.WHITE))
    p_b = len(b.pieces(c.PAWN, c.BLACK))

    # Candidate d values to test: primary `d`, plus any other ordinary moved pawn on `b`!
    cand_ds = [d]

    if kn_w + kn_b == 3:
        # Missing 1 knight of color `vcol = WHITE if kn_w == 1 else BLACK`!
        # Capture 2 was a pawn of `cap_col = not vcol` capturing that knight on `pto`!
        # Wait: `b.turn` MUST be `vcol` immediately after `cap_col` played `PxN`!
        vcol = c.WHITE if kn_w == 1 else c.BLACK
        cap_col = not vcol
        if b.turn != vcol:
            return None
        # Find the displaced pawn of `cap_col`! (A file where cap_col has 2 pawns, or 1 pawn on a file where another file is missing!)
        # Actually try EVERY pawn of `cap_col` on `b` whose diagonal predecessor square is EMPTY!
        back_step = -8 if cap_col == c.WHITE else 8
        for pto in b.pieces(c.PAWN, cap_col):
            pr = pto // 8
            pf = pto % 8
            fr = pr + (-1 if cap_col == c.WHITE else 1)
            if not (1 <= fr <= 6): continue
            for df in (-1, 1):
                ff = pf + df
                if not (0 <= ff <= 7): continue
                pfrom = fr * 8 + ff
                if b.piece_at(pfrom) is not None: continue
                # Build pre-PxN 31-piece board: move pawn pto -> pfrom, put vcol knight on pto, turn = cap_col!
                pre = b.copy(stack=False)
                pre.set_piece_at(pfrom, pre.remove_piece_at(pto))
                pre.set_piece_at(pto, c.Piece(c.KNIGHT, vcol))
                pre.turn = cap_col
                if not pre.is_valid(): continue
                # Verify forward legality: pre -> b via Move(pfrom, pto)!
                m_cap = c.Move(pfrom, pto)
                if not pre.is_legal(m_cap): continue
                # Case 1: `pre` itself is a paired s5 state!
                if not pre.is_check():
                    for cd in cand_ds:
                        sl = is_paired_s5(pre, tag, cd)
                        if sl is not None:
                            return sl, [m_cap]
                # Case 2: `pre` is in check (or not in check!) and came from 1 quiet move by `vcol` (e.g. knight jumping to `pto` giving check!)
                # Reverse a `vcol` knight move to `pto` (or ANY `vcol` knight/rook move!)!
                # Check reversing knight move `z -> pto`!
                for z in bits(c.BB_KNIGHT_ATTACKS[pto] & ~pre.occupied):
                    pre2 = pre.copy(stack=False)
                    pre2.set_piece_at(z, pre2.remove_piece_at(pto))
                    pre2.turn = vcol
                    if not pre2.is_valid() or pre2.is_check(): continue
                    m_chk = c.Move(z, pto)
                    if not pre2.is_legal(m_chk): continue
                    for cd in cand_ds:
                        sl = is_paired_s5(pre2, tag, cd)
                        if sl is not None:
                            return sl, [m_chk, m_cap]
                # Also check reversing a quiet move of ANOTHER `vcol` piece (e.g. a7-a6 or h6-h5 in w5c3!)
                if not pre.is_check():
                    for nsq in pre.pieces(c.KNIGHT, vcol):
                        for z in bits(c.BB_KNIGHT_ATTACKS[nsq] & ~pre.occupied):
                            pre2 = pre.copy(stack=False)
                            pre2.set_piece_at(z, pre2.remove_piece_at(nsq))
                            pre2.turn = vcol
                            if not pre2.is_valid() or pre2.is_check(): continue
                            m_q = c.Move(z, nsq)
                            if not pre2.is_legal(m_q): continue
                            for cd in cand_ds:
                                sl = is_paired_s5(pre2, tag, cd)
                                if sl is not None:
                                    return sl, [m_q, m_cap]
    elif r_w + r_b == 3:
        # Missing 1 rook (Ra1 in Q02/Q12/Q22 d=18)!
        vcol = c.WHITE if r_w == 1 else c.BLACK
        cap_col = not vcol
        if b.turn != vcol: return None
        # Capturing knight is on a1 (0), b1 (1), or a2 (8) (or h1/g1/h2)
        for ksq in b.pieces(c.KNIGHT, cap_col):
            if ksq not in (0, 1, 8, 7, 6, 15, 56, 57, 48, 63, 62, 55): continue
            for z in bits(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                pre = b.copy(stack=False)
                pre.set_piece_at(z, pre.remove_piece_at(ksq))
                pre.set_piece_at(ksq, c.Piece(c.ROOK, vcol))
                pre.turn = cap_col
                if not pre.is_valid() or pre.is_check(): continue
                m_cap = c.Move(z, ksq)
                if not pre.is_legal(m_cap): continue
                for cd in cand_ds:
                    sl = is_paired_s5(pre, tag, cd)
                    if sl is not None:
                        return sl, [m_cap]
    elif p_w + p_b == 15:
        # Missing 1 pawn (`NxP` in w5c3 / w5ucorner)!
        vcol = c.WHITE if p_w == 7 else c.BLACK
        cap_col = not vcol
        if b.turn != vcol: return None
        # Find missing pawn file!
        miss_f = next(f for f in range(8) if not any(b.piece_at(r*8+f) == c.Piece(c.PAWN, vcol) for r in range(1, 7)))
        for ksq in b.pieces(c.KNIGHT, cap_col):
            if ksq % 8 != miss_f: continue
            for z in bits(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                pre = b.copy(stack=False)
                pre.set_piece_at(z, pre.remove_piece_at(ksq))
                pre.set_piece_at(ksq, c.Piece(c.PAWN, vcol))
                pre.turn = cap_col
                if not pre.is_valid() or pre.is_check(): continue
                m_cap = c.Move(z, ksq)
                if not pre.is_legal(m_cap): continue
                # Direct check (pre is s5!)
                for cd in cand_ds:
                    sl = is_paired_s5(pre, tag, cd)
                    if sl is not None:
                        return sl, [m_cap]
                # Also 1 quiet move back (e.g. f2-f3 or a7-a6 or h8-h7 BEFORE NxP in w5c3 / w5ucorner!)
                # Reverse ANY quiet move of `vcol` (pawn unstep or unreserved rook move or knight move)!
                # Pawn unstep:
                step_back = -8 if vcol == c.WHITE else 8
                for psq in pre.pieces(c.PAWN, vcol):
                    prev_p = psq + step_back
                    if 8 <= prev_p < 56 and not pre.piece_at(prev_p):
                        pre2 = pre.copy(stack=False)
                        pre2.set_piece_at(prev_p, pre2.remove_piece_at(psq))
                        pre2.turn = vcol
                        if pre2.is_valid() and not pre2.is_check() and pre2.is_legal(c.Move(prev_p, psq)):
                            for cd in cand_ds:
                                sl = is_paired_s5(pre2, tag, cd)
                                if sl is not None:
                                    return sl, [c.Move(prev_p, psq), m_cap]
                # Rook unmove:
                for rsq in pre.pieces(c.ROOK, vcol):
                    for m_r in pre.generate_legal_moves(from_mask=1 << rsq):
                        pass # check pseudo-legal reverse rook step within wing
                    # Simple wing rook reverse
                    for h in HCORN:
                        if rsq in (h, h ^ 1, h ^ 8):
                            for prev_r in (h, h ^ 1, h ^ 8):
                                if prev_r == rsq or pre.piece_at(prev_r): continue
                                pre2 = pre.copy(stack=False)
                                pre2.set_piece_at(prev_r, pre2.remove_piece_at(rsq))
                                pre2.turn = vcol
                                if pre2.is_valid() and not pre2.is_check() and pre2.is_legal(c.Move(prev_r, rsq)):
                                    a_chk = pre2.copy(stack=False); a_chk.push(c.Move(prev_r, rsq))
                                    if a_chk.castling_rights == pre2.castling_rights:
                                        for cd in cand_ds:
                                            sl = is_paired_s5(pre2, tag, cd)
                                            if sl is not None:
                                                return sl, [c.Move(prev_r, rsq), m_cap]
    return None

def solve_one_line(line):
    fen, meta, _ = line.split(' | ')
    src, tag, d_str, det, mv = meta.split()
    d = int(d_str)
    target = c.Board(fen + ' 0 1')
    res_rights = target.castling_rights

    # Backward BFS on 30-piece states!
    # Reversing a quiet move by `prev_col = not b.turn`:
    #   - knight jump `dst -> src` (must be legal forward `src -> dst` and non-checking!)
    #   - unreserved rook move within its 3-square wing shelter (must preserve castling rights!)
    #   - pawn unstep by 1 square (only for non-displaced pawns above home rank!)
    #   - Wait: also reversing a slider move (bishop/queen)? None of the 599 moved a bishop/queen!
    q = deque([(target, [])])  # (board, forward_moves_from_board_to_target)
    seen = {key(target)}

    max_nodes = 4000
    popped = 0
    while q and popped < max_nodes:
        b, fwd_tail = q.popleft()
        popped += 1

        # Test if `b` directly uncaptures to a paired s5 state!
        hit = try_uncapture_to_s5(b, tag, d, det, mv)
        if hit is not None:
            sl, cap_seq = hit
            full_seq = cap_seq + fwd_tail
            # INDEPENDENT FORWARD VERIFICATION from parse5(sl)!
            sb = parse5(sl)
            assert is_paired_s5(sb, tag, d) == sl
            cur = sb.copy(stack=False)
            for m in full_seq:
                assert cur.is_legal(m)
                cur.push(m)
            assert key(cur) == key(target)
            return True, (fen, tag, det, sl, [m.uci() for m in full_seq])

        # Expand backward predecessors (1 quiet move by `prev_col = not b.turn`)
        if len(fwd_tail) >= 6:
            continue
        prev_col = not b.turn
        # 1) Reverse knight moves of `prev_col`
        for ksq in b.pieces(c.KNIGHT, prev_col):
            for z in bits(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                pre = b.copy(stack=False)
                pre.set_piece_at(z, pre.remove_piece_at(ksq))
                pre.turn = prev_col
                if not pre.is_valid() or pre.is_check(): continue
                m = c.Move(z, ksq)
                if not pre.is_legal(m): continue
                # Verify forward push preserves rights & no EP!
                chk = pre.copy(stack=False); chk.push(m)
                if chk.castling_rights != res_rights or chk.has_legal_en_passant(): continue
                pk = key(pre)
                if pk not in seen:
                    seen.add(pk)
                    q.append((pre, [m] + fwd_tail))

        # 2) Reverse unreserved rook moves of `prev_col`
        for j, h in enumerate(HCORN):
            if (j >= 2) != prev_col: continue
            if res_rights & (1 << h): continue  # reserved rook cannot have moved!
            for rsq in (h, h ^ 1, h ^ 8):
                if b.piece_at(rsq) != c.Piece(c.ROOK, prev_col): continue
                for prev_r in (h, h ^ 1, h ^ 8):
                    if prev_r == rsq or b.piece_at(prev_r): continue
                    if rsq != h and prev_r != h: continue
                    pre = b.copy(stack=False)
                    pre.set_piece_at(prev_r, pre.remove_piece_at(rsq))
                    pre.turn = prev_col
                    if not pre.is_valid() or pre.is_check(): continue
                    m = c.Move(prev_r, rsq)
                    if not pre.is_legal(m): continue
                    chk = pre.copy(stack=False); chk.push(m)
                    if chk.castling_rights != res_rights: continue
                    pk = key(pre)
                    if pk not in seen:
                        seen.add(pk)
                        q.append((pre, [m] + fwd_tail))

        # 3) Reverse 1-square pawn unsteps (e.g. a7-a6, h7-h6, h6-h5, f2-f3 in w5c3/w5ucorner!)
        step_back = -8 if prev_col == c.WHITE else 8
        for psq in b.pieces(c.PAWN, prev_col):
            pr = psq // 8
            if (prev_col == c.WHITE and pr <= 1) or (prev_col == c.BLACK and pr >= 6): continue
            prev_p = psq + step_back
            if b.piece_at(prev_p): continue
            pre = b.copy(stack=False)
            pre.set_piece_at(prev_p, pre.remove_piece_at(psq))
            pre.turn = prev_col
            if not pre.is_valid() or pre.is_check(): continue
            m = c.Move(prev_p, psq)
            if not pre.is_legal(m): continue
            pk = key(pre)
            if pk not in seen:
                seen.add(pk)
                q.append((pre, [m] + fwd_tail))

    return False, (fen, src, tag, d, det, mv)

def main():
    t0 = time.time()
    lines = IN_FILE.read_text().splitlines()
    stats = Counter()
    certs = []
    misses = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for ok, res in ex.map(solve_one_line, lines):
            if ok:
                fen, tag, det, sl, mvs = res
                stats[('SOLVED', det)] += 1
                certs.append(res)
            else:
                fen, src, tag, d, det, mv = res
                stats[('MISS', src, det, d)] += 1
                misses.append(res)
    print(f"Finished 599 targets via backward-BFS-to-paired-s5 in {time.time()-t0:.2f}s!")
    print("Stats:", dict(sorted(stats.items())))
    print(f"TOTAL SOLVED: {len(certs)} / {len(lines)}, MISS: {len(misses)}")
    if misses:
        print("Sample misses:")
        for m in misses[:15]: print(" ", m)
    with OUT_CERT.open('w') as f:
        for fen, tag, det, sl, mvs in certs:
            f.write(f"{fen} | {tag} {det} | {sl} | {' '.join(mvs)}\n")

if __name__ == '__main__':
    main()
