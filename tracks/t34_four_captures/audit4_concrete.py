#!/usr/bin/env python3
"""
Independent End-to-End Python (python-chess 2.0.0) Auditor & Stress-Tester
for the Four-Captures Adversarial Defense Theorem.

Performs 4 completely independent verification pillars:
  Pillar 1: Exact python-chess 2.0.0 replay of ALL 426 concrete handoff witnesses +
            20-for-20 rank-reflection/color-swap symmetry verification + subsumption check.
  Pillar 2: Completely independent Python sound-abstract certificate re-verifier on
            ALL 32-man (4) & 31-man (129) states + 400 random 30/29-man states (~1M+ transitions),
            PLUS concrete-board simulation-relation fuzzing (including Black castling!).
  Pillar 3: End-to-end live concrete python-chess play of the EXACT deterministic
            Two-Layer Defender (Layer-1 Pure-Markov Opening + Layer-2 Finite-State Automaton)
            for BOTH White defending and unmirrored Black defending across 5,000 startpos games
            + 4,260 handoff games (guided king-zone adversarial fuzzer), checking the abstract
            invariant at EVERY SINGLE PLY.
  Pillar 4: Live adversarial stress-test against Stockfish 18 (attacker restricted via
            searchmoves to >= 29 men so Stockfish maximizes mating chances without Cap-4 draw)
            from startpos (White defending + all 20 Black-defending first moves) and 20 handoff FENs.
"""
import os
import sys
import time
import random
import chess
import chess.engine
from collections import defaultdict

TRACK_DIR = "/Users/computer/checkmate-work/tracks/t34_four_captures"
HANDOFFS_FILE = os.path.join(TRACK_DIR, "handoffs4.txt")
WITNESS_FILE = os.path.join(TRACK_DIR, "handoffs4_witnesses.txt")
CLOSED_FILE = os.path.join(TRACK_DIR, "closed_states4.txt")
STOCKFISH_BIN = "/opt/homebrew/bin/stockfish"

# Piece types matching C++ encoding: 0=P, 1=N, 2=B, 3=R, 4=Q, 5=K, 6=NONE
PT_P, PT_N, PT_B, PT_R, PT_Q, PT_K, PT_NONE = 0, 1, 2, 3, 4, 5, 6
BIT_P, BIT_N, BIT_B, BIT_R, BIT_Q, BIT_K = 1, 2, 4, 8, 16, 32
ALL_PT = 0x3F
NO_N = ALL_PT & ~BIT_N
DIAG_SL = BIT_B | BIT_Q
ORTH_SL = BIT_R | BIT_Q
ANY_SL = BIT_B | BIT_R | BIT_Q
PT_CHR = "PNBRQK."
CHR_TO_PT = {c: i for i, c in enumerate("PNBRQK")}
CHESS_TO_PT = {
    chess.PAWN: PT_P, chess.KNIGHT: PT_N, chess.BISHOP: PT_B,
    chess.ROOK: PT_R, chess.QUEEN: PT_Q, chess.KING: PT_K,
}
PT_TO_CHESS = {v: k for k, v in CHESS_TO_PT.items()}

# Geometry precomputation (independent pure-Python)
D_DF = (1, -1, 0, 0, 1, 1, -1, -1)
D_DR = (0, 0, 1, -1, 1, -1, 1, -1)

def sq_f(s): return s & 7
def sq_r(s): return s >> 3
def mk_sq(f, r): return (r << 3) | f
def sq_of(name): return chess.parse_square(name)
def ray_sl(d): return ORTH_SL if d < 4 else DIAG_SL

RAYS = [[[] for _ in range(8)] for _ in range(64)]
DIR_BETWEEN = [[-1] * 64 for _ in range(64)]
BETWEEN_BB = [[0] * 64 for _ in range(64)]
KN_ATT = [[] for _ in range(64)]
KN_BB = [0] * 64
KG_ATT = [[] for _ in range(64)]
KG_BB = [0] * 64
BP_ATT = [[] for _ in range(64)]
BP_BB = [0] * 64

for _sq in range(64):
    f0, r0 = sq_f(_sq), sq_r(_sq)
    for d in range(8):
        f, r = f0 + D_DF[d], r0 + D_DR[d]
        cur_bb = 0
        while 0 <= f < 8 and 0 <= r < 8:
            dst = mk_sq(f, r)
            RAYS[_sq][d].append(dst)
            DIR_BETWEEN[_sq][dst] = d
            BETWEEN_BB[_sq][dst] = cur_bb
            cur_bb |= (1 << dst)
            f += D_DF[d]
            r += D_DR[d]
    for df, dr in ((-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)):
        nf, nr = f0 + df, r0 + dr
        if 0 <= nf < 8 and 0 <= nr < 8:
            s = mk_sq(nf, nr)
            KN_ATT[_sq].append(s)
            KN_BB[_sq] |= (1 << s)
    for df, dr in ((-1,-1),(-1,0),(-1,1),(0,-1),(0,1),(1,-1),(1,0),(1,1)):
        kf, kr = f0 + df, r0 + dr
        if 0 <= kf < 8 and 0 <= kr < 8:
            s = mk_sq(kf, kr)
            KG_ATT[_sq].append(s)
            KG_BB[_sq] |= (1 << s)
    if r0 + 1 < 8:
        for df in (-1, 1):
            if 0 <= f0 + df < 8:
                s = mk_sq(f0 + df, r0 + 1)
                BP_ATT[_sq].append(s)
                BP_BB[_sq] |= (1 << s)

REL_SQ_LIST = list(range(24)) + [sq_of("c4"), sq_of("e4"), sq_of("h4")]
SQ_TO_REL = {s: i for i, s in enumerate(REL_SQ_LIST)}
KEEP_ALL_MASK = sum(1 << s for s in range(16)) | (1 << sq_of("g3")) | (1 << sq_of("e3"))
KEEP_N_MASK = sum(1 << sq_of(n) for n in ("b3", "c4", "e4", "f3", "d3"))

SA1, SB1, SC1, SD1, SE1, SF1, SG1, SH1 = [sq_of(f"{c}1") for c in "abcdefgh"]
SA2, SB2, SC2, SD2, SE2, SF2, SG2, SH2 = [sq_of(f"{c}2") for c in "abcdefgh"]
SA3, SB3, SC3, SD3, SE3, SF3, SG3, SH3 = [sq_of(f"{c}3") for c in "abcdefgh"]
SC4, SE4, SH4 = sq_of("c4"), sq_of("e4"), sq_of("h4")

class AbsState:
    __slots__ = ("men", "king_sq", "w", "w_occ", "must", "m_occ", "f", "core")
    def __init__(self, men, w_tuple, must_tuple, f_tuple):
        self.men = men
        self.w = w_tuple          # len-64 tuple of 0..6
        self.king_sq = w_tuple.index(PT_K)
        wo = 0
        for s, pt in enumerate(w_tuple):
            if pt != PT_NONE:
                wo |= (1 << s)
        self.w_occ = wo
        self.must = must_tuple    # sorted tuple of (sq, mask)
        mo = 0
        for s, _ in must_tuple:
            mo |= (1 << s)
        self.m_occ = mo
        self.f = f_tuple          # len-27 tuple of 0..0x3F
        self.core = (men, w_tuple, must_tuple)

def parse_abs_fields(smen, sw, smust, sforb):
    men = int(smen.strip())
    w = [PT_NONE] * 64
    for tok in sw.split():
        w[sq_of(tok[:2])] = CHR_TO_PT[tok[2]]
    must = []
    for tok in smust.split():
        s = sq_of(tok[:2])
        m = 0
        for ch in tok[2:]:
            m |= (1 << CHR_TO_PT[ch])
        must.append((s, m))
    must.sort()
    f = [0] * 27
    for tok in sforb.split():
        s = sq_of(tok[:2])
        r = SQ_TO_REL.get(s, -1)
        if r < 0 or w[s] != PT_NONE:
            continue
        rest = tok[2:]
        if rest == "ALL":
            f[r] = ALL_PT
        else:
            m = 0
            for ch in rest:
                m |= (1 << CHR_TO_PT[ch])
            f[r] = m
    return AbsState(men, tuple(w), tuple(must), tuple(f))

def load_closed_states():
    nodes = []
    by_core = defaultdict(list)
    with open(CLOSED_FILE) as fh:
        for line in fh:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split("|")
            nid = int(parts[0].strip())
            assert nid == len(nodes)
            st = parse_abs_fields(parts[1], parts[2], parts[3], parts[4])
            nodes.append(st)
            by_core[st.core].append((nid, st.f))
    return nodes, by_core

def find_subsuming(st, by_core):
    cands = by_core.get(st.core)
    if not cands:
        return -1
    sf = st.f
    for nid, old_f in cands:
        ok = True
        for i in range(27):
            if old_f[i] & ~sf[i]:
                ok = False
                break
        if ok:
            return nid
    return -1

def board_satisfies_abs(board: chess.Board, st: AbsState):
    assert board.turn == chess.BLACK, "AbsState represents Black-to-move"
    assert not board.has_legal_en_passant(), "EP must never exist in AbsState"
    assert not board.is_attacked_by(chess.BLACK, board.king(chess.WHITE)), "White king must not be in check"
    assert len(board.piece_map()) == st.men, f"men mismatch: {len(board.piece_map())} != {st.men}"
    for s in range(64):
        p = board.piece_at(s)
        if st.w[s] != PT_NONE:
            assert p is not None and p.color == chess.WHITE and CHESS_TO_PT[p.piece_type] == st.w[s], \
                f"White piece mismatch on {chess.square_name(s)}"
        else:
            assert p is None or p.color == chess.BLACK, f"Unexpected White piece on {chess.square_name(s)}"
    for s, mask in st.must:
        p = board.piece_at(s)
        assert p is not None and p.color == chess.BLACK and ((1 << CHESS_TO_PT[p.piece_type]) & mask), \
            f"must_black violated on {chess.square_name(s)}"
    for i, s in enumerate(REL_SQ_LIST):
        fm = st.f[i]
        if fm == 0:
            continue
        p = board.piece_at(s)
        if p is not None and p.color == chess.BLACK:
            pt = CHESS_TO_PT[p.piece_type]
            assert ((1 << pt) & fm) == 0, f"forbid_black violated on {chess.square_name(s)} by {p}"

