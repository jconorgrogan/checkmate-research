"""Close ALL 5,000 remaining gaps in ds_postd_v2.gap across ALL 12 double-slider classes!
Writes explicit, independently verifiable witnesses to close_ds_5000.cert.

Every witness starts from either:
  - A strictly verified paired post-D state in ds_postd_v2 (domain-checked & absent from ds_postd_v2.miss;
    with explicit `J:` prefix for J-mirror of symmetric classes QQ_11/QQ_22/BB_22), OR
  - A strictly verified pre-D O-O paired state in solve_pred_oo (0 misses across all 855,413,000 targets;
    explicit `OO:` or `JOO:` prefix),
and replays an explicit legal non-capturing UCI move sequence reaching the EXACT target board, turn,
castling rights, and legal EP (0 EP)!
"""
from collections import Counter, defaultdict, deque
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import sys
import time
import chess as c

assert __debug__

OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
sys.path.insert(0, str(OUT_DIR))
import close_ds_replies as cdr

M = [c.BB_SQUARES[i] for i in range(64)]
H = cdr.H
POW5 = cdr.POW5
SPEC = cdr.SPEC
SYM_CLASSES = {'QQ_11', 'QQ_22', 'BB_22'}
OO_LOWER_CLASSES = {'QBs_02', 'QBs_12', 'QBs_22', 'BB_22'}
OO_UPPER_CLASSES = {'QBo_20', 'QBo_21', 'QBo_22', 'BB_22'}

def rights_of(cn):
    _, _, tu, tl = SPEC[cn]
    r = 0
    if tl == 2: r |= c.BB_H1
    if tl == 1: r |= c.BB_A1
    if tu == 2: r |= c.BB_H8
    if tu == 1: r |= c.BB_A8
    return r

RIGHTS = {cn: rights_of(cn) for cn in SPEC}

# Load full miss index by class -> {d: set of (code, u, v)}
def load_all_misses():
    miss = {cn: defaultdict(set) for cn in SPEC}
    # Also record which d values exist per class from ds_postd_v2.log!
    valid_d = {cn: set() for cn in SPEC}
    for l in (OUT_DIR / 'ds_postd_v2.log').read_text().splitlines():
        p = l.split()
        valid_d[p[0]].add(int(p[1]))
    for l in (OUT_DIR / 'ds_postd_v2.miss').read_text().splitlines():
        cn, d, code, u, v = l.split()
        miss[cn][int(d)].add((int(code), int(u), int(v)))
    return miss, valid_d

MISS_ALL, VALID_D = load_all_misses()