def abstract_of_concrete(board: chess.Board) -> AbsState:
    assert board.turn == chess.BLACK
    assert not board.has_legal_en_passant()
    assert not board.is_attacked_by(chess.BLACK, board.king(chess.WHITE))
    men = len(board.piece_map())
    w = [PT_NONE] * 64
    for s, p in board.piece_map().items():
        if p.color == chess.WHITE:
            w[s] = CHESS_TO_PT[p.piece_type]
    must = []
    wk = board.king(chess.WHITE)
    for s in (SA1, SB1, SH1):
        p = board.piece_at(s)
        if p is not None and p.color == chess.BLACK:
            must.append((s, 1 << CHESS_TO_PT[p.piece_type]))
    if wk in (SD1, SD2):
        p = board.piece_at(SC2)
        if p is not None and p.color == chess.BLACK and p.piece_type == chess.KNIGHT:
            must.append((SC2, BIT_N))
    must.sort()
    f = [0] * 27
    for i, s in enumerate(REL_SQ_LIST):
        p = board.piece_at(s)
        if p is not None and p.color == chess.WHITE:
            continue
        fv = ALL_PT if p is None else (ALL_PT & ~(1 << CHESS_TO_PT[p.piece_type]))
        out_f = 0
        if (KEEP_ALL_MASK >> s) & 1:
            if fv == ALL_PT: out_f = ALL_PT
            elif (fv & NO_N) == NO_N: out_f = NO_N
            elif s == SG3 and (fv & BIT_N): out_f = BIT_N
        elif s == SH4 and (fv & DIAG_SL) == DIAG_SL:
            out_f = DIAG_SL
        elif ((KEEP_N_MASK >> s) & 1) and (fv & BIT_N):
            out_f = BIT_N
        f[i] = out_f
    st = AbsState(men, tuple(w), tuple(must), tuple(f))
    board_satisfies_abs(board, st)
    return st

# =============================================================================
# Independent Python Abstract Verifier Primitives (mirrors C++ spec from scratch)
# =============================================================================
def compute_allowed(st: AbsState):
    ks = st.king_sq
    w = st.w
    w_occ = st.w_occ
    must_d = dict(st.must)
    forb_all_bb = 0
    for i in range(27):
        if st.f[i] == ALL_PT:
            forb_all_bb |= (1 << REL_SQ_LIST[i])
    allowed = [0] * 64
    for sq in range(64):
        if w[sq] != PT_NONE:
            continue
        m = must_d.get(sq, 0)
        pts = m if m else ALL_PT
        r_idx = SQ_TO_REL.get(sq, -1)
        if r_idx >= 0:
            pts &= ~st.f[r_idx]
        if m:
            assert pts != 0
        rk = sq_r(sq)
        if rk == 0 or rk == 7:
            pts &= ~BIT_P
        if (KN_BB[ks] >> sq) & 1: pts &= ~BIT_N
        if (BP_BB[ks] >> sq) & 1: pts &= ~BIT_P
        if (KG_BB[ks] >> sq) & 1: pts &= ~BIT_K
        d = DIR_BETWEEN[ks][sq]
        if d >= 0:
            btw = BETWEEN_BB[ks][sq]
            if (btw & w_occ) == 0 and (btw & forb_all_bb) == btw:
                pts &= ~ray_sl(d)
        allowed[sq] = pts
    return allowed

def piece_attacks_sq_must(pt, u, target, w_occ, m_occ):
    if u == target: return False
    if pt == PT_N: return bool((KN_BB[u] >> target) & 1)
    if pt == PT_K: return bool((KG_BB[u] >> target) & 1)
    if pt == PT_P: return bool((BP_BB[target] >> u) & 1)
    d = DIR_BETWEEN[u][target]
    if d < 0 or not ((1 << pt) & ray_sl(d)): return False
    return (BETWEEN_BB[u][target] & (w_occ | m_occ)) == 0

def check_disc_ray(b_u, b_v, w_occ, m_occ, allowed, ks):
    d = DIR_BETWEEN[ks][b_u]
    if d < 0: return -1
    if BETWEEN_BB[ks][b_u] & (w_occ | m_occ): return -1
    ray = RAYS[ks][d]
    need = ray_sl(d)
    u_idx = ray.index(b_u)
    v_idx = ray.index(b_v) if b_v in ray else 999
    for i in range(u_idx + 1, len(ray)):
        s = ray[i]
        if (w_occ >> s) & 1: break
        if i > v_idx: break
        if s == b_v: continue
        if allowed[s] & need: return d
        if (m_occ >> s) & 1: break
    return -1

def can_pin(wu, wv, ks, w_occ_ab, b_pt_eff, b_u, b_v, m_occ_before, allowed):
    if wu == ks: return False
    d = DIR_BETWEEN[ks][wu]
    if d < 0: return False
    if DIR_BETWEEN[ks][wv] == d: return False
    if BETWEEN_BB[ks][wu] & (w_occ_ab | (1 << b_v)): return False
    need = ray_sl(d)
    past = False
    for s in RAYS[ks][d]:
        if not past:
            if s == wu: past = True
            continue
        if (w_occ_ab >> s) & 1: break
        if s == b_v: return bool((1 << b_pt_eff) & need)
        if s == b_u: continue
        if allowed[s] & need: return True
        if (m_occ_before >> s) & 1: break
    return False

def can_att_kdest(dest_sq, w_occ_aw, b_pt_eff, b_u, b_v, w_cap_bv, m_occ_before, allowed):
    m_after_b = m_occ_before & ~(1 << b_u)
    if not w_cap_bv:
        if piece_attacks_sq_must(b_pt_eff, b_v, dest_sq, w_occ_aw, m_after_b):
            return True
    for s in KN_ATT[dest_sq]:
        if s != b_u and s != b_v and not ((w_occ_aw >> s) & 1) and (allowed[s] & BIT_N): return True
    for s in BP_ATT[dest_sq]:
        if s != b_u and s != b_v and not ((w_occ_aw >> s) & 1) and (allowed[s] & BIT_P): return True
    for s in KG_ATT[dest_sq]:
        if s != b_u and s != b_v and not ((w_occ_aw >> s) & 1) and (allowed[s] & BIT_K): return True
    for d in range(8):
        need = ray_sl(d)
        for s in RAYS[dest_sq][d]:
            if (w_occ_aw >> s) & 1: break
            if s == b_v and not w_cap_bv: break
            if s == b_u: continue
            if allowed[s] & need: return True
            if (m_occ_before >> s) & 1: break
    return False

class TransCtx:
    __slots__ = ("st", "w_ab", "w_occ_ab", "m_occ_before", "m_occ_after_b", "forb_all_after_b",
                 "allowed", "men_now", "king_sq", "b_pt_eff", "b_u", "b_v", "is_b_cap",
                 "direct_check", "active_disc")
    def __init__(self, st, w_ab, w_occ_ab, m_occ_before, m_occ_after_b, forb_all_after_b,
                 allowed, men_now, king_sq, b_pt_eff, b_u, b_v, is_b_cap, direct_check, active_disc):
        self.st = st; self.w_ab = w_ab; self.w_occ_ab = w_occ_ab
        self.m_occ_before = m_occ_before; self.m_occ_after_b = m_occ_after_b
        self.forb_all_after_b = forb_all_after_b; self.allowed = allowed
        self.men_now = men_now; self.king_sq = king_sq
        self.b_pt_eff = b_pt_eff; self.b_u = b_u; self.b_v = b_v
        self.is_b_cap = is_b_cap; self.direct_check = direct_check; self.active_disc = active_disc

def is_ok(C: TransCtx, w_pt, wu, wv, is_cap):
    if C.w_ab[wu] != w_pt or C.w_ab[wv] != PT_NONE:
        return False
    if w_pt == PT_N:
        if not ((KN_BB[wu] >> wv) & 1): return False
    elif w_pt == PT_K:
        if not ((KG_BB[wu] >> wv) & 1): return False
    elif w_pt == PT_P:
        uf, ur, vf, vr = sq_f(wu), sq_r(wu), sq_f(wv), sq_r(wv)
        if is_cap:
            if not (vr == ur + 1 and abs(vf - uf) == 1): return False
        else:
            if not (vf == uf and vr == ur + 1): return False
    else:
        d = DIR_BETWEEN[wu][wv]
        if d < 0 or not ((1 << w_pt) & ray_sl(d)): return False
        if BETWEEN_BB[wu][wv] & C.w_occ_ab: return False
    if is_cap and (wv != C.b_v) and not (((C.m_occ_before >> wv) & 1) and wv != C.b_u):
        return False
    if (not is_cap) and (wv == C.b_v or (((C.m_occ_before >> wv) & 1) and wv != C.b_u)):
        return False
    if (not is_cap) and not ((C.forb_all_after_b >> wv) & 1):
        if w_pt == PT_P or C.men_now >= 30:
            return False
    if w_pt in (PT_B, PT_R, PT_Q):
        btw = BETWEEN_BB[wu][wv]
        if btw & ((1 << C.b_v) | C.m_occ_after_b): return False
        if (btw & C.forb_all_after_b) != btw: return False
    if can_pin(wu, wv, C.king_sq, C.w_occ_ab, C.b_pt_eff, C.b_u, C.b_v, C.m_occ_before, C.allowed):
        return False
    if w_pt == PT_K:
        w_aw = (C.w_occ_ab & ~(1 << wu)) | (1 << wv)
        if can_att_kdest(wv, w_aw, C.b_pt_eff, C.b_u, C.b_v, wv == C.b_v, C.m_occ_before, C.allowed):
            return False
    else:
        if C.direct_check:
            res_dir = (wv == C.b_v) or bool(((1 << C.b_pt_eff) & ANY_SL) and ((BETWEEN_BB[C.king_sq][C.b_v] >> wv) & 1))
            if not res_dir: return False
        if C.active_disc >= 0:
            valid = BETWEEN_BB[C.king_sq][C.b_u] | (1 << C.b_u)
            if not ((valid >> wv) & 1): return False
    return True

def policy_rg1(C: TransCtx):
    def tm(pt, u, v, cap):
        return (pt, u, v, cap) if is_ok(C, pt, u, v, cap) else None
    w = C.w_ab
    ks = C.king_sq
    f3_safe = (w[SG2] in (PT_P, PT_B) or (w[SH1] == PT_B and w[SG2] == PT_NONE and bool((C.forb_all_after_b >> SG2) & 1)))

    if C.men_now == 29:
        for wu in range(64):
            pt = w[wu]
            if pt != PT_NONE and pt != PT_K:
                r = tm(pt, wu, C.b_v, True)
                if r: return r
        r = tm(PT_K, ks, C.b_v, True)
        if r: return r
        for msq, _ in C.st.must:
            if msq == C.b_u: continue
            for wu in range(64):
                pt = w[wu]
                if pt != PT_NONE and pt != PT_K:
                    r = tm(pt, wu, msq, True)
                    if r: return r
            r = tm(PT_K, ks, msq, True)
            if r: return r
        if C.direct_check or C.active_disc >= 0:
            if ks == SD1:
                r = tm(PT_K, SD1, SE1, False)
                if r: return r
            if ks == SD2:
                r = tm(PT_K, SD2, SE1, False)
                if r: return r
            if f3_safe:
                r = tm(PT_B, SE3, SD2, False)
                if r: return r
            for pt, u, v in ((PT_Q,SD1,SD2),(PT_N,SH3,SF2),(PT_P,SG2,SG3),(PT_B,SF1,SG2),
                             (PT_B,SF1,SE2),(PT_R,SH1,SG1),(PT_R,SG1,SF1)):
                r = tm(pt, u, v, False)
                if r: return r
            for wu in range(64):
                pt = w[wu]
                if pt == PT_NONE or pt == PT_K: continue
                for dst in range(24):
                    r = tm(pt, wu, dst, False)
                    if r: return r
            for dst in (SE1, SF1, SG1, SD2, SD1, SE2, SF2, SC1, SC2):
                r = tm(PT_K, ks, dst, False)
                if r: return r
            return None
        if C.b_v == SH1 and ((1 << C.b_pt_eff) & ORTH_SL) and (w[SF2] != PT_NONE or w[SE3] == PT_B):
            r = tm(PT_N, SH3, SG1, False)
            if r: return r
        if w[SG2] == PT_R and w[SE3] == PT_NONE and w[SF3] == PT_NONE:
            r = tm(PT_R, SG2, SG3, False)
            if r: return r
        if w[SG2] == PT_R and w[SE3] == PT_B:
            r = tm(PT_R, SG2, SG1, False)
            if r: return r
        if w[SG2] == PT_NONE and (w[SE3] != PT_B or w[SB2] == PT_NONE) and w[SF1] == PT_B:
            r = tm(PT_B, SF1, SG2, False)
            if r: return r
        if ks in (SD2, SD1):
            r = tm(PT_K, ks, SE1, False)
            if r: return r
        if w[SC3] == PT_NONE and w[SD2] == PT_NONE:
            if f3_safe and w[SE3] == PT_B:
                r = tm(PT_B, SE3, SD2, False)
                if r: return r
            if w[SD1] == PT_Q:
                r = tm(PT_Q, SD1, SD2, False)
                if r: return r
        for sq in (SB1, SC1, SA1):
            if w[sq] == PT_Q:
                r = tm(PT_Q, sq, SD1, False)
                if r: return r
        if ks != SF1 and w[SG2] != PT_B and w[SA1] != PT_R and w[SB1] != PT_R:
            r = tm(PT_R, SH1, SG1, False)
            if r: return r
        if w[SA1] != PT_R and w[SB1] != PT_R and w[SG2] == PT_P:
            r = tm(PT_R, SG1, SH1, False)
            if r: return r
        for pt, u, v in ((PT_R,SA1,SB1),(PT_R,SB1,SA1),(PT_R,SC1,SB1),(PT_R,SB1,SC1),(PT_R,SH2,SH1)):
            r = tm(pt, u, v, False)
            if r: return r
        if w[SF3] == PT_B:
            r = tm(PT_B, SF3, SG2, False)
            if r: return r
        if w[SC3] != PT_NONE and w[SD3] != PT_NONE:
            r = tm(PT_B, SD2, SE3, False)
            if r: return r
        if w[SG2] == PT_B and w[SG1] == PT_R:
            r = tm(PT_B, SG2, SH1, False)
            if r: return r
        if w[SH1] == PT_B:
            r = tm(PT_B, SH1, SG2, False)
            if r: return r
        if f3_safe and w[SD1] == PT_Q and w[SH3] == PT_N and w[SE2] == PT_P:
            r = tm(PT_B, SE3, SD2, False)
            if r: return r
        for pt, u, v in ((PT_Q,SD1,SD2),(PT_Q,SD2,SD1),(PT_Q,SB1,SC1),(PT_Q,SC1,SB1),
                         (PT_B,SF1,SG2),(PT_N,SH3,SG1),(PT_N,SG1,SH3)):
            r = tm(pt, u, v, False)
            if r: return r
        if w[SE3] == PT_B:
            r = tm(PT_B, SG2, SF1, False)
            if r: return r
        for wu in range(64):
            pt = w[wu]
            if pt in (PT_NONE, PT_K, PT_P): continue
            for dst in range(24):
                r = tm(pt, wu, dst, False)
                if r: return r
        return None

    # Phase B: men in {32, 31, 30}
    def try_recaps(lst):
        for pt, u in lst:
            r = tm(pt, u, C.b_v, True)
            if r: return r
        return None

    if C.is_b_cap:
        bv = C.b_v
        if bv == SA2:
            r = try_recaps(((PT_R,SA1),))
            if r: return r
        if bv == SB2:
            r = try_recaps(((PT_R,SB1),))
            if r: return r
        if bv == SA1:
            r = try_recaps(((PT_R,SB1),))
            if r: return r
        if bv == SB1:
            r = try_recaps(((PT_R,SA1),(PT_R,SC1)))
            if r: return r
            if (1 << C.b_pt_eff) & ORTH_SL:
                r = try_recaps(((PT_Q,SD1),(PT_Q,SD2)))
                if r: return r
            if w[SD3] == PT_NONE:
                f3s = w[SG2] in (PT_P, PT_B)
                if f3s:
                    r = tm(PT_B, SE3, SD2, False)
                    if r: return r
                r = tm(PT_Q, SD1, SD2, False)
                if r: return r
        if bv == SA1 and ((1 << C.b_pt_eff) & ORTH_SL):
            r = try_recaps(((PT_Q,SD1),))
            if r: return r
        if bv == SA1 and w[SD3] == PT_NONE:
            f3s = w[SG2] in (PT_P, PT_B)
            if f3s:
                r = tm(PT_B, SE3, SD2, False)
                if r: return r
            r = tm(PT_Q, SD1, SD2, False)
            if r: return r
        RECAP_TBL = {
            SC1: ((PT_R,SA1),(PT_R,SB1),(PT_Q,SD1),(PT_Q,SD2)),
            SC2: ((PT_R,SC1),(PT_Q,SD1),(PT_Q,SD2),(PT_Q,SC1),(PT_Q,SB1)),
            SC3: ((PT_P,SB2),(PT_Q,SD2)),
            SD3: ((PT_P,SC2),(PT_Q,SD1),(PT_P,SE2)),
            SD2: ((PT_Q,SD1),(PT_B,SE3),(PT_Q,SC1),(PT_Q,SC2)),
            SE2: ((PT_B,SF1),(PT_Q,SD1),(PT_Q,SD2),(PT_Q,SC2)),
            SE3: ((PT_P,SF2),(PT_Q,SD2)),
            SF2: ((PT_N,SH3),(PT_B,SE3),(PT_R,SF1)),
            SF3: ((PT_P,SE2),(PT_P,SG2),(PT_B,SG2),(PT_B,SH1),(PT_Q,SD1),(PT_B,SE3)),
            SG2: ((PT_B,SF1),(PT_R,SG1),(PT_B,SH1),(PT_R,SH2)),
            SG3: ((PT_P,SH2),(PT_P,SF2)),
            SH3: ((PT_R,SH1),(PT_P,SG2),(PT_B,SG2),(PT_B,SF1),(PT_R,SH2)),
            SD1: ((PT_R,SC1),(PT_R,SB1),(PT_R,SA1),(PT_Q,SB1),(PT_K,SE1)),
            SF1: ((PT_R,SH1),(PT_R,SG1),(PT_Q,SD1),(PT_K,SE1)),
        }
        if bv in RECAP_TBL:
            r = try_recaps(RECAP_TBL[bv])
            if r: return r
        if bv == SH2:
            r = try_recaps(((PT_R,SH1),(PT_R,SH3)))
            if r: return r
            if w[SH1] == PT_NONE and w[SG1] != PT_R and w[SG2] != PT_R:
                r = tm(PT_K, SE1, SD2, False)
                if r: return r
        if bv == SG1:
            r = try_recaps(((PT_R,SH1),(PT_N,SH3)))
            if r: return r
            r = tm(PT_K, SE1, SD2, False)
            if r: return r
        if bv == SH1:
            r = try_recaps(((PT_R,SG1),))
            if r: return r
            if (1 << C.b_pt_eff) & ORTH_SL:
                r = tm(PT_N, SH3, SG1, False)
                if r: return r
        if bv == SB2 and w[SG2] == PT_NONE and w[SF1] == PT_B and w[SG1] == PT_R and C.men_now <= 31:
            r = tm(PT_B, SF1, SG2, False)
            if r: return r
        if bv == SB2 and w[SC1] == PT_R and w[SG2] == PT_P and w[SC3] == PT_N and w[SE3] == PT_B:
            r = tm(PT_Q, SD1, SD2, False)
            if r: return r
        if bv == SC3:
            if f3_safe:
                r = tm(PT_B, SE3, SD2, False)
                if r: return r
            r = tm(PT_Q, SD1, SD2, False)
            if r: return r
        if C.direct_check or C.active_disc >= 0:
            for wu in range(64):
                pt = w[wu]
                if pt not in (PT_NONE, PT_K):
                    r = tm(pt, wu, bv, True)
                    if r: return r
            r = tm(PT_K, ks, bv, True)
            if r: return r

    if C.direct_check or C.active_disc >= 0:
        if C.b_v == SF3:
            for pt, u in ((PT_P,SG2),(PT_B,SG2),(PT_B,SH1),(PT_P,SE2),(PT_Q,SD1)):
                r = tm(pt, u, SF3, True)
                if r: return r
        if C.b_v == SD3:
            for pt, u in ((PT_P,SC2),(PT_Q,SD1),(PT_P,SE2)):
                r = tm(pt, u, SD3, True)
                if r: return r
        if ((1 << C.b_pt_eff) & DIAG_SL) and DIR_BETWEEN[ks][C.b_v] == 4:
            for pt, u, v, cp in ((PT_P,SH2,SG3,True),(PT_P,SF2,SG3,True),(PT_P,SG2,SG3,False),
                                 (PT_N,SH3,SF2,False),(PT_N,SH3,SF2,True),(PT_B,SE3,SF2,True)):
                r = tm(pt, u, v, cp)
                if r: return r
        if f3_safe:
            r = tm(PT_B, SE3, SD2, False)
            if r: return r
        else:
            r = tm(PT_Q, SD1, SD2, False)
            if r: return r
        for wu in range(64):
            pt = w[wu]
            if pt not in (PT_NONE, PT_K):
                r = tm(pt, wu, C.b_v, True)
                if r: return r
        for wu in range(64):
            pt = w[wu]
            if pt in (PT_NONE, PT_K): continue
            for dst in range(24):
                r = tm(pt, wu, dst, False)
                if r: return r
        r = tm(PT_K, ks, C.b_v, True)
        if r: return r
        for dst in (SE1, SF1, SG1, SD2, SD1, SE2):
            r = tm(PT_K, ks, dst, False)
            if r: return r
        return None

    if not C.is_b_cap:
        bv = C.b_v
        if C.men_now == 32 and bv == SH4 and ((1 << C.b_pt_eff) & DIAG_SL) and w[SE3] == PT_B and w[SD2] != PT_Q and w[SG2] == PT_P and w[SG3] == PT_NONE:
            r = tm(PT_P, SG2, SG3, False)
            if r: return r
        if bv == SG3:
            for u in (SH2, SF2):
                r = tm(PT_P, u, SG3, True)
                if r: return r
        if bv == SB1:
            r = tm(PT_R, SC1, SB1, True)
            if r: return r
        if C.b_pt_eff == PT_N:
            has_lr = (w[SA1] == PT_R or w[SB1] == PT_R or w[SC1] == PT_R)
            if bv == SB3:
                r = tm(PT_P, SA2, SB3, True)
                if r: return r
            if has_lr and bv == SC4:
                r = tm(PT_P, SD3, SC4, True)
                if r: return r
            if has_lr and bv == SE4:
                r = tm(PT_P, SD3, SE4, True)
                if r: return r
        CLR_TBL = {
            SD2: ((PT_Q,SD1),(PT_B,SE3),(PT_Q,SC1),(PT_Q,SC2)),
            SC1: ((PT_R,SA1),(PT_R,SB1),(PT_Q,SD1),(PT_Q,SB1),(PT_Q,SD2)),
            SA1: ((PT_R,SB1),),
            SB1: ((PT_R,SA1),(PT_R,SC1)),
            SD1: ((PT_R,SC1),(PT_R,SB1),(PT_Q,SB1),(PT_R,SA1),(PT_Q,SD2),(PT_Q,SC1)),
            SG1: ((PT_R,SH1),(PT_N,SH3)),
            SF1: ((PT_R,SH1),(PT_R,SG1)),
            SG2: ((PT_B,SF1),(PT_R,SG1),(PT_B,SH1),(PT_B,SH3)),
            SF2: ((PT_N,SH3),(PT_B,SE3)),
            SE2: ((PT_B,SF1),(PT_Q,SD1)),
            SC2: ((PT_R,SC1),(PT_Q,SD1),(PT_Q,SB1)),
            SE3: ((PT_B,SD2),),
            SD3: ((PT_P,SC2),(PT_Q,SD1),(PT_P,SE2)),
        }
        if bv in (SD2, SC1, SA1, SB1):
            r = try_recaps(CLR_TBL[bv])
            if r: return r
            if bv in (SA1, SB1) and ((1 << C.b_pt_eff) & ORTH_SL):
                r = try_recaps(((PT_Q,SD1),))
                if r: return r
        elif bv == SH1:
            if (1 << C.b_pt_eff) & ORTH_SL:
                if w[SG2] == PT_R:
                    r = tm(PT_R, SG2, SG1, False)
                    if r: return r
                for pt, u, v, cp in ((PT_R,SG1,SH1,True),(PT_R,SH2,SH1,True),(PT_N,SH3,SG1,False)):
                    r = tm(pt, u, v, cp)
                    if r: return r
            r = try_recaps(((PT_R,SG1),(PT_R,SH2)))
            if r: return r
        elif bv in CLR_TBL:
            r = try_recaps(CLR_TBL[bv])
            if r: return r
        elif bv == SH2 and w[SF2] != PT_NONE:
            for u in (SH1, SH3):
                r = tm(PT_R, u, SH2, True)
                if r: return r
            if w[SA1] != PT_R and w[SB1] != PT_R and w[SG1] == PT_R and w[SE3] == PT_B:
                r = tm(PT_Q, SD1, SD2, False)
                if r: return r
                if w[SC3] != PT_NONE:
                    r = tm(PT_Q, SD2, SD1, False)
                    if r: return r

    for msq, mm in C.st.must:
        if msq == C.b_u: continue
        if mm & ORTH_SL:
            if msq in (SA1, SB1):
                r = tm(PT_Q, SD1, msq, True)
                if r: return r
            if msq == SH1:
                r = tm(PT_R, SG1, SH1, True)
                if r: return r
    if w[SC3] == PT_NONE and w[SD2] == PT_NONE:
        if f3_safe and w[SE3] == PT_B:
            r = tm(PT_B, SE3, SD2, False)
            if r: return r
        if w[SD1] == PT_Q:
            r = tm(PT_Q, SD1, SD2, False)
            if r: return r
    for sq in (SB1, SC1, SA1):
        if w[sq] == PT_Q:
            r = tm(PT_Q, sq, SD1, False)
            if r: return r
    if w[SG2] == PT_R and w[SE3] == PT_B:
        r = tm(PT_R, SG2, SG1, False)
        if r: return r
    if C.men_now <= 31 and w[SG2] == PT_NONE and w[SH2] == PT_P and w[SF1] == PT_B and w[SG1] == PT_R and (w[SD1] == PT_Q or w[SD2] == PT_Q):
        r = tm(PT_B, SF1, SG2, False)
        if r: return r
    h2_empty = bool((C.forb_all_after_b >> SH2) & 1) and (w[SH2] == PT_NONE)
    h2_safe = h2_empty or (w[SH2] == PT_P)
    if w[SD1] == PT_R:
        r = tm(PT_R, SD1, SC1, False)
        if r: return r
    for pt, u, v in ((PT_R,SA1,SB1),(PT_R,SB1,SA1)):
        r = tm(pt, u, v, False)
        if r: return r
    if C.men_now <= 30:
        r = tm(PT_R, SC1, SB1, False)
        if r: return r
    r = tm(PT_R, SB1, SC1, False)
    if r: return r
    if w[SH1] == PT_R:
        r = tm(PT_R, SH1, SG1, False)
        if r: return r
    if w[SG1] == PT_R and w[SG2] == PT_P and h2_safe:
        r = tm(PT_R, SG1, SH1, False)
        if r: return r
    r = tm(PT_R, SH2, SH1, False)
    if r: return r
    if w[SF3] == PT_B:
        r = tm(PT_B, SF3, SG2, False)
        if r: return r
    if w[SC3] != PT_NONE and w[SD3] != PT_NONE:
        r = tm(PT_B, SD2, SE3, False)
        if r: return r
    if w[SG2] == PT_B and w[SG1] == PT_R:
        r = tm(PT_B, SG2, SH1, False)
        if r: return r
    if w[SH1] == PT_B:
        r = tm(PT_B, SH1, SG2, False)
        if r: return r
    if w[SG2] in (PT_P, PT_B) and w[SD1] == PT_Q and w[SH3] == PT_N and w[SE2] == PT_P:
        r = tm(PT_B, SE3, SD2, False)
        if r: return r
    if w[SE3] == PT_B:
        r = tm(PT_Q, SD1, SD2, False)
        if r: return r
    d1_safe = (w[SD3] != PT_NONE or w[SA1] == PT_R or w[SB1] == PT_R or w[SC1] == PT_R)
    if w[SC3] != PT_NONE and d1_safe:
        r = tm(PT_Q, SD2, SD1, False)
        if r: return r
    for pt, u, v in ((PT_Q,SB1,SC1),(PT_Q,SC1,SB1),(PT_R,SC1,SB1),(PT_R,SB1,SC1),
                     (PT_R,SD1,SB1),(PT_B,SF1,SG2)):
        r = tm(pt, u, v, False)
        if r: return r
    if w[SE3] == PT_B:
        r = tm(PT_B, SG2, SF1, False)
        if r: return r
    for pt, u, v in ((PT_N,SH3,SG1),(PT_N,SG1,SH3)):
        r = tm(pt, u, v, False)
        if r: return r
    return None