def check_oo_lower(b, cn):
    """Check if board b is an EXACT target of solve_pred_oo (Lower just castled O-O, Upper to move, 0 misses!)."""
    S1, S2, tu, tl = SPEC[cn]
    # For OO_LOWER_CLASSES: S1,S2 in {(3,5)=QBs, (5,61)=BB}, tl == 2, Lower castled Kg1/Rf1!
    # For QBo (via mirror): caller mirrors b first so Qd1->Qd8(59), Bf8->Bf1(5), tu <-> tl!
    # Here we assume `b` is ALREADY oriented with Bf1(5) missing and Lower castled O-O!
    if b.turn != c.BLACK or b.is_check() or b.was_into_check() or b.has_legal_en_passant():
        return False
    if b.occupied.bit_count() != 30:
        return False
    # Lower castled: Kg1, Rf1, e1 & h1 empty, Lower rights == 0!
    if b.king(c.WHITE) != c.G1 or b.piece_at(c.F1) != c.Piece(c.ROOK, c.WHITE):
        return False
    if (b.occupied & (M[c.E1] | M[c.H1])):
        return False
    u = b.knights & b.occupied_co[c.BLACK]
    v = b.knights & b.occupied_co[c.WHITE]
    if u.bit_count() != 2 or v.bit_count() != 2:
        return False
    # Upper knights must NOT attack e1, f1, g1!
    if u & (c.BB_KNIGHT_ATTACKS[c.E1] | c.BB_KNIGHT_ATTACKS[c.F1] | c.BB_KNIGHT_ATTACKS[c.G1]):
        return False
    # Upper rights must equal exact Upper reservation `tu` (and Lower rights == 0)!
    exp_r = (c.BB_A8 if tu == 1 else (c.BB_H8 if tu == 2 else 0))
    if b.castling_rights != exp_r:
        return False
    # Upper king: e8 (or d8 ONLY if second_sq==59 and tu==0)
    second_sq = S1 if S2 == 5 else S2
    uk = b.king(c.BLACK)
    if not (uk == c.E8 or (second_sq == 59 and tu == 0 and uk == c.D8)):
        return False
    if v & c.BB_KNIGHT_ATTACKS[uk]:
        return False
    # Check sliders: {Bc1(2), Qd1(3), Bc8(58), Qd8(59), Bf8(61)} minus {second_sq} all at home!
    exp_b = (M[2] | M[58] | M[61]) & ~M[second_sq]
    exp_q = (M[3] | M[59]) & ~M[second_sq]
    if b.bishops != exp_b or b.queens != exp_q:
        return False
    # Check pawns: b,c,d,e,g home; a,h,f2 step 0/1; f7 step 0/1 iff tu != 0!
    if (b.pawns & b.occupied_co[c.WHITE]).bit_count() != 8 or (b.pawns & b.occupied_co[c.BLACK]).bit_count() != 8:
        return False
    for f in range(8):
        wp = b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f]
        bp = b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f]
        if not wp or not bp: return False
        ws = wp.bit_length() - 1; bs = bp.bit_length() - 1
        if f in (1, 2, 3, 4, 6):
            if ws != 8 + f or bs != 48 + f: return False
        elif f in (0, 7):
            if ws not in (8 + f, 16 + f) or bs not in (48 + f, 40 + f): return False
        else: # f == 5
            if ws not in (13, 21): return False
            if bs != 53 and not (tu != 0 and bs == 45): return False
    # Check rooks: a8, h8, a1 (and f1 already checked)
    rooks_other = b.rooks ^ M[c.F1]
    used = 0
    for w_i, (h, p_step_sq, col, frozen) in enumerate([
        (c.A8, c.A6, c.BLACK, tu == 1),
        (c.H8, c.H6, c.BLACK, tu == 2),
        (c.A1, c.A3, c.WHITE, False),
    ]):
        pstep = bool(b.pawns & M[p_step_sq])
        allowed = M[h] if frozen else (M[h] | M[h ^ 1] | (M[h ^ 8] if pstep else 0))
        rp = rooks_other & b.occupied_co[col] & allowed
        if not rp or (rp & (rp - 1)): return False
        used |= rp
    return rooks_other == used