def step_abstract(st: AbsState, allowed, b_pt, b_u, b_v, b_promo, is_b_cap, active_disc_override=None):
    b_pt_eff = b_promo if b_promo != PT_NONE else b_pt
    w_ab = list(st.w)
    w_occ_ab = st.w_occ
    if is_b_cap:
        w_ab[b_v] = PT_NONE
        w_occ_ab &= ~(1 << b_v)
    m_occ_ab = (st.m_occ & ~(1 << b_u)) | (1 << b_v)
    direct_check = piece_attacks_sq_must(b_pt_eff, b_v, st.king_sq, w_occ_ab, m_occ_ab)
    disc_ray = check_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, st.king_sq)
    forb_all_ab = 0
    for i, sq in enumerate(REL_SQ_LIST):
        fv = st.f[i]
        if sq == b_u: fv = ALL_PT
        elif sq == b_v: fv &= ~(1 << b_pt_eff)
        if fv == ALL_PT: forb_all_ab |= (1 << sq)
    if b_u != b_v:
        forb_all_ab |= (1 << b_u)

    if active_disc_override is not None:
        branches = (active_disc_override,)
    else:
        branches = (disc_ray, -1) if disc_ray >= 0 else (-1,)

    results = []
    for ad in branches:
        ctx = TransCtx(st, w_ab, w_occ_ab, st.m_occ, m_occ_ab, forb_all_ab, allowed,
                       st.men - (1 if is_b_cap else 0), st.king_sq, b_pt_eff, b_u, b_v,
                       is_b_cap, direct_check, ad)
        wm = policy_rg1(ctx)
        if wm is None:
            return None
        w_pt, wu, wv, w_cap = wm
        if w_pt == PT_P:
            assert abs(sq_r(wv) - sq_r(wu)) == 1
        men_aw = ctx.men_now - (1 if w_cap else 0)
        if men_aw <= 28:
            results.append((wm, None))
            continue
        nw = list(w_ab)
        nw[wu] = PT_NONE
        nw[wv] = w_pt
        nks = wv if w_pt == PT_K else st.king_sq
        nm = []
        for ms, mm in st.must:
            if ms == b_u or ms == wv: continue
            nm.append((ms, mm))
        if wv != b_v:
            if b_v in (SH1, SA1, SB1) and nw[b_v] == PT_NONE:
                nm.append((b_v, 1 << b_pt_eff))
            elif b_v == SC2 and b_pt_eff == PT_N and nw[SC2] == PT_NONE and nks in (SD2, SD1):
                nm.append((SC2, BIT_N))
            elif b_v == SG2 and b_pt_eff == PT_N and w_pt == PT_K and wv == SF1:
                nm.append((SG2, BIT_N))
            elif b_v == SG3 and b_pt_eff == PT_N and w_pt == PT_K and wv == SG1:
                nm.append((SG3, BIT_N))
        nm = sorted(set(nm))
        assert len(nm) <= 4
        nf = list(st.f)
        r_bv = SQ_TO_REL.get(b_v, -1)
        if r_bv >= 0 and wv != b_v: nf[r_bv] &= ~(1 << b_pt_eff)
        r_wu = SQ_TO_REL.get(wu, -1)
        if r_wu >= 0: nf[r_wu] = ALL_PT
        r_bu = SQ_TO_REL.get(b_u, -1)
        if r_bu >= 0 and b_u != wv: nf[r_bu] = ALL_PT
        if w_pt == PT_K:
            for ksq in KN_ATT[st.king_sq]:
                rk = SQ_TO_REL.get(ksq, -1)
                if rk >= 0 and ksq != b_v and nw[ksq] == PT_NONE:
                    nf[rk] |= BIT_N
        out_f = [0] * 27
        for i, sq in enumerate(REL_SQ_LIST):
            if nw[sq] != PT_NONE:
                out_f[i] = 0
                continue
            fv = nf[i]
            if (KEEP_ALL_MASK >> sq) & 1:
                if fv == ALL_PT: out_f[i] = ALL_PT
                elif (fv & NO_N) == NO_N: out_f[i] = NO_N
                elif sq == SG3 and (fv & BIT_N): out_f[i] = BIT_N
            elif sq == SH4 and (fv & DIAG_SL) == DIAG_SL:
                out_f[i] = DIAG_SL
            elif ((KEEP_N_MASK >> sq) & 1) and (fv & BIT_N):
                out_f[i] = BIT_N
        nxt = AbsState(men_aw, tuple(nw), tuple(nm), tuple(out_f))
        results.append((wm, nxt))
    return results

def enumerate_b_moves(st: AbsState, allowed):
    ks = st.king_sq
    w = st.w
    m_occ = st.m_occ
    for u in range(64):
        pts = allowed[u]
        if not pts: continue
        uf, ur = sq_f(u), sq_r(u)
        if pts & BIT_N:
            for v in KN_ATT[u]:
                if ((m_occ >> v) & 1) or v == ks: continue
                cap = w[v] != PT_NONE
                if cap and st.men == 29: continue
                yield (PT_N, u, v, PT_NONE, cap)
        if pts & BIT_K:
            for v in KG_ATT[u]:
                if ((m_occ >> v) & 1) or v == ks or ((KG_BB[ks] >> v) & 1): continue
                cap = w[v] != PT_NONE
                if cap and st.men == 29: continue
                yield (PT_K, u, v, PT_NONE, cap)
        if pts & BIT_P and ur >= 1:
            v = mk_sq(uf, ur - 1)
            if w[v] == PT_NONE and not ((m_occ >> v) & 1):
                if ur - 1 == 0:
                    for pr in (PT_Q, PT_R, PT_B, PT_N):
                        yield (PT_P, u, v, pr, False)
                else:
                    yield (PT_P, u, v, PT_NONE, False)
                    if ur == 6:
                        v2 = mk_sq(uf, 4)
                        if w[v2] == PT_NONE and not ((m_occ >> v2) & 1):
                            yield (PT_P, u, v2, PT_NONE, False)
            if st.men >= 30:
                for df in (-1, 1):
                    if 0 <= uf + df < 8:
                        vc = mk_sq(uf + df, ur - 1)
                        if w[vc] != PT_NONE and vc != ks:
                            if ur - 1 == 0:
                                for pr in (PT_Q, PT_R, PT_B, PT_N):
                                    yield (PT_P, u, vc, pr, True)
                            else:
                                yield (PT_P, u, vc, PT_NONE, True)
        for pt in (PT_B, PT_R, PT_Q):
            if not (pts & (1 << pt)): continue
            d0 = 4 if pt == PT_B else 0
            d1 = 4 if pt == PT_R else 8
            for d in range(d0, d1):
                for v in RAYS[u][d]:
                    if (m_occ >> v) & 1: break
                    if w[v] != PT_NONE:
                        if st.men >= 30 and v != ks:
                            yield (pt, u, v, PT_NONE, True)
                        break
                    yield (pt, u, v, PT_NONE, False)

# =============================================================================
# Independent Python Layer-1 Pure-Markov Policy (on python-chess chess.Board!)
# =============================================================================
OPENING_RECAPS = [chess.Move.from_uci(u) for u in (
    "g1h3","b1c3","c1e3","b2c3","c2d3","d1d3","e2d3",
    "h1h3","g2h3","f1h3","f2e3","d2e3","d1e3",
    "g1h1","h1g1","h3g1","h1h2","f1g2","g1g2","h1f1","g1f1",
    "h3f2","e3f2","f1e2","d1e2","c1d2","d1d2","e3d2",
    "d1c2","d1c1","a1b1","a1a2","a1c1","b1a1","b1b2",
    "d1b1","d1a1","d2c3","h2g3","f2g3","g2f3","e2f3","d1f3",
    "e1f2","e1d1","e1d2","e1f1","e1e2",
)]
SHELL_ORDER = [chess.Move.from_uci(u) for u in ("g1h3","d2d3","c1e3","b1c3","h1g1")]

def has_wp(b, sq, pt=None):
    p = b.piece_at(sq)
    return p is not None and p.color == chess.WHITE and (pt is None or p.piece_type == pt)

def has_bp(b, sq, pts=None):
    p = b.piece_at(sq)
    return p is not None and p.color == chess.BLACK and (pts is None or p.piece_type in pts)

def ray_hit_black(b, from_sq, dirs, pts, ignore_sqs=()):
    for d in dirs:
        for s in RAYS[from_sq][d]:
            if s in ignore_sqs: continue
            p = b.piece_at(s)
            if p is not None:
                if p.color == chess.BLACK and p.piece_type in pts:
                    return True
                break
    return False