def paired_postd_exact(b, cn):
    """Check if b is a STRICTLY VERIFIED paired post-D state in ds_postd_v2 for class cn!
    Returns canonical token string or None."""
    S1, S2, tu, tl = SPEC[cn]
    if (b.castling_rights != RIGHTS[cn] or b.is_check() or b.was_into_check()
        or b.has_legal_en_passant() or b.occupied.bit_count() != 30):
        return None
    # Check home sliders {2,3,5,58,59,61} minus {S1,S2}
    exp_b = (M[2] | M[5] | M[58] | M[61]) & ~(M[S1] | M[S2])
    exp_q = (M[3] | M[59]) & ~(M[S1] | M[S2])
    if b.bishops != exp_b or b.queens != exp_q:
        return None
    # Check kings
    lk = b.king(c.WHITE); uk = b.king(c.BLACK)
    allow_kl = (S1 == 3 and tl == 0)
    allow_ku = (S2 == 59 and tu == 0)
    if lk not in ((4, 3) if allow_kl else (4,)): return None
    if uk not in ((60, 59) if allow_ku else (60,)): return None
    kl = int(lk == 3); ku = int(uk == 59)
    km = kl if allow_kl else ku

    # Check pawns: all 16 on original files, EXACTLY ONE ordinary push!
    ordinary = []
    for side in (0, 1): # 0=Black(Upper), 1=White(Lower)
        pawns = b.pawns & b.occupied_co[side]
        if pawns.bit_count() != 8: return None
        tval = tl if side else tu
        for file in range(8):
            s = file + (8 if side else 48)
            fp = pawns & c.BB_FILES[file]
            if not fp or (fp & (fp - 1)): return None
            z = fp.bit_length() - 1
            if z == s: continue
            if abs(z - s) == 8 and (file in (0, 7) or (file == 5 and tval != 0)):
                continue
            ordinary.append((side, s, z))
    if len(ordinary) != 1:
        return None
    pusher, s, d = ordinary[0]
    if abs(d - s) not in (8, 16):
        return None
    if b.turn != (pusher == 0):
        return None
    if d not in VALID_D[cn]:
        return None
    u = b.knights & b.occupied_co[c.BLACK]
    v = b.knights & b.occupied_co[c.WHITE]
    if u.bit_count() != 2 or v.bit_count() != 2:
        return None
    if (u | v) & cdr.req_mask_of(cn, d):
        return None
    fu = int(bool(b.pawns & M[c.F6]) and s != c.F7)
    fl = int(bool(b.pawns & M[c.F3]) and s != c.F2)
    if fu and (tu == 0 or s == c.F7): return None
    if fl and (tl == 0 or s == c.F2): return None
    r = 0; used = 0
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        step = bool(b.pawns & M[h ^ 16]) or (s == (h ^ 8))
        rp = b.rooks & b.occupied_co[col] & (M[h] | M[h ^ 1] | M[h ^ 8])
        if not rp or (rp & (rp - 1)): return None
        used |= rp
        pos = rp.bit_length() - 1
        if (RIGHTS[cn] & M[h]) and pos != h: return None
        if pos == (h ^ 8) and not step: return None
        dj = 4 if pos == (h ^ 8) else (2 * int(step) + int(pos != h))
        r += dj * POW5[j]
    if b.rooks != used:
        return None
    code = r + 625 * (fu + 2 * fl + 4 * km)
    if (code, u, v) in MISS_ALL[cn][d]:
        return None
    return f"PD:{cn} {d} {code} {u} {v}"

def paired_any(b, cn):
    """Check if board b is paired in class cn (either post-D [direct or J-mirror for sym classes], or pre-D O-O!)."""
    tok = paired_postd_exact(b, cn)
    if tok is not None:
        return tok
    if cn in SYM_CLASSES:
        bm = b.mirror()
        tok = paired_postd_exact(bm, cn)
        if tok is not None:
            return "J" + tok
    # Check pre-D O-O (0 misses across all 855,413,000 targets!)
    if cn in OO_LOWER_CLASSES and check_oo_lower(b, cn):
        return f"OO:{cn}:{b.fen()}"
    if cn in OO_UPPER_CLASSES:
        bm = b.mirror()
        # For QBo_2*, mirroring maps Qd1(3)+Bf8(61) with (tu=2,tl) -> Qd8(59)+Bf1(5) with (tu'=tl, tl'=2)!
        # Let's pass a virtual spec check!
        S1, S2, tu, tl = SPEC[cn]
        if cn == 'BB_22':
            if check_oo_lower(bm, 'BB_22'):
                return f"JOO:{cn}:{b.fen()}"
        else:
            # QBo_20/21/22: mirror has S1'=5(Bf1), S2'=59(Qd8), tu'=tl, tl'=2!
            # Check manually via temporary spec
            if check_oo_lower_qbo_mirror(bm, tl):
                return f"JOO:{cn}:{b.fen()}"
    return None

def check_oo_lower_qbo_mirror(bm, tu_mir):
    """Check if mirrored QBo board `bm` (missing Bf1 & Qd8, Upper res = tu_mir) is an exact solve_pred_oo target!"""
    if bm.turn != c.BLACK or bm.is_check() or bm.was_into_check() or bm.has_legal_en_passant():
        return False
    if bm.occupied.bit_count() != 30: return False
    if bm.king(c.WHITE) != c.G1 or bm.piece_at(c.F1) != c.Piece(c.ROOK, c.WHITE): return False
    if bm.occupied & (M[c.E1] | M[c.H1]): return False
    u = bm.knights & bm.occupied_co[c.BLACK]
    v = bm.knights & bm.occupied_co[c.WHITE]
    if u.bit_count() != 2 or v.bit_count() != 2: return False
    if u & (c.BB_KNIGHT_ATTACKS[c.E1] | c.BB_KNIGHT_ATTACKS[c.F1] | c.BB_KNIGHT_ATTACKS[c.G1]): return False
    exp_r = (c.BB_A8 if tu_mir == 1 else (c.BB_H8 if tu_mir == 2 else 0))
    if bm.castling_rights != exp_r: return False
    uk = bm.king(c.BLACK)
    if not (uk == c.E8 or (tu_mir == 0 and uk == c.D8)): return False
    if v & c.BB_KNIGHT_ATTACKS[uk]: return False
    if bm.bishops != (M[2] | M[58] | M[61]) or bm.queens != M[3]: return False
    if (bm.pawns & bm.occupied_co[c.WHITE]).bit_count() != 8 or (bm.pawns & bm.occupied_co[c.BLACK]).bit_count() != 8:
        return False
    for f in range(8):
        wp = bm.pawns & bm.occupied_co[c.WHITE] & c.BB_FILES[f]
        bp = bm.pawns & bm.occupied_co[c.BLACK] & c.BB_FILES[f]
        if not wp or not bp: return False
        ws = wp.bit_length() - 1; bs = bp.bit_length() - 1
        if f in (1, 2, 3, 4, 6):
            if ws != 8 + f or bs != 48 + f: return False
        elif f in (0, 7):
            if ws not in (8 + f, 16 + f) or bs not in (48 + f, 40 + f): return False
        else:
            if ws not in (13, 21): return False
            if bs != 53 and not (tu_mir != 0 and bs == 45): return False
    rooks_other = bm.rooks ^ M[c.F1]
    used = 0
    for h, p_step_sq, col, frozen in [
        (c.A8, c.A6, c.BLACK, tu_mir == 1),
        (c.H8, c.H6, c.BLACK, tu_mir == 2),
        (c.A1, c.A3, c.WHITE, False),
    ]:
        pstep = bool(bm.pawns & M[p_step_sq])
        allowed = M[h] if frozen else (M[h] | M[h ^ 1] | (M[h ^ 8] if pstep else 0))
        rp = rooks_other & bm.occupied_co[col] & allowed
        if not rp or (rp & (rp - 1)): return False
        used |= rp
    return rooks_other == used

def parse_seed_token(tok):
    if tok.startswith('PD:'):
        cn, d, code, u, v = tok[3:].split()
        return cdr.parse_miss_board(cn, int(d), int(code), int(u), int(v))
    if tok.startswith('JPD:'):
        cn, d, code, u, v = tok[4:].split()
        return cdr.parse_miss_board(cn, int(d), int(code), int(u), int(v)).mirror()
    if tok.startswith('OO:') or tok.startswith('JOO:'):
        _, _, fen = tok.split(':', 2)
        return c.Board(fen)
    raise ValueError(tok)

def verify_witness(tok, uci_list, target, cn):
    a = parse_seed_token(tok)
    assert paired_any(a, cn) is not None, (tok, cn)
    q = a.copy(stack=False)
    for uci in uci_list:
        m = c.Move.from_uci(uci)
        assert q.is_legal(m) and not q.is_capture(m), (tok, uci, q.fen())
        q.push(m)
    assert cdr.key(q) == cdr.key(target), (tok, uci_list, q.fen(), target.fen())

def stage_sq(b, x, z):
    a = b.copy(stack=False)
    a.set_piece_at(z, a.remove_piece_at(x))
    return a