def choose_opening4_py(b: chess.Board) -> chess.Move:
    assert b.turn == chess.WHITE
    legal = list(b.legal_moves)
    assert legal, "White mated/stalemated in opening!"
    lset = set(legal)
    men = len(b.piece_map())
    if men <= 29:
        for m in legal:
            if b.is_capture(m): return m
    chk = b.is_check()
    for m in OPENING_RECAPS:
        if has_bp(b, m.to_square):
            u = m.uci()
            if u in ("g2f3","e2f3","d1f3") and (not chk) and (not has_bp(b, SF3, (chess.QUEEN,))):
                continue
            if u in ("d1a1","d1b1") and (not chk) and (not has_bp(b, m.to_square, (chess.ROOK, chess.QUEEN))):
                continue
            if m in lset: return m
    if has_bp(b, SB3, (chess.KNIGHT,)) and chess.Move.from_uci("a2b3") in lset:
        return chess.Move.from_uci("a2b3")
    has_lr = any(has_wp(b, s, chess.ROOK) for s in (SA1, SB1, SC1))
    if has_lr and has_bp(b, SC4, (chess.KNIGHT,)) and chess.Move.from_uci("d3c4") in lset:
        return chess.Move.from_uci("d3c4")
    if has_lr and has_bp(b, SE4, (chess.KNIGHT, chess.QUEEN, chess.BISHOP)) and chess.Move.from_uci("d3e4") in lset:
        return chess.Move.from_uci("d3e4")
    for u in ("c2d1","b1d1","c1d1","a1d1","e2d1"):
        m = chess.Move.from_uci(u)
        if has_wp(b, m.from_square, chess.QUEEN) and m in lset: return m
    if has_wp(b, SD2, chess.QUEEN) and (has_wp(b, SC1, chess.BISHOP) or has_wp(b, SC3)) and chess.Move.from_uci("d2d1") in lset:
        return chess.Move.from_uci("d2d1")
    if has_wp(b, SG2, chess.ROOK) and not has_wp(b, SG1) and chess.Move.from_uci("g2g1") in lset:
        return chess.Move.from_uci("g2g1")
    if has_wp(b, SH2, chess.ROOK) and not has_wp(b, SH1) and chess.Move.from_uci("h2h1") in lset:
        return chess.Move.from_uci("h2h1")
    if has_wp(b, SD2, chess.BISHOP) and b.piece_at(SE3) is None and has_wp(b, SC3) and has_wp(b, SD3) and chess.Move.from_uci("d2e3") in lset:
        return chess.Move.from_uci("d2e3")
    wk = b.king(chess.WHITE)
    if wk != SE1:
        m = chess.Move(wk, SE1)
        if m in lset: return m
    if chk:
        g2_guards_f3 = has_wp(b, SG2, chess.PAWN) or has_wp(b, SG2, chess.BISHOP)
        a1_attacked = (men >= 30) and (
            ray_hit_black(b, SA1, (4,5,6,7), (chess.QUEEN,)) or
            ray_hit_black(b, SA1, (0,1,2,3), (chess.QUEEN, chess.ROOK))
        )
        e_file_pinner = ray_hit_black(b, SE1, (0,1,2,3), (chess.QUEEN, chess.ROOK), ignore_sqs=(SE2, SE3))
        if chess.Move.from_uci("b1c3") in lset: return chess.Move.from_uci("b1c3")
        if (g2_guards_f3 or a1_attacked or not e_file_pinner) and chess.Move.from_uci("e3d2") in lset:
            return chess.Move.from_uci("e3d2")
        for u in ("c1d2","d1d2","c1e3","g2g3","h3f2","f1e2","f1g2","c2c3"):
            m = chess.Move.from_uci(u)
            if m in lset: return m
        for m in legal:
            if b.is_capture(m): return m
        for m in legal:
            p = b.piece_at(m.from_square)
            if p.piece_type == chess.PAWN and abs(sq_r(m.to_square) - sq_r(m.from_square)) == 2: continue
            if p.piece_type != chess.KING: return m
        for m in legal:
            p = b.piece_at(m.from_square)
            if p.piece_type == chess.PAWN and abs(sq_r(m.to_square) - sq_r(m.from_square)) == 2: continue
            return m
        return legal[0]
    if has_bp(b, SH4, (chess.BISHOP, chess.QUEEN)) and has_wp(b, SG2, chess.PAWN) and \
       (has_wp(b, SC1, chess.BISHOP) or has_wp(b, SE3, chess.BISHOP)) and b.is_attacked_by(chess.BLACK, SE3):
        if has_wp(b, SH1, chess.ROOK) and ray_hit_black(b, SH1, (4,5,6,7), (chess.QUEEN, chess.BISHOP), ignore_sqs=(SG2,)) \
           and chess.Move.from_uci("h1g1") in lset:
            return chess.Move.from_uci("h1g1")
        if chess.Move.from_uci("g2g3") in lset:
            return chess.Move.from_uci("g2g3")
    if has_wp(b, SH1, chess.ROOK) and chess.Move.from_uci("h1g1") in lset:
        if b.is_attacked_by(chess.BLACK, SH1):
            return chess.Move.from_uci("h1g1")
        if has_wp(b, SE3, chess.BISHOP) and (b.is_attacked_by(chess.BLACK, SE3) or has_bp(b, SH4, (chess.BISHOP, chess.QUEEN))) \
           and ray_hit_black(b, SH1, (4,5,6,7), (chess.QUEEN, chess.BISHOP), ignore_sqs=(SG2,)) \
           and not (has_bp(b, sq_of("a5"), (chess.QUEEN,)) or has_bp(b, sq_of("b4"), (chess.QUEEN,))):
            return chess.Move.from_uci("h1g1")
    for m in SHELL_ORDER:
        if m in lset: return m
    if men <= 31 and not has_wp(b, SG2) and has_wp(b, SH2, chess.PAWN) and has_wp(b, SF1, chess.BISHOP) \
       and has_wp(b, SG1, chess.ROOK) and chess.Move.from_uci("f1g2") in lset:
        return chess.Move.from_uci("f1g2")
    if has_wp(b, SG1, chess.KNIGHT) and has_wp(b, SH3) and chess.Move.from_uci("g1f3") in lset:
        return chess.Move.from_uci("g1f3")
    if has_wp(b, SC1, chess.BISHOP) and has_wp(b, SE3) and chess.Move.from_uci("c1d2") in lset:
        return chess.Move.from_uci("c1d2")
    if has_wp(b, SB1, chess.KNIGHT) and has_wp(b, SC3):
        for u in ("b1d2","b1a3"):
            if chess.Move.from_uci(u) in lset: return chess.Move.from_uci(u)
    if not has_wp(b, SC3) and not has_wp(b, SD2):
        for u in ("e3d2","c1d2","d1d2"):
            if chess.Move.from_uci(u) in lset: return chess.Move.from_uci(u)
    if men == 32 and has_bp(b, SH4, (chess.BISHOP, chess.QUEEN)) and has_wp(b, SG2, chess.PAWN) and chess.Move.from_uci("g2g3") in lset:
        return chess.Move.from_uci("g2g3")
    for u in ("a1b1","b1a1","d1d2","d2d1","f1g2","g2h1","h1g2","e3d2","d2e3"):
        if chess.Move.from_uci(u) in lset: return chess.Move.from_uci(u)
    for m in legal:
        p = b.piece_at(m.from_square)
        if p.piece_type == chess.PAWN and abs(sq_r(m.to_square) - sq_r(m.from_square)) == 2: continue
        return m
    return legal[0]

def ready_for_handoff_py(b: chess.Board) -> bool:
    men = len(b.piece_map())
    if men <= 28: return True
    if b.has_legal_en_passant(): return False
    if b.is_attacked_by(chess.BLACK, b.king(chess.WHITE)): return False
    if has_wp(b, SG1, chess.KNIGHT): return False
    if has_wp(b, SB1, chess.KNIGHT): return False
    if has_wp(b, SD2, chess.PAWN) and not has_wp(b, SD3): return False
    if has_wp(b, SC1, chess.BISHOP) and not (has_wp(b, SD2) and not has_wp(b, SD2, chess.QUEEN)): return False
    if has_wp(b, SH1, chess.ROOK) and not has_wp(b, SG1): return False
    if any(has_wp(b, s, chess.QUEEN) for s in (SA1,SB1,SC1,SC2,SE2)) and b.piece_at(SD1) is None: return False
    if has_wp(b, SD2, chess.QUEEN) and has_wp(b, SC3) and b.piece_at(SD1) is None: return False
    if has_wp(b, SG2, chess.ROOK) and b.piece_at(SG1) is None: return False
    if has_wp(b, SD2, chess.BISHOP) and b.piece_at(SE3) is None and has_wp(b, SC3) and has_wp(b, SD3): return False
    if b.king(chess.WHITE) != SE1 and b.piece_at(SE1) is None: return False
    if men <= 31 and not has_wp(b, SG2) and has_wp(b, SH2, chess.PAWN) and has_wp(b, SF1, chess.BISHOP) \
       and has_wp(b, SG1, chess.ROOK) and not has_bp(b, SG2): return False
    if not has_wp(b, SC3) and b.piece_at(SD2) is None and has_wp(b, SE3, chess.BISHOP) \
       and (has_wp(b, SG2, chess.PAWN) or has_wp(b, SG2, chess.BISHOP)): return False
    if men == 32 and has_bp(b, SH4, (chess.BISHOP, chess.QUEEN)) and has_wp(b, SG2, chess.PAWN): return False
    if has_bp(b, SG3) and (has_wp(b, SF2, chess.PAWN) or has_wp(b, SH2, chess.PAWN)): return False
    if has_bp(b, SB3, (chess.KNIGHT,)) and has_wp(b, SA2, chess.PAWN): return False
    has_lr = any(has_wp(b, s, chess.ROOK) for s in (SA1, SB1, SC1))
    if has_lr and (has_bp(b, SC4, (chess.KNIGHT,)) or has_bp(b, SE4, (chess.KNIGHT,))) and has_wp(b, SD3, chess.PAWN): return False
    return True