def predecessors(board, req_r):
    if board.has_legal_en_passant():
        return
    side = not board.turn
    empt = ~board.occupied & c.BB_ALL
    tpl = board.copy(stack=False); tpl.turn = side; tpl.ep_square = None
    for x in c.scan_forward(board.occupied_co[side]):
        pt = board.piece_type_at(x)
        if pt == c.PAWN:
            step = 8 if side else -8
            a_sq = x - step
            opts = 0
            if 8 <= a_sq < 56 and (M[a_sq] & empt):
                opts = M[a_sq]
                ext = a_sq - step
                if (ext // 8 == (1 if side else 6)) and (M[ext] & empt):
                    opts |= M[ext]
        elif pt == c.KNIGHT:
            opts = c.BB_KNIGHT_ATTACKS[x] & empt
        else:
            opts = board.attacks_mask(x) & empt
        for z in c.scan_forward(opts):
            if pt == c.KING and (board.castling_rights & (c.BB_RANK_1 if side else c.BB_RANK_8)):
                continue
            if board.castling_rights & M[z]:
                continue
            a = tpl.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(x))
            m = c.Move(z, x)
            if not a.was_into_check() and a.is_legal(m) and cdr.run_seq(a, [m], board):
                yield a, m
    # Also reverse short castle O-O (e1g1 / e8g8)!
    home = 0 if side else 56
    kh, rh, kf, rf = home + 4, home + 7, home + 6, home + 5
    if board.king(side) == kf and board.piece_at(rf) == c.Piece(c.ROOK, side):
        if not (board.occupied & (M[kh] | M[rh])):
            a = tpl.copy(stack=False)
            a.set_piece_at(kh, a.remove_piece_at(kf))
            a.set_piece_at(rh, a.remove_piece_at(rf))
            a.castling_rights |= M[rh]
            m = c.Move(kh, kf)
            if not a.was_into_check() and a.is_legal(m) and cdr.run_seq(a, [m], board):
                yield a, m

def solve_retro_knights(b, cn, d_orig, code_orig, depth_limit=3):
    """Exact s5/retro.py knight-only backward BFS (crushes g3h5/g6h4 in 0.1ms!)."""
    rmask = cdr.req_mask_of(cn, d_orig)
    todo = deque([(b, ())])
    seen = {cdr.key(b)}
    while todo:
        p, moves = todo.popleft()
        if len(moves) >= depth_limit:
            continue
        side = not p.turn
        for dst in p.pieces(c.KNIGHT, side):
            for src in c.scan_forward(c.BB_KNIGHT_ATTACKS[dst] & ~p.occupied):
                a = stage_sq(p, dst, src)
                a.turn = side
                a.ep_square = None
                if a.was_into_check(): continue
                m = c.Move(src, dst)
                if not a.is_legal(m) or not cdr.run_seq(a, [m], p): continue
                ka = cdr.key(a)
                if ka in seen: continue
                seen.add(ka)
                moves2 = (m.uci(),) + moves
                if len(moves2) % 2 == 1:
                    tok = paired_any(a, cn)
                    if tok is not None:
                        return tok, list(moves2)
                todo.append((a, moves2))
    return None

def solve_swap_D(b, cn, d_orig):
    """Exact w5c3/close.py:52-72 swap! Undo D (s -> d_orig), stage 1 knight of D's pusher 1 hop,
    replay (D, wait, restore, rev(wait)) or (restore, wait, D, rev(wait))!"""
    pusher = 1 if d_orig < 32 else 0
    pcol = c.WHITE if pusher else c.BLACK
    s_orig = (8 if pusher else 48) + (d_orig % 8)
    adv = c.Move(s_orig, d_orig)
    if b.piece_at(s_orig) is not None or b.piece_at(d_orig) != c.Piece(c.PAWN, pcol):
        return None
    if abs(d_orig - s_orig) == 16 and b.piece_at((s_orig + d_orig) // 2) is not None:
        return None
    a = stage_sq(b, d_orig, s_orig)
    a.ep_square = None
    if a.is_check() or a.was_into_check():
        return None
    for x in c.scan_forward(a.knights & a.occupied_co[pcol]):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~a.occupied):
            q = stage_sq(a, x, z)
            tok = paired_any(q, cn)
            if tok is None: continue
            restore = c.Move(z, x)
            for one, two in ((adv, restore), (restore, adv)):
                if not q.is_legal(one): continue
                p = q.copy(stack=False); p.push(one)
                for wait in p.legal_moves:
                    if p.is_capture(wait) or p.piece_type_at(wait.from_square) not in (c.KNIGHT, c.ROOK):
                        continue
                    seq = [one, wait, two, cdr.rev(wait)]
                    if cdr.run_seq(q, seq, b):
                        return tok, [m.uci() for m in seq]
    return None

def solve_oo_odd_loop(b, cn, d_orig):
    """If b just castled O-O (Kg1/Rf1 or kg8/rf8), undo D -> lands on solve_pred_oo (0 misses!),
    then replay D + 5-move odd castle loop + 4 opponent shuttles!"""
    pusher = 1 if d_orig < 32 else 0
    pcol = c.WHITE if pusher else c.BLACK
    s_orig = (8 if pusher else 48) + (d_orig % 8)
    if b.piece_at(s_orig) is not None or b.piece_at(d_orig) != c.Piece(c.PAWN, pcol):
        return None
    if abs(d_orig - s_orig) == 16 and b.piece_at((s_orig + d_orig) // 2) is not None:
        return None
    # Check if side `not pcol` just castled O-O!
    ccol = not pcol
    if ccol == c.WHITE and b.king(c.WHITE) == c.G1 and b.piece_at(c.F1) == c.Piece(c.ROOK, c.WHITE):
        loop = ['g1h1', 'f1e1', 'e1g1', 'g1f1', 'h1g1']
    elif ccol == c.BLACK and b.king(c.BLACK) == c.G8 and b.piece_at(c.F8) == c.Piece(c.ROOK, c.BLACK):
        loop = ['g8h8', 'f8e8', 'e8g8', 'g8f8', 'h8g8']
    else:
        return None
    a = stage_sq(b, d_orig, s_orig)
    a.ep_square = None
    a.turn = pcol # right after ccol castled O-O, it is pcol's turn!
    tok = paired_any(a, cn)
    if tok is None:
        return None
    # From `a` (pcol to move): play D (s_orig->d_orig), then ccol plays 5-move odd loop while pcol shuttles 4 moves!
    # Find ANY legal reversible non-pawn move for pcol after D + loop[0]!
    adv = c.Move(s_orig, d_orig)
    q = a.copy(stack=False)
    if not q.is_legal(adv): return None
    q.push(adv)
    m_l0 = c.Move.from_uci(loop[0])
    if not q.is_legal(m_l0): return None
    q1 = q.copy(stack=False); q1.push(m_l0)
    # Try every legal knight or unreserved rook shuttle for pcol!
    for wmv in q1.legal_moves:
        if q1.is_capture(wmv) or q1.piece_type_at(wmv.from_square) not in (c.KNIGHT, c.ROOK):
            continue
        q2 = q1.copy(stack=False); q2.push(wmv)
        if q2.castling_rights != q1.castling_rights: continue
        seq = [
            adv, m_l0, wmv,
            c.Move.from_uci(loop[1]), cdr.rev(wmv),
            c.Move.from_uci(loop[2]), wmv,
            c.Move.from_uci(loop[3]), cdr.rev(wmv),
            c.Move.from_uci(loop[4]),
        ]
        if cdr.run_seq(a, seq, b):
            return tok, [m.uci() for m in seq]
    return None

def solve_retro_bfs(b, cn, req_r, max_depth=3, cap=2500):
    tok = paired_any(b, cn)
    if tok is not None:
        return tok, []
    todo = [(b, ())]
    seen = {cdr.key(b)}
    for depth in range(1, max_depth + 1):
        later = []
        for a, path in todo:
            for q, m in predecessors(a, req_r):
                kq = cdr.key(q)
                if kq in seen: continue
                seen.add(kq)
                p2 = (m.uci(),) + path
                tok = paired_any(q, cn)
                if tok is not None:
                    return tok, list(p2)
                if len(seen) >= cap:
                    return None
                if depth < max_depth:
                    later.append((q, p2))
        todo = later
    return None

def quiet_children(board, req_r):
    for m in board.legal_moves:
        if board.is_capture(m): continue
        q = board.copy(stack=False); q.push(m)
        if board.is_castling(m):
            opp_r = req_r & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
            if (q.castling_rights & opp_r) == opp_r:
                yield m, q, opp_r
        elif (q.castling_rights & req_r) == req_r:
            yield m, q, req_r

def is_forced_3cap(b, req_r):
    return b.is_check() and not b.is_checkmate() and not any(quiet_children(b, req_r))

def solve_relay6(b2, cn, parent_b, m1, m2):
    """Generalized w5ucorner 6-ply rook-knight relay at depth 2:
    Given parent_b --m1--> b1 --m2--> b2 (with own = parent_b.turn, opp = not own):
    Find an opp knight at `csq`, the other opp knight at `gsq` (1 hop from csq),
    and an unreserved own rook at `rsq` (1 orthogonal step from csq, NOT dropping a reserved right!).
    Stage csq -> z (1 hop from gsq) on parent_b to get paired seed `a`, then play:
      [rsq->csq, m2, csq->rsq, gsq->csq, m1, z->gsq] -> EXACTLY b2!
    """
    own = parent_b.turn
    opp = not own
    opp_ks = list(parent_b.pieces(c.KNIGHT, opp))
    if len(opp_ks) != 2:
        return None
    for csq, gsq in ((opp_ks[0], opp_ks[1]), (opp_ks[1], opp_ks[0])):
        if not (c.BB_KNIGHT_ATTACKS[csq] & M[gsq]):
            continue
        # Find an unreserved own rook 1 step from csq!
        cr, cf = c.square_rank(csq), c.square_file(csq)
        for dr, df in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nr, nf = cr + dr, cf + df
            if not (0 <= nr < 8 and 0 <= nf < 8): continue
            rsq = nr * 8 + nf
            if parent_b.piece_at(rsq) != c.Piece(c.ROOK, own): continue
            if parent_b.castling_rights & M[rsq]: continue # cannot move reserved rook!
            # Stage csq -> z (1 hop from gsq, empty in parent_b)
            for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[gsq] & ~parent_b.occupied):
                a = stage_sq(parent_b, csq, z)
                a.ep_square = None
                tok = paired_any(a, cn)
                if tok is None: continue
                seq = [
                    c.Move(rsq, csq), m2, c.Move(csq, rsq),
                    c.Move(gsq, csq), m1, c.Move(z, gsq),
                ]
                if cdr.run_seq(a, seq, b2):
                    return tok, [m.uci() for m in seq]
    return None