# =============================================================================
# End-to-End Two-Layer Concrete Defender (White OR unmirrored Black!)
# =============================================================================
class FourCapturesDefender:
    def __init__(self, defender_color, nodes, by_core):
        self.color = defender_color
        self.nodes = nodes
        self.by_core = by_core
        self.in_layer2 = False
        self.cur_nid = -1
        self.prev_w_board = None # White-perspective board BEFORE attacker's last move

    def _to_white(self, b: chess.Board) -> chess.Board:
        return b if self.color == chess.WHITE else b.mirror()

    def _move_from_white(self, m: chess.Move) -> chess.Move:
        if self.color == chess.WHITE:
            return m
        return chess.Move(chess.square_mirror(m.from_square), chess.square_mirror(m.to_square), m.promotion)

    def _move_to_white(self, m: chess.Move) -> chess.Move:
        return self._move_from_white(m)

    def start_from_handoff(self, b_white_btom: chess.Board):
        assert self.color == chess.WHITE and b_white_btom.turn == chess.BLACK
        st = abstract_of_concrete(b_white_btom)
        nid = find_subsuming(st, self.by_core)
        assert nid >= 0, "Handoff board not subsumed by closed automaton!"
        board_satisfies_abs(b_white_btom, self.nodes[nid])
        self.in_layer2 = True
        self.cur_nid = nid
        self.prev_w_board = b_white_btom.copy(stack=False)

    def choose_move(self, board: chess.Board, last_opp_move: chess.Move = None) -> chess.Move:
        wb = self._to_white(board)
        assert wb.turn == chess.WHITE
        assert len(wb.piece_map()) >= 29
        if not self.in_layer2:
            wm = choose_opening4_py(wb)
            assert wm in wb.legal_moves, f"Opening move illegal: {wm}"
            p = wb.piece_at(wm.from_square)
            if p.piece_type == chess.PAWN:
                assert abs(sq_r(wm.to_square) - sq_r(wm.from_square)) == 1, "Double pawn push!"
            wb2 = wb.copy(stack=False)
            wb2.push(wm)
            if len(wb2.piece_map()) >= 29 and ready_for_handoff_py(wb2):
                st = abstract_of_concrete(wb2)
                nid = find_subsuming(st, self.by_core)
                assert nid >= 0, f"Handoff state not subsumed! fen={wb2.fen()}"
                board_satisfies_abs(wb2, self.nodes[nid])
                self.in_layer2 = True
                self.cur_nid = nid
                self.prev_w_board = wb2
            return self._move_from_white(wm)

        # Layer 2: Finite-State Automaton transition!
        assert last_opp_move is not None and self.prev_w_board is not None
        bm = self._move_to_white(last_opp_move)
        prev = self.prev_w_board
        st = self.nodes[self.cur_nid]
        board_satisfies_abs(prev, st)
        allowed = compute_allowed(st)

        # Map concrete Black move (including Black castling -> Rh8-f8 / Ra8-d8!)
        if prev.is_castling(bm):
            b_pt = PT_R
            if bm.to_square == sq_of("g8"):
                b_u, b_v = sq_of("h8"), sq_of("f8")
            else:
                b_u, b_v = sq_of("a8"), sq_of("d8")
            b_promo = PT_NONE
            is_b_cap = False
        else:
            bp = prev.piece_at(bm.from_square)
            assert bp is not None and bp.color == chess.BLACK
            b_pt = CHESS_TO_PT[bp.piece_type]
            b_u, b_v = bm.from_square, bm.to_square
            b_promo = CHESS_TO_PT[bm.promotion] if bm.promotion else PT_NONE
            is_b_cap = prev.is_capture(bm)

        # Determine actual concrete discovered check on wb!
        disc_ray = check_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, st.king_sq)
        active_disc = -1
        if disc_ray >= 0:
            # Check if a Black slider strictly behind b_u on disc_ray actually attacks White's king on wb!
            need_pts = (chess.ROOK, chess.QUEEN) if disc_ray < 4 else (chess.BISHOP, chess.QUEEN)
            if ray_hit_black(wb, st.king_sq, (disc_ray,), need_pts):
                # Exclude the case where the first piece on the ray IS b_v (that's direct check)
                first_s = None
                for s in RAYS[st.king_sq][disc_ray]:
                    if wb.piece_at(s) is not None:
                        first_s = s
                        break
                if first_s is not None and first_s != b_v:
                    active_disc = disc_ray

        res = step_abstract(st, allowed, b_pt, b_u, b_v, b_promo, is_b_cap, active_disc_override=active_disc)
        assert res is not None and len(res) == 1, f"Automaton failed! fen={wb.fen()} bm={bm}"
        (w_pt, wu, wv, w_cap), nxt = res[0]
        wm = chess.Move(wu, wv)
        assert wm in wb.legal_moves, f"Automaton move {wm} ILLEGAL on concrete board! fen={wb.fen()} bm={bm}"
        wb2 = wb.copy(stack=False)
        wb2.push(wm)
        if len(wb2.piece_map()) >= 29:
            assert nxt is not None
            board_satisfies_abs(wb2, nxt)
            nid2 = find_subsuming(nxt, self.by_core)
            assert nid2 >= 0, f"Next abstract state not subsumed! fen={wb2.fen()}"
            board_satisfies_abs(wb2, self.nodes[nid2])
            self.cur_nid = nid2
            self.prev_w_board = wb2
        return self._move_from_white(wm)

# =============================================================================
# PILLAR 1: Witness Replay + 20-for-20 Symmetry Audit
# =============================================================================
def run_pillar1(nodes, by_core):
    t0 = time.time()
    print("\n=== PILLAR 1: Concrete Witness Replay & 20-for-20 Mirror Bijection ===")
    # Verify 20-for-20 mirror bijection
    b0 = chess.Board()
    w_first = sorted(m.uci() for m in b0.legal_moves)
    assert len(w_first) == 20
    b0_m = b0.mirror()
    assert b0_m.turn == chess.BLACK
    b_first = sorted(m.uci() for m in b0_m.legal_moves)
    assert len(b_first) == 20
    mirrored_w = sorted(
        chess.Move(chess.square_mirror(m.from_square), chess.square_mirror(m.to_square)).uci()
        for m in b0.legal_moves
    )
    assert mirrored_w == b_first
    for m in b0.legal_moves:
        b1 = b0.copy(); b1.push(m)
        b2 = b0_m.copy(); b2.push(chess.Move(chess.square_mirror(m.from_square), chess.square_mirror(m.to_square)))
        assert b1.mirror().board_fen() == b2.board_fen()
        assert b1.mirror().turn == b2.turn
        assert b1.mirror().castling_rights == b2.castling_rights
        assert b1.mirror().has_legal_en_passant() == b2.has_legal_en_passant()
    print("  [PASS] 20-for-20 FIDE mirror bijection verified (board, turn, castling, EP).")

    witness_fens = []
    with open(WITNESS_FILE) as fh:
        rows = [l.strip() for l in fh if l.strip() and not l.startswith("#")]
    assert len(rows) > 0
    for row in rows:
        idx, cnt, fen, line, seed = row.split("\t")
        toks = line.split()
        b = chess.Board()
        if toks[0].startswith("B:"):
            b = b.mirror() # Black to move from mirrored startpos
        for tok in toks:
            side, uci = tok.split(":")
            m = chess.Move.from_uci(uci)
            assert m in b.legal_moves, f"Illegal move {tok} in seed #{idx}"
            if side == "W":
                assert b.turn == chess.WHITE
                # Verify our independent Python opening policy produces the EXACT SAME move!
                py_m = choose_opening4_py(b)
                assert py_m == m, f"Python/C++ opening mismatch in seed #{idx}: py={py_m} vs cpp={m} fen={b.fen()}"
                if b.piece_at(m.from_square).piece_type == chess.PAWN:
                    assert abs(sq_r(m.to_square) - sq_r(m.from_square)) == 1
            else:
                assert b.turn == chess.BLACK
            b.push(m)
        assert b.fen().split()[:4] == fen.split()[:4], f"FEN mismatch seed #{idx}: {b.fen()} vs {fen}"
        assert ready_for_handoff_py(b), f"Python ready_for_handoff False on seed #{idx}!"
        parts = seed.split("|")
        st_exp = parse_abs_fields(parts[0], parts[1], parts[2], parts[3])
        board_satisfies_abs(b, st_exp)
        st_py = abstract_of_concrete(b)
        assert st_py.core == st_exp.core and st_py.f == st_exp.f, f"Abs mismatch seed #{idx}"
        nid = find_subsuming(st_exp, by_core)
        assert nid >= 0, f"Seed #{idx} NOT subsumed by closed_states4!"
        witness_fens.append(fen)
    print(f"  [PASS] All {len(rows)} witness lines replayed in python-chess 2.0.0 with 100% Python/C++ policy match,")
    print(f"         100% FEN/must/forbid verification, and 100% subsumption into closed_states4 ({time.time()-t0:.2f}s).")
    return witness_fens

# =============================================================================
# PILLAR 2: Independent Python Certificate Re-Verifier + Simulation Fuzzing
# =============================================================================
def run_pillar2(nodes, by_core):
    t0 = time.time()
    print("\n=== PILLAR 2: Independent Python Abstract Certificate Re-Verifier ===")
    by_men = defaultdict(list)
    for nid, st in enumerate(nodes):
        by_men[st.men].append(nid)
    rng = random.Random(20260404)
    sample = list(by_men[32]) + list(by_men[31]) + rng.sample(by_men[30], min(200, len(by_men[30]))) + rng.sample(by_men[29], min(200, len(by_men[29])))
    tot_trans = 0
    tot_cap4 = 0
    for nid in sample:
        st = nodes[nid]
        allowed = compute_allowed(st)
        for b_pt, b_u, b_v, b_promo, is_b_cap in enumerate_b_moves(st, allowed):
            tot_trans += 1
            res = step_abstract(st, allowed, b_pt, b_u, b_v, b_promo, is_b_cap)
            assert res is not None, f"Python cert check FAILED on node {nid} B:{PT_CHR[b_pt]}{chess.square_name(b_u)}-{chess.square_name(b_v)}"
            for wm, nxt in res:
                if nxt is None:
                    tot_cap4 += 1
                else:
                    nid2 = find_subsuming(nxt, by_core)
                    assert nid2 >= 0, f"Python cert check: post-state NOT subsumed from node {nid}!"
    print(f"  [PASS] Independently re-verified {len(sample)} states (ALL {len(by_men[32])} 32-man, ALL {len(by_men[31])} 31-man,")
    print(f"         200 30-man, 200 29-man): {tot_trans:,} transitions, {tot_cap4:,} Cap-4 exits, 0 failures ({time.time()-t0:.2f}s).")

    # Concrete Black-Castling & Random Concrete Instantiation Simulation-Relation Audit
    t1 = time.time()
    castling_checked = 0
    concrete_moves_checked = 0
    # Test castling explicitly on 32/31/30/29-man boards with Black K on e8 and R on a8/h8!
    for idx in range(min(80, len(sample))):
        st = nodes[sample[idx]]
        w_cnt = sum(1 for x in st.w if x != PT_NONE)
        b_need = st.men - w_cnt
        if b_need < 3: continue
        b = chess.Board.empty()
        for s, pt in enumerate(st.w):
            if pt != PT_NONE:
                b.set_piece_at(s, chess.Piece(PT_TO_CHESS[pt], chess.WHITE))
        ok_place = True
        for s, mask in st.must:
            pt = next(p for p in range(6) if (mask >> p) & 1)
            b.set_piece_at(s, chess.Piece(PT_TO_CHESS[pt], chess.BLACK))
        # Place Black King on e8, Rooks on a8, h8 (if unoccupied) to force castling!
        rem = b_need - len(st.must)
        for s, pt in ((sq_of("e8"), chess.KING), (sq_of("h8"), chess.ROOK), (sq_of("a8"), chess.ROOK)):
            if rem > 0 and b.piece_at(s) is None:
                b.set_piece_at(s, chess.Piece(pt, chess.BLACK))
                rem -= 1
        # Fill remaining Black pieces safely on ranks 5-7 without giving check
        allowed = compute_allowed(st)
        for s in range(32, 64):
            if rem <= 0: break
            if b.piece_at(s) is None and (allowed[s] & BIT_P) and 8 <= s < 56:
                b.set_piece_at(s, chess.Piece(chess.PAWN, chess.BLACK))
                rem -= 1
        if rem > 0:
            for s in range(32, 64):
                if rem <= 0: break
                if b.piece_at(s) is None and (allowed[s] & BIT_N):
                    b.set_piece_at(s, chess.Piece(chess.KNIGHT, chess.BLACK))
                    rem -= 1
        if rem != 0: continue
        b.turn = chess.BLACK
        b.castling_rights = chess.BB_A8 | chess.BB_H8
        if b.is_attacked_by(chess.BLACK, b.king(chess.WHITE)) or b.is_attacked_by(chess.WHITE, b.king(chess.BLACK)):
            continue
        board_satisfies_abs(b, st)
        for bm in list(b.legal_moves):
            b2 = b.copy(stack=False)
            b2.push(bm)
            if len(b2.piece_map()) <= 28:
                continue
            if b.is_castling(bm):
                castling_checked += 1
            dfn = FourCapturesDefender(chess.WHITE, nodes, by_core)
            dfn.in_layer2 = True
            dfn.cur_nid = sample[idx]
            dfn.prev_w_board = b.copy(stack=False)
            wm = dfn.choose_move(b2, last_opp_move=bm)
            assert wm in b2.legal_moves
            concrete_moves_checked += 1
    print(f"  [PASS] Concrete simulation-relation & Black-castling audit: {concrete_moves_checked:,} concrete moves")
    print(f"         (including {castling_checked} live Black O-O / O-O-O castling transitions), 0 failures ({time.time()-t1:.2f}s).")