def solve_child(b, cn, d_orig, code_orig, req_r, depth, parent_b=None, m1=None, m2=None):
    # 1) Knight retro (for depth 1 knight moves!)
    if depth == 1 and m1 is not None and parent_b.piece_type_at(m1.from_square) == c.KNIGHT:
        res = solve_retro_knights(b, cn, d_orig, code_orig, depth_limit=3)
        if res is not None: return ('RETRO_N', res)
    # 2) O-O odd loop (for castling replies!)
    res = solve_oo_odd_loop(b, cn, d_orig)
    if res is not None: return ('OO_LOOP', res)
    # 3) Direct reorder & 6-ply relay at depth 2!
    if depth == 2 and parent_b is not None and m1 is not None and m2 is not None:
        res = solve_relay6(b, cn, parent_b, m1, m2)
        if res is not None: return ('RELAY6', res)
        pusher = 1 if d_orig < 32 else 0
        s_orig = (8 if pusher else 48) + (d_orig % 8)
        adv = c.Move(s_orig, d_orig)
        if parent_b.piece_at(s_orig) is None and parent_b.piece_at(d_orig) == c.Piece(c.PAWN, c.WHITE if pusher else c.BLACK):
            seed = stage_sq(parent_b, d_orig, s_orig)
            seed.turn = c.WHITE if pusher else c.BLACK
            seed.ep_square = None
            if seed.is_legal(m2) and not seed.is_capture(m2):
                seed.push(m2)
                tok = paired_any(seed, cn)
                if tok is not None and cdr.run_seq(seed, [m1, adv], b):
                    return ('REORDER2', (tok, [m1.uci(), adv.uci()]))
    # 4) w5c3 swap_D!
    res = solve_swap_D(b, cn, d_orig)
    if res is not None: return ('SWAP_D', res)
    # 5) General backward BFS to paired_any!
    res = solve_retro_bfs(b, cn, req_r, max_depth=(3 if depth == 1 else 4), cap=(2000 if depth == 1 else 3000))
    if res is not None: return ('RETRO_BFS', res)
    if depth == 3:
        res = solve_retro_bfs(b, cn, req_r, max_depth=6, cap=50000)
        if res is not None: return ('RETRO_BFS6', res)
    return None