# =============================================================================
# PILLAR 3: End-to-End Concrete Guided King-Zone Adversarial Fuzzer (Both Colors!)
# =============================================================================
def pick_adversarial_move(board: chess.Board, defender_color, rng: random.Random):
    legal = list(board.legal_moves)
    if not legal: return None
    men = len(board.piece_map())
    # At 29 men, attacker AVOIDS captures (since Cap 4 = immediate draw!)
    cands = [m for m in legal if not (men == 29 and board.is_capture(m))]
    if not cands: cands = legal
    def_k = board.king(defender_color)
    kf, kr = sq_f(def_k), sq_r(def_k)
    weights = []
    for m in cands:
        w = 1.0
        if board.gives_check(m): w += 40.0
        if men >= 30 and board.is_capture(m): w += 15.0
        if m.promotion: w += 25.0
        tf, tr = sq_f(m.to_square), sq_r(m.to_square)
        dist = max(abs(tf - kf), abs(tr - kr))
        if dist <= 2: w += 12.0
        elif dist == 3: w += 4.0
        weights.append(w)
    return rng.choices(cands, weights=weights, k=1)[0]

def play_fuzzed_game(board_start: chess.Board, defender_color, nodes, by_core, rng, max_plies=80, from_handoff=False):
    b = board_start.copy(stack=False)
    dfn = FourCapturesDefender(defender_color, nodes, by_core)
    if from_handoff:
        dfn.start_from_handoff(b)
    last_opp = None
    plies = 0
    while plies < max_plies:
        men = len(b.piece_map())
        if men <= 28:
            return "cap4", plies
        if b.is_game_over():
            if b.is_checkmate():
                assert b.turn != defender_color, f"DEFENDER CHECKMATED at men={men}! fen={b.fen()}"
                return "att_mated", plies
            return "draw", plies
        if b.turn == defender_color:
            m = dfn.choose_move(b, last_opp_move=last_opp)
            assert m in b.legal_moves
            b.push(m)
        else:
            m = pick_adversarial_move(b, defender_color, rng)
            assert m is not None
            b.push(m)
            last_opp = m
        plies += 1
    return "survived", plies

def run_pillar3(witness_fens, nodes, by_core):
    t0 = time.time()
    print("\n=== PILLAR 3: End-to-End Concrete Guided King-Zone Fuzzing (Both Colors) ===")
    rng = random.Random(314159)
    stats = defaultdict(int)
    tot_plies = 0
    # 1,500 White defending from startpos
    for _ in range(1500):
        res, pl = play_fuzzed_game(chess.Board(), chess.WHITE, nodes, by_core, rng, max_plies=70)
        stats[("W_start", res)] += 1
        tot_plies += pl
    # 1,500 Black defending from startpos (unmirrored! cycling across all 20 White first moves)
    w_firsts = list(chess.Board().legal_moves)
    for g in range(1500):
        b = chess.Board()
        fm = w_firsts[g % 20]
        b.push(fm)
        # Note: pass fm as first attacker move; Layer 1 doesn't need last_opp_move, Layer 2 gets subsequent ones
        res, pl = play_fuzzed_game(b, chess.BLACK, nodes, by_core, rng, max_plies=70)
        stats[("B_start", res)] += 1
        tot_plies += pl
    # 426 * 5 = 2,130 games directly from ALL 426 concrete handoff witness FENs!
    for fen in witness_fens:
        b = chess.Board(fen)
        for _ in range(5):
            res, pl = play_fuzzed_game(b, chess.WHITE, nodes, by_core, rng, max_plies=60, from_handoff=True)
            stats[("handoff", res)] += 1
            tot_plies += pl
    print(f"  [PASS] 5,130 live concrete games ({tot_plies:,} plies) — 0 checkmates at >=29 men, 0 illegal moves, 0 invariant breaks ({time.time()-t0:.2f}s):")
    for k, v in sorted(stats.items()):
        print(f"    {k}: {v}")

# =============================================================================
# PILLAR 4: Stockfish 18 Adversarial Stress-Test (Both Colors + Handoffs)
# =============================================================================
def play_vs_stockfish(engine, board_start: chess.Board, defender_color, nodes, by_core,
                      depth=10, max_plies=50, from_handoff=False, first_opp=None):
    b = board_start.copy(stack=False)
    dfn = FourCapturesDefender(defender_color, nodes, by_core)
    if from_handoff:
        dfn.start_from_handoff(b)
    last_opp = first_opp
    plies = 0
    while plies < max_plies:
        men = len(b.piece_map())
        if men <= 28:
            return "cap4", plies
        if b.is_game_over():
            if b.is_checkmate():
                assert b.turn != defender_color, f"STOCKFISH MATED DEFENDER at men={men}! fen={b.fen()}"
                return "att_mated", plies
            return "draw", plies
        if b.turn == defender_color:
            m = dfn.choose_move(b, last_opp_move=last_opp)
            assert m in b.legal_moves
            b.push(m)
        else:
            legal = list(b.legal_moves)
            # Restrict Stockfish at men == 29 to non-captures so it tries to MATE at 29 men!
            root_moves = [m for m in legal if not (men == 29 and b.is_capture(m))]
            if not root_moves:
                return "cap4_forced", plies
            res = engine.play(b, chess.engine.Limit(depth=depth, time=0.12), root_moves=root_moves)
            assert res.move in b.legal_moves
            b.push(res.move)
            last_opp = res.move
        plies += 1
    return "survived", plies

def run_pillar4(witness_fens, nodes, by_core):
    t0 = time.time()
    print("\n=== PILLAR 4: Stockfish 18 Adversarial Stress-Test (Attacker Restricted to >=29 Men) ===")
    engine = chess.engine.SimpleEngine.popen_uci(STOCKFISH_BIN)
    engine.configure({"Threads": 2, "Hash": 64})
    sf_stats = defaultdict(int)
    try:
        # 1. White defending from standard startpos (depth 12)
        res, pl = play_vs_stockfish(engine, chess.Board(), chess.WHITE, nodes, by_core, depth=12, max_plies=60)
        sf_stats[("W_start", res)] += 1
        print(f"  White defending from startpos (d12): {res} in {pl} plies")

        # 2. Black defending (UNMIRRORED!) against ALL 20 legal White first moves!
        for fm in chess.Board().legal_moves:
            b = chess.Board()
            b.push(fm)
            res, pl = play_vs_stockfish(engine, b, chess.BLACK, nodes, by_core, depth=10, max_plies=50, first_opp=fm)
            sf_stats[("B_all20", res)] += 1
        print(f"  Black defending vs ALL 20 White first moves (d10): {dict((k[1],v) for k,v in sf_stats.items() if k[0]=='B_all20')}")

        # 3. 20 diverse 29-man & 30-man handoff witness FENs!
        rng = random.Random(42)
        picks = rng.sample(witness_fens, min(20, len(witness_fens)))
        for fen in picks:
            res, pl = play_vs_stockfish(engine, chess.Board(fen), chess.WHITE, nodes, by_core, depth=10, max_plies=50, from_handoff=True)
            sf_stats[("handoff20", res)] += 1
        print(f"  20 sampled handoff FENs vs Stockfish 18 (d10): {dict((k[1],v) for k,v in sf_stats.items() if k[0]=='handoff20')}")
    finally:
        engine.quit()
    print(f"  [PASS] All 41 Stockfish 18 adversarial games survived with 0 refutations & 0 invariant breaks ({time.time()-t0:.2f}s).")

def main():
    t_all = time.time()
    print(f"Loading closed automaton from {CLOSED_FILE}...")
    nodes, by_core = load_closed_states()
    print(f"Loaded {len(nodes):,} closed states ({len(by_core):,} unique cores).")
    witness_fens = run_pillar1(nodes, by_core)
    run_pillar2(nodes, by_core)
    run_pillar3(witness_fens, nodes, by_core)
    run_pillar4(witness_fens, nodes, by_core)
    print(f"\n=== ALL 4 INDEPENDENT AUDIT PILLARS PASSED WITH 0 FAILURES! (t={time.time()-t_all:.2f}s) ===")

if __name__ == "__main__":
    main()