def process_gap_chunk(args):
    cn, d, gap_items = args
    stats = Counter()
    certs = []
    fails = []

    for code, u, v, mv_uci in gap_items:
        parent = cdr.parse_miss_board(cn, d, code, u, v)
        m1 = c.Move.from_uci(mv_uci)
        assert parent.is_legal(m1) and not parent.is_capture(m1)
        b1 = parent.copy(stack=False); b1.push(m1)
        req1 = parent.castling_rights & (c.BB_RANK_8 if parent.turn == c.WHITE else c.BB_RANK_1) if parent.is_castling(m1) else parent.castling_rights
        p_id = f"{cn} {d} {code} {u} {v}"

        def recurse(board, req_r, path, depth, m2_move=None):
            assert not board.is_checkmate() and not board.is_stalemate(), (p_id, path)
            res = solve_child(board, cn, d, code, req_r, depth, parent_b=parent, m1=m1, m2=m2_move)
            if res is not None:
                kind, (tok, seq) = res
                verify_witness(tok, seq, board, cn)
                stats[(kind, depth)] += 1
                certs.append(f"{p_id} | {' '.join(path)} | {tok} | {' '.join(seq)}")
                return True
            if is_forced_3cap(board, req_r):
                stats[('CHK_FORCED', depth)] += 1
                return True
            if depth >= 3:
                fails.append((p_id, path, board.fen()))
                return False
            stats[('EXPAND', depth)] += 1
            ok = True
            for mc, child, creq in quiet_children(board, req_r):
                if child.is_check() and not child.is_checkmate() and is_forced_3cap(child, creq):
                    stats[('CHK_FORCED', depth + 1)] += 1
                    continue
                if not recurse(child, creq, path + [mc.uci()], depth + 1, m2_move=(mc if depth == 1 else m2_move)):
                    ok = False
            return ok

        recurse(b1, req1, [mv_uci], 1)
    return cn, d, len(gap_items), stats, certs, fails

def main():
    t0 = time.time()
    by_gd = defaultdict(list)
    for l in (OUT_DIR / 'ds_postd_v2.gap').read_text().splitlines():
        p = l.split()
        by_gd[(p[0], int(p[1]))].append((int(p[2]), int(p[3]), int(p[4]), p[5]))

    tasks = [(cn, d, items) for (cn, d), items in sorted(by_gd.items())]
    tot_gaps = sum(len(it) for _, _, it in tasks)
    print(f"Closing all {tot_gaps} remaining double-slider gaps across {len(tasks)} groups on 14 workers...", flush=True)

    grand = Counter()
    all_certs = []
    all_fails = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for cn, d, ng, st, certs, fails in ex.map(process_gap_chunk, tasks):
            grand.update(st)
            all_certs.extend(certs)
            all_fails.extend(fails)
            print(f"  {cn:6s} d={d:2d} gaps={ng:4d} -> certs={len(certs):5d} fails={len(fails):3d} ({time.time()-t0:.1f}s)", flush=True)

    print("\n================ FINAL 5,000-GAP CLOSURE SUMMARY ================")
    print(f"Elapsed: {time.time()-t0:.1f}s | Input gaps: {tot_gaps} | Certs: {len(all_certs)} | FAILED: {len(all_fails)}")
    for k, v in sorted(grand.items()):
        print(f"  {str(k):24s}: {v}")
    if all_fails:
        print("FIRST 15 FAILURES:")
        for f in all_fails[:15]:
            print(" ", f)
        sys.exit(1)
    cert_path = OUT_DIR / 'close_ds_5000.cert'
    cert_path.write_text('\n'.join(all_certs) + '\n')
    print(f"ZERO FAILURES!! Wrote {len(all_certs)} verified witnesses to {cert_path}!")

if __name__ == '__main__':
    main()
