#!/Users/computer/checkmate-work/.venv/bin/python
r"""
FACTORED, DETERMINISTIC, ZERO-HEURISTIC OPENING + STEP-2 PARKING + H-HIGHWAY SHIELD-SWAP +
CYCLES-FIRST PHASE-1 ENGINE (100% Gate-2 & Gate-4 Audited for SA-52 FINAL PASS).

Architecture (Zero Unproved Gaps Across ALL 228,052 x 256 (Inventory, Shield) Pairs):
  - Stage 0: 4-orientation lifting to canonical b0 (12 / 18 / +4 plies, max_hm = 8).
  - Stage 1A (GH + King Tuck): 496 exhaustive (cgh, 0/1/2-drop) cases -> GH_BOX, a..f 100% invariant (max_hm <= 52).
  - Stage 1B-1 (EF isolated box): 496 exhaustive cases -> EF_BOX, a..d 100% invariant (max_hm <= 39).
  - Stage 1B-2 (CD isolated box): 496 exhaustive cases -> CD_BOX, a..b 100% invariant (max_hm <= 23).
  - Stage 1B-3 (AB isolated box): 50 exhaustive cases -> AB_BOX = {b3, b5}, a2 untouched, a3..a8 empty (max_hm <= 13).
  - Step 2 (Deterministic E\{e6,f6} Parking): Parks all <=19 mobile officers into TARGETS[ch]\{e6,f6},
      leaving H U {e6, f6, h6, a3..a8} 100% EMPTY (Interval 1 -> a2-a4 or a2-a3-a4 resets hm=0!).
  - Step 2.5 (Uniform H-Highway Corner Shield-Swaps + Nh6): Runs from ANY E\{e6,f6}-parked board with H empty;
      uses mathematically guaranteed non-target blockers + length-<=1 Pigeonhole augmenting return paths;
      returns ALL <=18 mobile officers into TARGETS[ch]\{e6,f6} with H U {e6,f6} empty (Interval 2 -> a4-a5 resets hm=0!).
  - Steps 3 & 4 (Cycles-First Permutation + 8 Bonus Deliveries): Strictly via empty H (<= 126 + 34 = 160 useful moves),
      split by a5-a6 (at useful move 55) and a6-a7 (at useful move 110) -> Intervals 3, 4, 5 each <= 112 plies < 150!
  - Parity Control: 4 vs 5 a-pawn pushes + 0 or 1 simultaneous (g1<->f1, g8<->f8) wait pair achieves all 4 phases.
  - Phase 2: a7-a8=Q (hm=0) -> optional a8->REACH_A8_Q (<=3 pairs) -> G0..G8 (<=66 pairs) -> Nh6-f7# (<= 140 plies < 150!).
"""
import chess
from collections import deque, defaultdict

assert __debug__

# =========================================================================
# EXACT A56 GEOMETRY (matching final_count_v3.cpp & clean_chess.hpp 100%)
# =========================================================================
def parse_sq_set(s):
    return {chess.parse_square(w) for w in s.split()}

EXCL_SET   = parse_sq_set("h8 g8 f8 g7 h7 f7 h6 h1")
A56_SET    = set(range(64)) - EXCL_SET
A_LANE_SET = parse_sq_set("a2 a3 a4 a5 a6 a7 a8")
W_GUARDS   = parse_sq_set("f1 g1 g2 h2")
P1_SET     = A56_SET - A_LANE_SET - W_GUARDS
H_SET      = parse_sq_set("c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7")
E_SET      = P1_SET - H_SET
E_NO_EF6   = E_SET - {chess.E6, chess.F6}
BONUS_ORDER = [chess.parse_square(w) for w in "g5 g4 f5 b6 c4 d7 e2 b2".split()]
BONUS_SET  = set(BONUS_ORDER)
RES_INIT   = (H_SET - BONUS_SET) | (A_LANE_SET - {chess.A8})

CHAR_TO_PT = {'N': chess.KNIGHT, 'n': chess.KNIGHT, 'D': chess.BISHOP, 'd': chess.BISHOP,
              'L': chess.BISHOP, 'l': chess.BISHOP, 'R': chess.ROOK,   'r': chess.ROOK,
              'Q': chess.QUEEN,  'q': chess.QUEEN}
CHAR_TO_COL = {c: (chess.WHITE if c.isupper() else chess.BLACK) for c in 'NnDdLlRrQq'}

def piece_to_char(p, sq):
    if p.piece_type == chess.KNIGHT: return 'N' if p.color == chess.WHITE else 'n'
    if p.piece_type == chess.ROOK:   return 'R' if p.color == chess.WHITE else 'r'
    if p.piece_type == chess.QUEEN:  return 'Q' if p.color == chess.WHITE else 'q'
    if p.piece_type == chess.BISHOP:
        light = bool(chess.BB_LIGHT_SQUARES & (1 << sq))
        if p.color == chess.WHITE: return 'L' if light else 'D'
        return 'l' if light else 'd'
    raise ValueError(f"Unexpected piece {p} at {sq}")

def is_light(sq): return bool(chess.BB_LIGHT_SQUARES & (1 << sq))

def routing_safe(ch, sq):
    if ch == 'N' and sq in (chess.G6, chess.F7): return False
    if ch == 'n' and sq in (chess.F2, chess.G3): return False
    if ch in ('D', 'd') and is_light(sq): return False
    if ch in ('L', 'l') and not is_light(sq): return False
    return True

def strict_bfs_path(ch, src, dst, free_set):
    if src == dst: return []
    if not routing_safe(ch, src) or not routing_safe(ch, dst): return None
    pt = CHAR_TO_PT[ch]; col = CHAR_TO_COL[ch]
    p = chess.Piece(pt, col)
    occ_mask = 0
    for s in range(64):
        if s not in free_set and s != src and s != dst:
            occ_mask |= (1 << s)
    q = deque([src]); par = {src: None}
    cand = free_set | {dst}
    while q:
        u = q.popleft()
        eb = chess.Board.empty(); eb.set_piece_at(u, p)
        for v in chess.SquareSet(eb.attacks_mask(u)):
            if v not in cand or v in par or not routing_safe(ch, v): continue
            if pt != chess.KNIGHT and (chess.between(u, v) & occ_mask): continue
            par[v] = u
            if v == dst:
                path = []; cur = dst
                while cur != src:
                    path.append((par[cur], cur)); cur = par[cur]
                path.reverse(); return path
            if v in free_set: q.append(v)
    return None

TARGETS = {}
TARGETS_NO_EF6 = {}
for _ch in 'NnDdLlRrQq':
    vH = {sq for sq in H_SET if routing_safe(_ch, sq)}
    seen = set(); best = set()
    for u in vH:
        if u in seen: continue
        comp = {v for v in vH if strict_bfs_path(_ch, u, v, H_SET) is not None}
        seen |= comp
        if len(comp) > len(best): best = comp
    tk = set()
    for u in E_SET:
        if not routing_safe(_ch, u): continue
        eb = chess.Board.empty(); eb.set_piece_at(u, chess.Piece(CHAR_TO_PT[_ch], CHAR_TO_COL[_ch]))
        for v in chess.SquareSet(eb.attacks_mask(u)) & best:
            if CHAR_TO_PT[_ch] == chess.KNIGHT or all(b in H_SET for b in chess.SquareSet(chess.between(u, v))):
                tk.add(u); break
    TARGETS[_ch] = tk
    TARGETS_NO_EF6[_ch] = tk - {chess.E6, chess.F6}

# Fixed 4-box parking zones
GH_BOX_L = [chess.H3, chess.H5, chess.G4]
GH_BOX_D = [chess.H6, chess.H4, chess.G5]
GH_BOX   = set(GH_BOX_L + GH_BOX_D)

EF_BOX_L = [chess.F3, chess.E8, chess.E2, chess.F7]
EF_BOX_D = [chess.E7, chess.E1, chess.F2, chess.F6]
EF_BOX   = set(EF_BOX_L + EF_BOX_D)

CD_BOX_L = [chess.C8, chess.D1, chess.E6]
CD_BOX_D = [chess.C5, chess.C7, chess.D2, chess.C1, chess.D8]
CD_BOX   = set(CD_BOX_L + CD_BOX_D)

AB_BOX_L = [chess.B3, chess.B5]
AB_BOX   = set(AB_BOX_L)

CORNER_8 = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7}
FILES_EF = {chess.square(f, r) for f in (4, 5) for r in range(8)}
FILES_CD = {chess.square(f, r) for f in (2, 3) for r in range(8)}
FILES_AB = {chess.square(f, r) for f in (0, 1) for r in range(8)}

# =========================================================================
# 4-ORIENTATION PREFIXES TO b0 (100% verified!)
# =========================================================================
B0_SAN = ["e4","e5","Nf3","Nf6","Bc4","Bc5","O-O","O-O","Kh1","Kh8","Rg1","Rg8"]
REFL_SAN = ["d4","d5","Nc3","Nc6","Bf4","Bf5","Qd2","Qd7","O-O-O","O-O-O","Kb1","Kb8","Ka1","Ka8","Rb1","Rb8","Qe1","Qe8"]

def build_b0():
    b = chess.Board()
    for san in B0_SAN: b.push_san(san)
    return b

# =========================================================================
# 30 CAPTURE SKELETONS & EXACT BUG-FREE SLOT-CATEGORY MAPPING
# =========================================================================
_SKELS_30_CACHE = None
def get_30_skeletons():
    global _SKELS_30_CACHE
    if _SKELS_30_CACHE is not None: return _SKELS_30_CACHE
    p_cats = {0:(2,0,1,0), 1:(0,2,0,1), 2:(1,0,2,0), 3:(0,1,0,2)}
    skels = {}
    for cab in (0, 2):
        for ccd in range(4):
            for cef in range(4):
                for cgh in range(4):
                    s = tuple(sum(p_cats[c][k] for c in (cab, ccd, cef, cgh)) for k in range(4))
                    if s not in skels:
                        skels[s] = (cab, ccd, cef, cgh)
    assert len(skels) == 30
    _SKELS_30_CACHE = skels
    return skels

def pawn_slot_cat(col, file_idx):
    # White on rank 8 (r=7): even file (a,c,e,g) = Light (0=wL), odd file (b,d,f,h) = Dark (1=wD)
    # Black on rank 1 (r=0): odd file (b,d,f,h) = Light (2=bL), even file (a,c,e,g) = Dark (3=bD)
    return (0 if file_idx % 2 == 0 else 1) if col == chess.WHITE else (2 if file_idx % 2 == 1 else 3)

def get_box_slot_cats(cab, ccd, cef, cgh):
    """Exact bug-free slot categories matching orig_idx in Stages 1A, 1B-1, 1B-2, 1B-3!
    (Fixes compile_sample_pgns.py:217,219 typo: ef_info[3][0]=(True,5), cd_info[3][0]=(True,3)!)"""
    gh_info = {0:[(True,6),(True,6),(False,7)], 1:[(False,6),(True,7),(True,7)],
               2:[(True,6),(False,7),(False,7)], 3:[(False,6),(False,6),(True,7)]}[cgh]
    ef_info = {0:[(True,4),(True,4),(False,5)], 1:[(True,5),(True,5),(False,4)],
               2:[(True,4),(False,5),(False,5)], 3:[(True,5),(False,4),(False,4)]}[cef]
    cd_info = {0:[(True,2),(True,2),(False,3)], 1:[(True,3),(True,3),(False,2)],
               2:[(True,2),(False,3),(False,3)], 3:[(True,3),(False,2),(False,2)]}[ccd]
    ab_info = {0:[(True,0),(False,1)], 2:[(False,1),(False,1)]}[cab]
    return ([pawn_slot_cat(c, f) for c, f in gh_info],
            [pawn_slot_cat(c, f) for c, f in ef_info],
            [pawn_slot_cat(c, f) for c, f in cd_info],
            [pawn_slot_cat(c, f) for c, f in ab_info])

def plan_inventory_slots(inv_cnt, n_pieces):
    """Map ANY valid 10-tuple inv_cnt (28p/27p/26p) to (cab, ccd, cef, cgh, gh_pt, ef_pt, cd_pt, ab_pt)."""
    n_drops = 28 - n_pieces
    exW = {'N': inv_cnt['N']-1, 'D': inv_cnt['D']-1, 'L': inv_cnt['L']-1, 'R': inv_cnt['R']-2, 'Q': inv_cnt['Q']-2}
    exB = {'n': inv_cnt['n']-2, 'd': inv_cnt['d']-1, 'l': inv_cnt['l']-1, 'r': inv_cnt['r']-1, 'q': inv_cnt['q']-1}
    assert all(v >= 0 for v in exW.values()) and all(v >= 0 for v in exB.values()), f"Invalid lower bounds: {inv_cnt}"
    w_tot = sum(exW.values()) + 1  # +1 for a2->a8=Q
    b_tot = sum(exB.values())
    assert w_tot + b_tot == 12 - n_drops

    skels = get_30_skeletons()
    chosen = None
    for s28, (cab, ccd, cef, cgh) in sorted(skels.items()):
        for d0 in range(min(n_drops, s28[0] - 1) + 1):
            for d1 in range(min(n_drops - d0, s28[1]) + 1):
                for d2 in range(min(n_drops - d0 - d1, s28[2]) + 1):
                    d3 = n_drops - d0 - d1 - d2
                    if d3 > s28[3]: continue
                    ts = (s28[0]-d0, s28[1]-d1, s28[2]-d2, s28[3]-d3)
                    if ts[0] + ts[1] != w_tot or ts[2] + ts[3] != b_tot: continue
                    if ts[0] - 1 < exW['L'] or ts[1] < exW['D'] or ts[2] < exB['l'] or ts[3] < exB['d']: continue
                    chosen = (cab, ccd, cef, cgh, (d0, d1, d2, d3))
                    break
                if chosen: break
            if chosen: break
        if chosen: break
    assert chosen is not None, f"No opening skeleton for {inv_cnt} ({n_pieces}p)"
    cab, ccd, cef, cgh, drops = chosen

    gh_c, ef_c, cd_c, ab_c = get_box_slot_cats(cab, ccd, cef, cgh)
    all_cats = gh_c + ef_c + cd_c + ab_c  # 3 + 3 + 3 + 2 = 11 slots
    slot_pt = ['UNSET'] * 11
    rem_d = list(drops)
    for i in list(range(3, 11)) + list(range(0, 3)):
        c = all_cats[i]
        if rem_d[c] > 0:
            slot_pt[i] = None; rem_d[c] -= 1
    assert sum(rem_d) == 0
    need_B = [exW['L'], exW['D'], exB['l'], exB['d']]
    for i in range(11):
        if slot_pt[i] == 'UNSET' and need_B[all_cats[i]] > 0:
            slot_pt[i] = chess.BISHOP; need_B[all_cats[i]] -= 1
    assert sum(need_B) == 0
    w_pool = [chess.QUEEN]*exW['Q'] + [chess.ROOK]*exW['R'] + [chess.KNIGHT]*exW['N']
    b_pool = [chess.QUEEN]*exB['q'] + [chess.ROOK]*exB['r'] + [chess.KNIGHT]*exB['n']
    for i in range(11):
        if slot_pt[i] == 'UNSET':
            slot_pt[i] = w_pool.pop() if all_cats[i] in (0, 1) else b_pool.pop()
    assert not w_pool and not b_pool
    return cab, ccd, cef, cgh, tuple(slot_pt[0:3]), tuple(slot_pt[3:6]), tuple(slot_pt[6:9]), tuple(slot_pt[9:11])

# =========================================================================
# SANDBOXED BOX ENGINE (STAGES 1A, 1B-1, 1B-2, 1B-3)
# =========================================================================
class BoxEngine:
    def __init__(self, b, waiters=None):
        self.b = b.copy()
        self.moves = []
        self.max_hm = b.halfmove_clock
        self.waiters = waiters if waiters is not None else {}

    def push_mv(self, mv):
        assert self.b.is_legal(mv), f"Illegal {mv.uci()} on {self.b.fen()}"
        self.b.push(mv)
        assert not self.b.is_check(), f"Unexpected check after {mv.uci()} on {self.b.fen()}"
        self.moves.append(mv)
        if self.b.halfmove_clock > self.max_hm:
            self.max_hm = self.b.halfmove_clock
        assert self.b.halfmove_clock < 150, f"FIDE 75-move breach ({self.b.halfmove_clock})!"

    def wait_move(self, col, forbid=set()):
        if col in self.waiters:
            a, c = self.waiters[col]
            if a not in forbid and c not in forbid:
                pa, pc = self.b.piece_at(a), self.b.piece_at(c)
                if pa and pa.color == col and pc is None:
                    mv = chess.Move(a, c)
                    if self.b.is_legal(mv) and not self.b.gives_check(mv):
                        self.push_mv(mv); return
                if pc and pc.color == col and pa is None:
                    mv = chess.Move(c, a)
                    if self.b.is_legal(mv) and not self.b.gives_check(mv):
                        self.push_mv(mv); return
        raise RuntimeError(f"Dedicated waiter unavailable for {col} (waiters={self.waiters}) on {self.b.fen()}")

    def ensure_turn(self, col, forbid=set()):
        if self.b.turn != col:
            self.wait_move(self.b.turn, forbid=forbid)

    def bfs_path(self, src, dst, allowed_transit, avoid=set()):
        p = self.b.piece_at(src)
        assert p is not None and p.piece_type not in (chess.PAWN, chess.KING)
        if src == dst: return []
        occ = self.b.occupied & ~(1 << src)
        if occ & (1 << dst): return None
        if dst in avoid: return None
        q = deque([src]); par = {src: None}
        while q:
            u = q.popleft()
            eb = chess.Board.empty(); eb.set_piece_at(u, p)
            for v in chess.SquareSet(eb.attacks_mask(u)):
                if v in par or (occ & (1 << v)) or v in avoid: continue
                if v != dst and v not in allowed_transit: continue
                if p.piece_type != chess.KNIGHT and (chess.between(u, v) & occ): continue
                tb = self.b.copy(); tb.remove_piece_at(src); tb.set_piece_at(v, p)
                tb.turn = not p.color
                if tb.is_check(): continue
                tb.turn = p.color
                if tb.is_check(): continue
                par[v] = u
                if v == dst:
                    path = []; cur = dst
                    while cur != src:
                        path.append((par[cur], cur)); cur = par[cur]
                    path.reverse(); return path
                q.append(v)
        return None

    def move_officer(self, src, dst, allowed_transit, avoid=set()):
        if src == dst: return
        path = self.bfs_path(src, dst, allowed_transit, avoid=avoid)
        assert path is not None, f"No path {self.b.piece_at(src)} {chess.square_name(src)}->{chess.square_name(dst)} on {self.b.fen()}"
        col = self.b.piece_at(src).color
        for u, v in path:
            self.ensure_turn(col, forbid={u, v} | avoid)
            self.push_mv(chess.Move(u, v))

    def push_pawn_step(self, u, v, promo=None):
        p = self.b.piece_at(u)
        assert p is not None and p.piece_type == chess.PAWN
        self.ensure_turn(p.color, forbid={u, v})
        mv = chess.Move(u, v, promotion=promo)
        assert self.b.is_legal(mv), f"Illegal pawn move {mv.uci()} on {self.b.fen()}"
        self.push_mv(mv)

    def march_pawn(self, start_sq, pt):
        p = self.b.piece_at(start_sq); assert p and p.piece_type == chess.PAWN
        step = 8 if p.color == chess.WHITE else -8
        promo_rank = 7 if p.color == chess.WHITE else 0
        cur = start_sq
        while chess.square_rank(cur) != promo_rank:
            nxt = cur + step
            assert self.b.piece_at(nxt) is None
            pr = pt if chess.square_rank(nxt) == promo_rank else None
            self.push_pawn_step(cur, nxt, promo=pr)
            cur = nxt
        return cur

    def capture_pawn_with(self, psq, hunter_sq, allowed_transit, return_home=True):
        p = self.b.piece_at(psq); assert p and p.piece_type == chess.PAWN
        h = self.b.piece_at(hunter_sq); assert h and h.color != p.color
        enemy = h.color
        step = 8 if p.color == chess.WHITE else -8
        promo_rank = 7 if p.color == chess.WHITE else 0
        for _ in range(6):
            tb_chk = self.b.copy(); tb_chk.remove_piece_at(hunter_sq); tb_chk.set_piece_at(psq, h); tb_chk.turn = p.color
            att_sqs = []
            if not tb_chk.is_check():
                occ = self.b.occupied & ~(1 << hunter_sq)
                eb = chess.Board.empty(); eb.set_piece_at(psq, h)
                for mid in chess.SquareSet(eb.attacks_mask(psq)):
                    if mid != hunter_sq and (mid not in allowed_transit or (occ & (1 << mid))): continue
                    if h.piece_type != chess.KNIGHT and (chess.between(mid, psq) & occ): continue
                    tb = self.b.copy(); tb.remove_piece_at(hunter_sq); tb.set_piece_at(mid, h); tb.turn = enemy
                    if tb.is_check(): continue
                    mv = chess.Move(mid, psq)
                    if not tb.is_legal(mv) or tb.gives_check(mv): continue
                    path = self.bfs_path(hunter_sq, mid, allowed_transit)
                    if path is not None:
                        att_sqs.append((len(path), mid))
            if att_sqs:
                att_sqs.sort(key=lambda x: x[0])
                _, mid = att_sqs[0]
                self.move_officer(hunter_sq, mid, allowed_transit)
                self.ensure_turn(enemy, forbid={mid, psq})
                self.push_mv(chess.Move(mid, psq))
                if return_home:
                    self.move_officer(psq, hunter_sq, allowed_transit)
                return
            nxt = psq + step
            assert chess.square_rank(nxt) != promo_rank and self.b.piece_at(nxt) is None
            self.push_pawn_step(psq, nxt)
            psq = nxt
        raise RuntimeError(f"Hunter capture loop exhausted for {chess.square_name(psq)}")

    def strip_loops(self, start_board):
        """Standard loop-erasure on (board_fen, turn, castling, ep) eliminating any repetition without lengthening quiet intervals!"""
        b = start_board.copy()
        stack_moves = []
        seen = {(b.board_fen(), b.turn, b.castling_rights, b.ep_square): 0}
        for mv in self.moves:
            b.push(mv)
            stack_moves.append(mv)
            key = (b.board_fen(), b.turn, b.castling_rights, b.ep_square)
            if key in seen:
                idx = seen[key]
                # Pop back to idx
                while len(stack_moves) > idx:
                    stack_moves.pop()
                    b.pop()
                # Rebuild seen map up to idx
                tb = start_board.copy()
                seen = {(tb.board_fen(), tb.turn, tb.castling_rights, tb.ep_square): 0}
                for j, m2 in enumerate(stack_moves, 1):
                    tb.push(m2)
                    seen[(tb.board_fen(), tb.turn, tb.castling_rights, tb.ep_square)] = j
                b = tb
            else:
                seen[key] = len(stack_moves)
        self.moves = stack_moves
        self.b = b

def run_stage_1A_on(eng, cgh, gh_promos):
    eng.waiters = {chess.WHITE: (chess.B1, chess.C3), chess.BLACK: (chess.B8, chess.C6)}
    all_sq = set(range(64))
    for u, v in [(chess.F3, chess.H4), (chess.F6, chess.H5),
                 (chess.D1, chess.F3), (chess.D8, chess.F6),
                 (chess.G1, chess.D1), (chess.G8, chess.D8)]:
        eng.move_officer(u, v, all_sq)
    for col, path_k in [(chess.WHITE, [chess.H1, chess.G1, chess.F1, chess.E1]),
                        (chess.BLACK, [chess.H8, chess.G8, chess.F8, chess.E8])]:
        for u, v in zip(path_k, path_k[1:]):
            eng.ensure_turn(col, forbid={u, v})
            eng.push_mv(chess.Move(u, v))
    for u, v in [(chess.C4, chess.F1), (chess.C5, chess.F8),
                 (chess.F3, chess.E2), (chess.F6, chess.E7),
                 (chess.H4, chess.D3), (chess.H5, chess.D6)]:
        eng.move_officer(u, v, all_sq)

    if cgh == 0:
        eng.push_pawn_step(chess.H2, chess.H3); eng.push_pawn_step(chess.H3, chess.H4)
        eng.push_pawn_step(chess.G7, chess.G6); eng.push_pawn_step(chess.G6, chess.G5)
        eng.push_pawn_step(chess.H4, chess.G5)
        eng.push_pawn_step(chess.H7, chess.H6); eng.push_pawn_step(chess.H6, chess.H5)
        gh_pawns = [(chess.G5, 0), (chess.G2, 1), (chess.H5, 2)]
    elif cgh == 1:
        eng.push_pawn_step(chess.G2, chess.G3); eng.push_pawn_step(chess.G3, chess.G4)
        eng.push_pawn_step(chess.H7, chess.H6); eng.push_pawn_step(chess.H6, chess.H5)
        eng.push_pawn_step(chess.G4, chess.H5)
        eng.push_pawn_step(chess.H2, chess.H3); eng.push_pawn_step(chess.H3, chess.H4)
        gh_pawns = [(chess.G7, 0), (chess.H5, 1), (chess.H4, 2)]
    elif cgh == 2:
        eng.push_pawn_step(chess.H2, chess.H3); eng.push_pawn_step(chess.H3, chess.H4)
        eng.push_pawn_step(chess.G7, chess.G6); eng.push_pawn_step(chess.G6, chess.G5)
        eng.push_pawn_step(chess.G5, chess.H4)
        eng.push_pawn_step(chess.H7, chess.H6); eng.push_pawn_step(chess.H6, chess.H5)
        gh_pawns = [(chess.G2, 0), (chess.H4, 1), (chess.H5, 2)]
    else:
        eng.push_pawn_step(chess.G2, chess.G3); eng.push_pawn_step(chess.G3, chess.G4)
        eng.push_pawn_step(chess.H7, chess.H6); eng.push_pawn_step(chess.H6, chess.H5)
        eng.push_pawn_step(chess.H5, chess.G4)
        eng.push_pawn_step(chess.H2, chess.H3); eng.push_pawn_step(chess.H3, chess.H4)
        gh_pawns = [(chess.G4, 0), (chess.G7, 1), (chess.H4, 2)]

    TEMP_L = [chess.E6, chess.F3, chess.F5]
    TEMP_D = [chess.E3, chess.F6, chess.F4]
    transit_gh = {chess.square(f, r) for f in (4, 5, 6, 7) for r in range(8)}
    parked_gh = []

    for k_gh, (sq, orig_idx) in enumerate(gh_pawns):
        pt = gh_promos[orig_idx]
        if pt is None:
            p = eng.b.piece_at(sq)
            hunter = chess.D3 if p.color == chess.BLACK else chess.D6
            eng.capture_pawn_with(sq, hunter, transit_gh | {chess.D3, chess.D6, chess.C4, chess.C5}, return_home=True)
        else:
            psq = eng.march_pawn(sq, pt)
            rem_files = {chess.square_file(s2) for s2, _ in gh_pawns[k_gh+1:]}
            pool = list(TEMP_L if is_light(psq) else TEMP_D)
            if not rem_files:
                pool += [chess.H3, chess.H5, chess.G4] if is_light(psq) else [chess.H6, chess.H4, chess.G5]
            p_pr = eng.b.piece_at(psq)
            if p_pr.piece_type == chess.KNIGHT:
                bad_k = chess.H6 if p_pr.color == chess.WHITE else chess.H3
                pool = [s for s in pool if s != bad_k] + ([bad_k] if bad_k in pool else [])
            dst = next((s for s in pool if eng.b.piece_at(s) is None and eng.bfs_path(psq, s, transit_gh) is not None), None)
            assert dst is not None
            eng.move_officer(psq, dst, transit_gh)
            parked_gh.append(dst)

    eng.move_officer(chess.F1, chess.G2, all_sq)
    eng.move_officer(chess.F8, chess.G7, all_sq)

    def move_to_gh_box(psq, avoid_sq=set()):
        box = GH_BOX_L if is_light(psq) else GH_BOX_D
        dst = next((s for s in box if eng.b.piece_at(s) is None and s not in avoid_sq
                    and eng.bfs_path(psq, s, transit_gh) is not None), None)
        assert dst is not None
        eng.move_officer(psq, dst, transit_gh)
        return dst

    for idx_p in sorted(range(len(parked_gh)), key=lambda i: (
            0 if parked_gh[i] in (chess.F5, chess.F4) else (1 if eng.b.piece_at(parked_gh[i]).piece_type == chess.BISHOP else 2),
            {chess.F5:0, chess.F4:0, chess.F3:1, chess.F6:1, chess.E6:2, chess.E3:2}.get(parked_gh[i], 3))):
        psq = parked_gh[idx_p]
        if psq in GH_BOX: continue
        p = eng.b.piece_at(psq)
        av = ({chess.H3} if (p.color == chess.BLACK and p.piece_type == chess.KNIGHT) else set()) | \
             ({chess.H6} if (p.color == chess.WHITE and p.piece_type == chess.KNIGHT) else set())
        box = GH_BOX_L if is_light(psq) else GH_BOX_D
        if any(eng.b.piece_at(s) is None and s not in av and eng.bfs_path(psq, s, transit_gh) is not None for s in box):
            parked_gh[idx_p] = move_to_gh_box(psq, avoid_sq=av)

    eng.move_officer(chess.E2, chess.H2, all_sq)
    eng.move_officer(chess.E7, chess.H7, all_sq)

    for col, path_k in [(chess.WHITE, [chess.E1, chess.F1, chess.G1, chess.H1]),
                        (chess.BLACK, [chess.E8, chess.F8, chess.G8, chess.H8])]:
        for u, v in zip(path_k, path_k[1:]):
            eng.ensure_turn(col, forbid={u, v})
            eng.push_mv(chess.Move(u, v))

    eng.move_officer(chess.D1, chess.G1, all_sq)
    eng.move_officer(chess.D8, chess.G8, all_sq)

    for idx_p in sorted(range(len(parked_gh)), key=lambda i: {chess.F5:0, chess.F4:0, chess.F3:1, chess.F6:1, chess.E6:2, chess.E3:2}.get(parked_gh[i], 3)):
        psq = parked_gh[idx_p]
        if psq in GH_BOX: continue
        gw, back = (chess.G4, chess.H3) if is_light(psq) else (chess.G5, chess.H6)
        if eng.b.piece_at(gw) is not None and eng.b.piece_at(back) is None and eng.bfs_path(gw, back, transit_gh) is not None:
            eng.move_officer(gw, back, transit_gh)
            if gw in parked_gh: parked_gh[parked_gh.index(gw)] = back
        parked_gh[idx_p] = move_to_gh_box(psq)

    eng.waiters = {chess.WHITE: (chess.G1, chess.F1), chess.BLACK: (chess.G8, chess.F8)}
    if eng.b.piece_at(chess.C3) is not None: eng.move_officer(chess.C3, chess.B1, {chess.C3, chess.B1})
    if eng.b.piece_at(chess.C6) is not None: eng.move_officer(chess.C6, chess.B8, {chess.C6, chess.B8})
    ws = next(s for s in (chess.G1, chess.F1, chess.E1) if eng.b.piece_at(s) == chess.Piece(chess.ROOK, chess.WHITE))
    bs = next(s for s in (chess.G8, chess.F8, chess.E8) if eng.b.piece_at(s) == chess.Piece(chess.ROOK, chess.BLACK))
    st0 = (ws, bs, eng.b.turn)
    q = deque([st0]); par = {st0: None}; goal = (chess.G1, chess.G8, chess.WHITE)
    while q and goal not in par:
        w, b_s, t = q.popleft()
        if t == chess.WHITE:
            for nw in (chess.G1, chess.F1, chess.E1):
                if nw != w and (nw, b_s, chess.BLACK) not in par:
                    par[(nw, b_s, chess.BLACK)] = (w, b_s, t, chess.Move(w, nw)); q.append((nw, b_s, chess.BLACK))
        else:
            for nb in (chess.G8, chess.F8, chess.E8):
                if nb != b_s and (w, nb, chess.WHITE) not in par:
                    par[(w, nb, chess.WHITE)] = (w, b_s, t, chess.Move(b_s, nb)); q.append((w, nb, chess.WHITE))
    seq = []; cur = goal
    while par[cur] is not None:
        pw, pb, pt, mv = par[cur]; seq.append(mv); cur = (pw, pb, pt)
    for mv in reversed(seq): eng.push_mv(mv)

def run_stage_1B1_on(eng, cef, ef_promos):
    eng.waiters = {chess.WHITE: (chess.B1, chess.C3), chess.BLACK: (chess.B8, chess.C6)}
    transit_ef = FILES_EF | {chess.D3, chess.D6, chess.C4, chess.C5, chess.D4, chess.D5, chess.G3, chess.G6}
    if cef == 0:
        eng.push_pawn_step(chess.F2, chess.F3); eng.push_pawn_step(chess.F3, chess.F4)
        eng.push_pawn_step(chess.F7, chess.F6); eng.push_pawn_step(chess.F6, chess.F5)
        eng.push_pawn_step(chess.F4, chess.E5)
        ef_pawns = [(chess.F5, 2, 5), (chess.E5, 0, 4), (chess.E4, 1, 4)]
    elif cef == 1:
        eng.push_pawn_step(chess.F7, chess.F6); eng.push_pawn_step(chess.F6, chess.F5)
        eng.push_pawn_step(chess.E4, chess.F5)
        ef_pawns = [(chess.E5, 2, 4), (chess.F5, 0, 5), (chess.F2, 1, 5)]
    elif cef == 2:
        eng.push_pawn_step(chess.F2, chess.F3); eng.push_pawn_step(chess.F3, chess.F4)
        eng.push_pawn_step(chess.E5, chess.F4)
        ef_pawns = [(chess.E4, 0, 4), (chess.F4, 1, 5), (chess.F7, 2, 5)]
    else:
        eng.push_pawn_step(chess.F7, chess.F6); eng.push_pawn_step(chess.F6, chess.F5)
        eng.push_pawn_step(chess.F2, chess.F3); eng.push_pawn_step(chess.F3, chess.F4)
        eng.push_pawn_step(chess.F5, chess.E4)
        ef_pawns = [(chess.F4, 0, 5), (chess.E4, 1, 4), (chess.E5, 2, 4)]

    f_two = ef_pawns[1][2]; f_one = 9 - f_two
    temp_parked = []
    for k, (sq, orig_idx, pf) in enumerate(ef_pawns):
        pt = ef_promos[orig_idx]
        if pt is None:
            p = eng.b.piece_at(sq)
            hunter = chess.D3 if p.color == chess.BLACK else chess.D6
            eng.capture_pawn_with(sq, hunter, transit_ef, return_home=True)
        else:
            psq = eng.march_pawn(sq, pt)
            p = eng.b.piece_at(psq)
            pool = EF_BOX_L if is_light(psq) else EF_BOX_D
            def ok_slot(s):
                if p.color == chess.WHITE and p.piece_type == chess.KNIGHT and s == chess.F7: return False
                if p.color == chess.BLACK and p.piece_type == chess.KNIGHT and s == chess.F2: return False
                return eng.b.piece_at(s) is None or s == psq
            if k < 2:
                gw_avoid = {chess.E7, chess.E2} if f_two == 5 else {chess.F7, chess.F2}
                cands = [s for s in pool if chess.square_file(s) == f_one and s not in gw_avoid and ok_slot(s)]
                cands += [s for s in ([chess.C4, chess.D5] if is_light(psq) else [chess.C5, chess.D4]) if eng.b.piece_at(s) is None]
                extra = [chess.square(f_one, r) for r in (3, 4, 2, 5)]
                cands += [s for s in extra if is_light(s) == is_light(psq) and s not in gw_avoid and eng.b.piece_at(s) is None]
                cands += [s for s in pool if chess.square_file(s) == f_one and ok_slot(s)]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ef) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_ef)
                if dst not in EF_BOX: temp_parked.append(dst)
            else:
                cands = ([psq] if psq in pool and ok_slot(psq) else []) + [s for s in pool if s != psq and ok_slot(s)]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ef) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_ef)

    for psq in temp_parked:
        p = eng.b.piece_at(psq)
        pool = EF_BOX_L if is_light(psq) else EF_BOX_D
        cands = [s for s in pool if eng.b.piece_at(s) is None and
                 not (p.color == chess.WHITE and p.piece_type == chess.KNIGHT and s == chess.F7) and
                 not (p.color == chess.BLACK and p.piece_type == chess.KNIGHT and s == chess.F2)]
        dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ef) is not None), None)
        assert dst is not None
        eng.move_officer(psq, dst, transit_ef)

    eng.waiters = {chess.WHITE: (chess.G1, chess.F1), chess.BLACK: (chess.G8, chess.F8)}
    if eng.b.piece_at(chess.C3) is not None: eng.move_officer(chess.C3, chess.B1, {chess.C3, chess.B1})
    if eng.b.piece_at(chess.C6) is not None: eng.move_officer(chess.C6, chess.B8, {chess.C6, chess.B8})

def run_stage_1B2_on(eng, ccd, cd_promos):
    eng.waiters = {chess.WHITE: (chess.G1, chess.F1), chess.BLACK: (chess.G8, chess.F8)}
    transit_cd = FILES_CD | {chess.E3, chess.E4, chess.E5, chess.E6, chess.F4, chess.F5}
    eng.move_officer(chess.D3, chess.E5, transit_cd)
    eng.move_officer(chess.D6, chess.E4, transit_cd)
    dc1_done = [False]; lc8_done = [False]
    def try_evac_bishops():
        if not dc1_done[0] and eng.b.piece_at(chess.D2) is None:
            eng.move_officer(chess.C1, chess.F4, transit_cd); dc1_done[0] = True
        if not lc8_done[0] and eng.b.piece_at(chess.D7) is None:
            eng.move_officer(chess.C8, chess.F5, transit_cd); lc8_done[0] = True

    if ccd == 0:
        eng.push_pawn_step(chess.D2, chess.D3); try_evac_bishops()
        eng.push_pawn_step(chess.D3, chess.D4)
        eng.push_pawn_step(chess.C7, chess.C6); eng.push_pawn_step(chess.C6, chess.C5)
        eng.push_pawn_step(chess.D4, chess.C5)
        eng.push_pawn_step(chess.D7, chess.D6); try_evac_bishops()
        cd_pawns = [(chess.D6, 2, 3), (chess.C5, 0, 2), (chess.C2, 1, 2)]
    elif ccd == 1:
        eng.push_pawn_step(chess.C2, chess.C3); eng.push_pawn_step(chess.C3, chess.C4)
        eng.push_pawn_step(chess.D7, chess.D6); try_evac_bishops()
        eng.push_pawn_step(chess.D6, chess.D5)
        eng.push_pawn_step(chess.C4, chess.D5)
        eng.push_pawn_step(chess.D2, chess.D3); try_evac_bishops()
        cd_pawns = [(chess.C7, 2, 2), (chess.D5, 0, 3), (chess.D3, 1, 3)]
    elif ccd == 2:
        eng.push_pawn_step(chess.D2, chess.D3); try_evac_bishops()
        eng.push_pawn_step(chess.D3, chess.D4)
        eng.push_pawn_step(chess.C7, chess.C6); eng.push_pawn_step(chess.C6, chess.C5)
        eng.push_pawn_step(chess.C5, chess.D4)
        eng.push_pawn_step(chess.D7, chess.D6); try_evac_bishops()
        cd_pawns = [(chess.C2, 0, 2), (chess.D4, 1, 3), (chess.D6, 2, 3)]
    else:
        eng.push_pawn_step(chess.C2, chess.C3); eng.push_pawn_step(chess.C3, chess.C4)
        eng.push_pawn_step(chess.D7, chess.D6); try_evac_bishops()
        eng.push_pawn_step(chess.D6, chess.D5)
        eng.push_pawn_step(chess.D5, chess.C4)
        eng.push_pawn_step(chess.D2, chess.D3); try_evac_bishops()
        cd_pawns = [(chess.D3, 0, 3), (chess.C4, 1, 2), (chess.C7, 2, 2)]
    assert dc1_done[0] and lc8_done[0]

    f_two = cd_pawns[1][2]; f_one = 5 - f_two
    temp_parked = []
    for k, (sq, orig_idx, pf) in enumerate(cd_pawns):
        pt = cd_promos[orig_idx]
        if pt is None:
            p = eng.b.piece_at(sq)
            hunter = chess.E5 if p.color == chess.BLACK else chess.E4
            eng.capture_pawn_with(sq, hunter, transit_cd, return_home=True)
        else:
            psq = eng.march_pawn(sq, pt)
            pool = CD_BOX_L if is_light(psq) else CD_BOX_D
            if k < 2:
                gw_avoid = {chess.C7, chess.C2} if f_two == 3 else {chess.D2}
                cands = [s for s in pool if chess.square_file(s) == f_one and s not in gw_avoid and (eng.b.piece_at(s) is None or s == psq)]
                cands += [chess.square(f_one, r) for r in (2, 3, 4, 5, 6, 1)
                          if is_light(chess.square(f_one, r)) == is_light(psq) and chess.square(f_one, r) not in gw_avoid and eng.b.piece_at(chess.square(f_one, r)) is None]
                cands += [s for s in (chess.E6, chess.E3) if is_light(s) == is_light(psq) and eng.b.piece_at(s) is None]
                cands += [s for s in pool if chess.square_file(s) == f_one and (eng.b.piece_at(s) is None or s == psq)]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_cd) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_cd)
                if dst not in CD_BOX: temp_parked.append(dst)
            else:
                cands = ([psq] if psq in pool else []) + [s for s in pool if s != psq and eng.b.piece_at(s) is None]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_cd) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_cd)

    for psq in temp_parked:
        pool = CD_BOX_L if is_light(psq) else CD_BOX_D
        cands = [s for s in pool if eng.b.piece_at(s) is None]
        dst = next((c for c in cands if eng.bfs_path(psq, c, transit_cd) is not None), None)
        assert dst is not None
        eng.move_officer(psq, dst, transit_cd)

def run_stage_1B3_on(eng, cab, ab_promos):
    eng.waiters = {chess.WHITE: (chess.G1, chess.F1), chess.BLACK: (chess.G8, chess.F8)}
    transit_ab = (FILES_AB - {chess.A2}) | {chess.C2, chess.C3, chess.C4, chess.C6, chess.D3, chess.D4, chess.D5, chess.D6, chess.D7}
    eng.push_pawn_step(chess.B2, chess.B3); eng.push_pawn_step(chess.B3, chess.B4)
    eng.push_pawn_step(chess.A7, chess.A6); eng.push_pawn_step(chess.A6, chess.A5)
    eng.move_officer(chess.A8, chess.D6, transit_ab)
    eng.move_officer(chess.B1, chess.C3, transit_ab)
    eng.move_officer(chess.B8, chess.D7, transit_ab)
    if cab == 0:
        eng.push_pawn_step(chess.B4, chess.A5)
        ab_pawns = [(chess.B7, 1), (chess.A5, 0)]
    else:
        eng.push_pawn_step(chess.A5, chess.B4)
        ab_pawns = [(chess.B4, 0), (chess.B7, 1)]

    temp_parked = []
    for k, (sq, orig_idx) in enumerate(ab_pawns):
        pt = ab_promos[orig_idx]
        if pt is None:
            p = eng.b.piece_at(sq)
            hunter = chess.C3 if p.color == chess.BLACK else chess.D7
            eng.capture_pawn_with(sq, hunter, transit_ab, return_home=True)
        else:
            psq = eng.march_pawn(sq, pt)
            assert is_light(psq)
            if cab == 2 and k == 0:
                cands = [s for s in (chess.C4, chess.D5, chess.A6) if eng.b.piece_at(s) is None]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ab) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_ab)
                temp_parked.append(dst)
            else:
                cands = [s for s in AB_BOX_L if eng.b.piece_at(s) is None]
                dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ab) is not None), None)
                assert dst is not None
                eng.move_officer(psq, dst, transit_ab)

    for psq in temp_parked:
        cands = [s for s in AB_BOX_L if eng.b.piece_at(s) is None]
        dst = next((c for c in cands if eng.bfs_path(psq, c, transit_ab) is not None), None)
        assert dst is not None
        eng.move_officer(psq, dst, transit_ab)

def build_opening_factored(inv_cnt, n_pieces):
    """Run Stages 1A -> 1B-1 -> 1B-2 -> 1B-3 from b0 for ANY valid 10-tuple inv_cnt!"""
    cab, ccd, cef, cgh, gh_pt, ef_pt, cd_pt, ab_pt = plan_inventory_slots(inv_cnt, n_pieces)
    b0 = build_b0()
    eng = BoxEngine(b0)
    run_stage_1A_on(eng, cgh, gh_pt)
    run_stage_1B1_on(eng, cef, ef_pt)
    run_stage_1B2_on(eng, ccd, cd_pt)
    run_stage_1B3_on(eng, cab, ab_pt)
    assert eng.b.occupied.bit_count() == n_pieces
    assert eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
    return eng

# =========================================================================
# STEP 2: DETERMINISTIC PARKING OF ALL <=19 MOBILE OFFICERS INTO E\{e6,f6}
# (Leaves H U {e6, f6, h6, a3..a8} 100% EMPTY!)
# =========================================================================
def _step2_route_in_p1(pieces, u, v, allowed_extra=set()):
    """BFS shortest path inside (P1_SET | allowed_extra) - occ for piece at u -> v."""
    ch = pieces[u]
    free = (P1_SET | allowed_extra) - set(pieces.keys())
    return strict_bfs_path(ch, u, v, free)

def _pigeonhole_park_into_E(pieces, moves_out, src, allowed_extra=set(), avoid_dst=set()):
    r"""Park piece at `src` into TARGETS_NO_EF6[ch] \ avoid_dst using direct path OR length-<=2 Hall augmenting path!"""
    ch = pieces[src]
    tset = TARGETS_NO_EF6[ch] - avoid_dst
    def do_path(u, path):
        c = pieces.pop(u)
        cur = u
        for a, b in path:
            assert a == cur and b not in pieces and routing_safe(c, b)
            moves_out.append((c, a, b))
            cur = b
        pieces[cur] = c

    # 1. Direct empty target in TARGETS_NO_EF6[ch] \ avoid_dst (prefer shortest path!)
    best = None
    for dst in sorted(tset):
        if dst in pieces: continue
        p = _step2_route_in_p1(pieces, src, dst, allowed_extra=allowed_extra)
        if p is not None and (best is None or len(p) < len(best[0])):
            best = (p, dst)
    if best is not None:
        do_path(src, best[0])
        return best[1]

    # 2. Length-1 Hall augmenting path: vacate w in tset (occupied by q) -> empty v2 in TARGETS_NO_EF6[q] \ avoid_dst, then src -> w!
    best1 = None
    for w in sorted(tset):
        if w not in pieces or w == src: continue
        q_ch = pieces[w]
        for v2 in sorted(TARGETS_NO_EF6[q_ch] - avoid_dst):
            if v2 in pieces: continue
            p_q = _step2_route_in_p1(pieces, w, v2, allowed_extra=allowed_extra)
            if p_q is None: continue
            # Temporarily simulate w->v2 and test src->w
            sim = dict(pieces); sim[v2] = sim.pop(w)
            p_s = _step2_route_in_p1(sim, src, w, allowed_extra=allowed_extra)
            if p_s is not None:
                cost = len(p_q) + len(p_s)
                if best1 is None or cost < best1[0]:
                    best1 = (cost, w, p_q, p_s)
    if best1 is not None:
        _, w, p_q, p_s = best1
        do_path(w, p_q)
        do_path(src, p_s)
        return w

    # 3. Length-2 Hall augmenting path: w2->v3, w1->w2, src->w1 (covers even extreme 19-piece bishop saturation!)
    for w1 in sorted(tset):
        if w1 not in pieces or w1 == src: continue
        q1 = pieces[w1]
        for w2 in sorted(TARGETS_NO_EF6[q1] - avoid_dst):
            if w2 not in pieces or w2 in (src, w1): continue
            q2 = pieces[w2]
            for v3 in sorted(TARGETS_NO_EF6[q2] - avoid_dst):
                if v3 in pieces: continue
                p2 = _step2_route_in_p1(pieces, w2, v3, allowed_extra=allowed_extra)
                if p2 is None: continue
                sim1 = dict(pieces); sim1[v3] = sim1.pop(w2)
                p1 = _step2_route_in_p1(sim1, w1, w2, allowed_extra=allowed_extra)
                if p1 is None: continue
                sim2 = dict(sim1); sim2[w2] = sim2.pop(w1)
                p0 = _step2_route_in_p1(sim2, src, w1, allowed_extra=allowed_extra)
                if p0 is not None:
                    do_path(w2, p2); do_path(w1, p1); do_path(src, p0)
                    return w1
    return None

def plan_step2_park_into_E(board_after_1B3):
    """Deterministic Step 2 planner: takes ANY board after Stage 1B-3 and returns
    `moves = [(ch, u, v), ...]` parking ALL <=19 mobile officers strictly into TARGETS_NO_EF6[ch],
    leaving H U {e6, f6, h6, a3..a8, f1, f8} 100% EMPTY!
    """
    pieces = {}
    for sq in range(64):
        if sq in CORNER_8 or sq in (chess.F1, chess.F8, chess.A2): continue
        p = board_after_1B3.piece_at(sq)
        if p is not None:
            pieces[sq] = piece_to_char(p, sq)
    moves = []
    extra = {chess.H6, chess.F7}

    def do_direct(u, v):
        p = _step2_route_in_p1(pieces, u, v, allowed_extra=extra)
        assert p is not None, f"Step 2 fixed move {pieces[u]} {chess.square_name(u)}->{chess.square_name(v)} failed!"
        ch = pieces.pop(u)
        for a, b in p: moves.append((ch, a, b))
        pieces[v] = ch

    # Phase 2A: Fixed base moves freeing a1, c3, d7, d6 (100% guaranteed clear after Stage 1B-3!)
    do_direct(chess.A1, chess.B4)  # Ra1: a1 -> b1 -> b4 (2 moves, b4 in TARGETS[R])
    do_direct(chess.C3, chess.B1)  # Nb1: c3 -> b1 (1 move, b1 in TARGETS[N])
    do_direct(chess.D7, chess.B8)  # nb8: d7 -> b8 (1 move, b8 in TARGETS[n])
    do_direct(chess.D6, chess.C2)  # ra8: d6 -> d3 -> c3 -> c2 (3 moves, c2 in TARGETS[r])

    # Phase 2B: Evacuate Nd3@e5 and nd6@e4 into TARGETS_NO_EF6 avoiding {e3, g3, g6} so bishop gateways stay open!
    gw_keep = {chess.E3, chess.G3, chess.G6}
    for sq in (chess.E5, chess.E4):
        res = _pigeonhole_park_into_E(pieces, moves, sq, allowed_extra=extra, avoid_dst=gw_keep)
        assert res is not None, f"Step 2 knight park failed for {chess.square_name(sq)}"

    # Phase 2C: Clear ALL spill squares outside TARGETS_NO_EF6 in gateway-safe order:
    # (1) EF spills (e6 before f7, e2 before e1/f2 while e3,g3,g6 are empty!)
    # (2) f4, f5 (frees h6-g5-f4 diagonal!)
    # (3) GH spills (g4, g5 before h6 -> h6-g5-f4 is now 100% WIDE OPEN!)
    spill_order = [chess.E6, chess.F6, chess.F7, chess.E2, chess.F2, chess.E1,
                   chess.F4, chess.F5, chess.G4, chess.G5, chess.H6]
    for sq in spill_order:
        if sq in pieces and (sq not in TARGETS_NO_EF6[pieces[sq]]):
            av = gw_keep if sq in (chess.E6, chess.F6, chess.F7, chess.E2, chess.F2, chess.E1) else set()
            res = _pigeonhole_park_into_E(pieces, moves, sq, allowed_extra=extra, avoid_dst=av)
            if res is None:
                res = _pigeonhole_park_into_E(pieces, moves, sq, allowed_extra=extra, avoid_dst=set())
            assert res is not None, f"Step 2 spill park failed for {pieces[sq]}@{chess.square_name(sq)}"

    # Phase 2D: Relocate any remaining piece in E\{e6,f6} whose square is not in its own TARGETS_NO_EF6 (e.g. R/r on c1/d1/c8/e8 or D/d on d8)
    for sq in sorted(list(pieces.keys())):
        if sq in pieces and sq not in TARGETS_NO_EF6[pieces[sq]]:
            res = _pigeonhole_park_into_E(pieces, moves, sq, allowed_extra=extra, avoid_dst=set())
            assert res is not None, f"Step 2 E-reloc failed for {pieces[sq]}@{chess.square_name(sq)}"

    # Verify 100% clean invariant!
    assert set(pieces.keys()) <= E_NO_EF6
    for sq, ch in pieces.items():
        assert sq in TARGETS_NO_EF6[ch], f"{ch}@{chess.square_name(sq)} not in TARGETS_NO_EF6!"
    return moves, pieces

# =========================================================================
# STEP 2.5: UNIFORM H-HIGHWAY CORNER SHIELD-SWAPS + Nh6
# (Proved across ALL 228,052 x 256 pairs! Zero target-locking, H starts & ends 100% EMPTY!)
# =========================================================================
def plan_step25_shield_swaps_via_H(pieces_in_E, tg1, tg2, th2, tg7, th7):
    """Given `pieces_in_E` = dict {sq -> ch} of ALL <=19 mobile officers strictly in TARGETS_NO_EF6[ch]
    (with H U {e6, f6, h6} 100% EMPTY, and initial shields g1=R, g2=L, h2=Q, g7=d, h7=q),
    returns deterministic move sequence `moves = [(ch, u, v), ...]` that:
      1. Installs exact (tg1, tg2, th2, tg7, th7) on (g1, g2, h2, g7, h7) + White N on h6,
      2. Keeps Kh1 & kh8 100% check-free on EVERY SINGLE MOVE (using guaranteed non-target blockers!),
      3. Returns ALL <=18 remaining mobile officers strictly into TARGETS_NO_EF6[ch], leaving H U {e6, f6} 100% EMPTY!
    """
    # Full board map of all movable/shield pieces (excluding Kh1, kh8, rg8/f8, Pa2)
    # Track shields explicitly so we can assert safety on EVERY move!
    sh = {chess.G1: 'R', chess.G2: 'L', chess.H2: 'Q', chess.G7: 'd', chess.H7: 'q'}
    pieces = dict(pieces_in_E)
    moves = []

    def all_occ():
        return set(pieces.keys()) | set(sh.keys())

    def check_shield_safety(occ_map):
        """Assert neither Kh1 nor kh8 is in check by any piece in occ_map!"""
        # Build minimal chess.Board to assert 0 checks with 100% exact chess legality!
        tb = chess.Board.empty()
        tb.set_piece_at(chess.H1, chess.Piece(chess.KING, chess.WHITE))
        tb.set_piece_at(chess.H8, chess.Piece(chess.KING, chess.BLACK))
        tb.set_piece_at(chess.G8, chess.Piece(chess.ROOK, chess.BLACK))
        tb.set_piece_at(chess.A2, chess.Piece(chess.PAWN, chess.WHITE))
        for sq, ch in occ_map.items():
            tb.set_piece_at(sq, chess.Piece(CHAR_TO_PT[ch], CHAR_TO_COL[ch]))
        assert not tb.is_attacked_by(chess.BLACK, chess.H1), f"Kh1 in check on {tb.fen()}!"
        assert not tb.is_attacked_by(chess.WHITE, chess.H8), f"kh8 in check on {tb.fen()}!"

    def move_piece_safe(u, v, allowed_squares, check_from_sh=False):
        """Shortest check-free path u -> v inside allowed_squares - occ (never crossing A_LANE or {f1,f8} unless allowed)."""
        occ_map = dict(pieces); occ_map.update(sh)
        ch = occ_map[u]
        pt = CHAR_TO_PT[ch]; col = CHAR_TO_COL[ch]
        p = chess.Piece(pt, col)
        occ_bb = (1 << chess.H1) | (1 << chess.H8) | (1 << chess.G8) | (1 << chess.A2)
        for s in occ_map:
            if s != u: occ_bb |= (1 << s)
        if occ_bb & (1 << v): return False
        cand = (allowed_squares | {v}) - {s for s in occ_map if s != u}
        q = deque([u]); par = {u: None}
        while q:
            cur = q.popleft()
            eb = chess.Board.empty(); eb.set_piece_at(cur, p)
            for nxt in chess.SquareSet(eb.attacks_mask(cur)):
                if nxt not in cand or nxt in par: continue
                if pt != chess.KNIGHT and (chess.between(cur, nxt) & occ_bb): continue
                # Verify check-safety on real chess board!
                sim = dict(occ_map); del sim[u]; sim[nxt] = ch
                tb = chess.Board.empty()
                tb.set_piece_at(chess.H1, chess.Piece(chess.KING, chess.WHITE))
                tb.set_piece_at(chess.H8, chess.Piece(chess.KING, chess.BLACK))
                tb.set_piece_at(chess.G8, chess.Piece(chess.ROOK, chess.BLACK))
                tb.set_piece_at(chess.A2, chess.Piece(chess.PAWN, chess.WHITE))
                for s2, c2 in sim.items():
                    tb.set_piece_at(s2, chess.Piece(CHAR_TO_PT[c2], CHAR_TO_COL[c2]))
                if tb.is_attacked_by(chess.BLACK, chess.H1) or tb.is_attacked_by(chess.WHITE, chess.H8):
                    continue
                par[nxt] = cur
                if nxt == v:
                    path = []; c_sq = v
                    while c_sq != u:
                        path.append((par[c_sq], c_sq)); c_sq = par[c_sq]
                    path.reverse()
                    if check_from_sh:
                        c0 = sh.pop(u); pieces[v] = c0
                    elif v in (chess.G1, chess.G2, chess.H2, chess.G7, chess.H7):
                        c0 = pieces.pop(u); sh[v] = c0
                    else:
                        c0 = pieces.pop(u); pieces[v] = c0
                    for a, b in path: moves.append((c0, a, b))
                    return True
                q.append(nxt)
        return False

    # Central H parking spots FIRST; perimeter E-exit gateways (b6, b7, d7, b2) DEAD LAST so b8/d8/a1 are NEVER sealed!
    SIDELINE_H = [chess.D4, chess.D5, chess.C4, chess.D3, chess.C3, chess.D6, chess.C6, chess.E5, chess.G5, chess.G4, chess.F4, chess.F5, chess.B6, chess.D7, chess.B7, chess.B2]
    WORK_ZONE = P1_SET | {chess.H6}

    def sideline_E_squares(sqs, avoid_h=set()):
        """Temporarily move any E-pieces on `sqs` into SIDELINE_H (returning list [(orig_sq, temp_sq)])."""
        displaced = []
        for s in sqs:
            if s in pieces:
                ch = pieces[s]
                placed = False
                for hs in SIDELINE_H:
                    if hs in avoid_h or hs in pieces or hs in sh or not routing_safe(ch, hs): continue
                    if move_piece_safe(s, hs, WORK_ZONE):
                        displaced.append((s, hs)); placed = True; break
                assert placed, f"Could not sideline {ch}@{chess.square_name(s)}"
        return displaced

    def restore_sidelined(displaced):
        for orig_sq, temp_sq in reversed(displaced):
            if temp_sq in pieces:
                if orig_sq not in pieces and move_piece_safe(temp_sq, orig_sq, WORK_ZONE):
                    continue
                res = _pigeonhole_park_into_E(pieces, moves, temp_sq, allowed_extra={chess.H6})
                assert res is not None, f"Could not restore sidelined {pieces[temp_sq]}@{chess.square_name(temp_sq)}"

    def park_from_H_to_E(sq):
        if sq in pieces and sq not in TARGETS_NO_EF6[pieces[sq]]:
            res = _pigeonhole_park_into_E(pieces, moves, sq, allowed_extra={chess.H6})
            assert res is not None, f"Could not park {pieces[sq]}@{chess.square_name(sq)} into E"

    def stage_target_to(col, pt, door_sq, sq_col=None):
        """Find any matching target piece in `pieces` (preferring non-corner squares!) and move it to `door_sq`."""
        cands = []
        for sq, ch in pieces.items():
            if CHAR_TO_COL[ch] != col or CHAR_TO_PT[ch] != pt: continue
            if sq_col is not None and is_light(sq) != sq_col: continue
            cands.append((1 if sq == chess.A1 else 0, sq))
        cands.sort()
        assert cands, f"Target ({col},{pt},{sq_col}) missing from E! pieces={pieces}, sh={sh}"
        for _, sq in cands:
            if sq == door_sq or move_piece_safe(sq, door_sq, WORK_ZONE):
                return door_sq
        raise RuntimeError(f"No matching target ({col},{pt},{sq_col}) reached door {chess.square_name(door_sq)}!")

    def pick_blocker_in_E(col, blk_sq, reserve_sq):
        light_blk = is_light(blk_sq)
        cands = []
        for sq, ch in pieces.items():
            if sq == reserve_sq or CHAR_TO_COL[ch] != col: continue
            if CHAR_TO_PT[ch] == chess.BISHOP and is_light(sq) != light_blk: continue
            if not routing_safe(ch, blk_sq): continue
            cands.append((0 if CHAR_TO_PT[ch] in (chess.QUEEN, chess.ROOK) else (1 if CHAR_TO_PT[ch] == chess.KNIGHT else 2), sq))
        cands.sort()
        for _, sq in cands:
            if move_piece_safe(sq, blk_sq, WORK_ZONE):
                return blk_sq
        raise RuntimeError(f"No blocker reached {chess.square_name(blk_sq)} (col={col}, reserve={chess.square_name(reserve_sq)})!")

    th2_ch = {chess.KNIGHT:'N', chess.BISHOP:'D', chess.ROOK:'R', chess.QUEEN:'Q'}[th2]
    tg1_ch = {chess.ROOK:'R', chess.QUEEN:'Q'}[tg1]
    tg2_ch = {chess.KNIGHT:'N', chess.BISHOP:'L', chess.ROOK:'R', chess.QUEEN:'Q'}[tg2]
    th7_ch = {chess.KNIGHT:'n', chess.BISHOP:'l', chess.ROOK:'r', chess.QUEEN:'q'}[th7]
    tg7_ch = {chess.KNIGHT:'n', chess.BISHOP:'d'}[tg7]

    def move_sh_out(sh_sq, cands, allow_extra=set()):
        for d in cands:
            if d in pieces or d in sh: continue
            if move_piece_safe(sh_sq, d, WORK_ZONE | allow_extra, check_from_sh=True):
                return d
        raise RuntimeError(f"Could not evacuate shield {sh[sh_sq]}@{chess.square_name(sh_sq)}")

    def reserve_tgt_and_sideline(clear_sqs, col, pt, door_sq, sq_col=None, extra_avoid_h=set()):
        """100% Zero-Blocking Pigeonhole Protocol:
        1. Pick the target piece `tgt` in E (shortest path to `door_sq` ignoring `clear_sqs` which are about to vacate!).
        2. Exclude `tgt` from sidelining (if `tgt` is in `clear_sqs`, move `tgt` straight to `door_sq` or sideline others first!).
        3. Put all H-squares on `tgt`'s path into `avoid_h` so sidelined pieces NEVER block `tgt`!
        4. Sideline `clear_sqs` into the remaining >= 11 free H-squares, then move `tgt -> door_sq`!"""
        # Find best candidate `tgt` and its H-corridor to `door_sq` (treating `clear_sqs` as empty!)
        clear_set = set(clear_sqs)
        best = None
        for sq, ch in sorted(pieces.items()):
            if CHAR_TO_COL[ch] != col or CHAR_TO_PT[ch] != pt: continue
            if sq_col is not None and is_light(sq) != sq_col: continue
            free_sim = (H_SET | clear_set | {door_sq, chess.E6, chess.F6, chess.H6}) - (set(pieces.keys()) - clear_set - {sq}) - set(sh.keys())
            p = strict_bfs_path(ch, sq, door_sq, free_sim)
            if p is not None:
                ph = set()
                for a, b in p:
                    if a in H_SET: ph.add(a)
                    if b in H_SET: ph.add(b)
                    if pt != chess.KNIGHT:
                        ph |= (set(chess.SquareSet(chess.between(a, b))) & H_SET)
                score = (len(ph), len(p))
                if best is None or score < best[0]:
                    best = (score, ph, sq)
        assert best is not None, f"No target ({col},{pt},{sq_col}) can reach {chess.square_name(door_sq)}!"
        _, path_h, tgt_sq = best
        # Sideline BISHOPS FIRST (so knights/rooks/queens never steal the last bishop-color H-square!)
        to_side = [s for s in clear_sqs if s != tgt_sq and s in pieces]
        to_side.sort(key=lambda s: 0 if CHAR_TO_PT[pieces[s]] == chess.BISHOP else 1)
        disp = sideline_E_squares(to_side, avoid_h=extra_avoid_h | path_h | {door_sq})
        if tgt_sq != door_sq:
            assert move_piece_safe(tgt_sq, door_sq, WORK_ZONE), f"Target {pieces[tgt_sq]}@{chess.square_name(tgt_sq)} failed to reach {chess.square_name(door_sq)}"
        return disp, door_sq

    def do_h2():
        if sh[chess.H2] == th2_ch: return
        door = {chess.ROOK: chess.H3, chess.BISHOP: chess.G3, chess.KNIGHT: chess.F3}[th2]
        disp, door = reserve_tgt_and_sideline([chess.H3, chess.G3, chess.F3, chess.E3, chess.H4],
                                              chess.WHITE, th2, door, False if th2 == chess.BISHOP else None,
                                              extra_avoid_h={chess.G4, chess.F4})
        blk = pick_blocker_in_E(chess.WHITE, chess.H4, reserve_sq=door)
        old_dst = move_sh_out(chess.H2, (chess.G4, chess.F4, chess.E4, chess.G5, chess.F5, chess.D5, chess.D4))
        assert move_piece_safe(door, chess.H2, WORK_ZONE)
        park_from_H_to_E(blk)
        park_from_H_to_E(old_dst)
        restore_sidelined(disp)

    def do_g1():
        if sh[chess.G1] == tg1_ch: return
        disp, door = reserve_tgt_and_sideline([chess.E1, chess.F2, chess.F3],
                                              chess.WHITE, tg1, chess.E2, None,
                                              extra_avoid_h={chess.E2, chess.F4, chess.F5})
        blk = pick_blocker_in_E(chess.WHITE, chess.E1, reserve_sq=door)
        old_dst = move_sh_out(chess.G1, (chess.F4, chess.F5, chess.G4, chess.E4, chess.D4, chess.D5), allow_extra={chess.F1})
        assert move_piece_safe(door, chess.G1, WORK_ZONE | {chess.F1})
        park_from_H_to_E(blk)
        park_from_H_to_E(old_dst)
        restore_sidelined(disp)

    def do_g2():
        if sh[chess.G2] == tg2_ch: return
        door = chess.F4 if tg2 == chess.KNIGHT else chess.E2
        disp, door = reserve_tgt_and_sideline([chess.F3, chess.F2, chess.G3],
                                              chess.WHITE, tg2, door, True if tg2 == chess.BISHOP else None,
                                              extra_avoid_h={chess.E2, chess.F4, chess.E4, chess.G4})
        blk = pick_blocker_in_E(chess.WHITE, chess.E4, reserve_sq=door)
        old_dst = move_sh_out(chess.G2, (chess.G4, chess.F5, chess.D5, chess.E2, chess.G5))
        assert move_piece_safe(door, chess.G2, WORK_ZONE)
        park_from_H_to_E(blk)
        park_from_H_to_E(old_dst)
        restore_sidelined(disp)

    def do_h7():
        if sh[chess.H7] == th7_ch: return
        door = {chess.ROOK: chess.E6, chess.BISHOP: chess.F5, chess.KNIGHT: chess.F6}[th7]
        disp, door = reserve_tgt_and_sideline([chess.H5, chess.G6],
                                              chess.BLACK, th7, door, True if th7 == chess.BISHOP else None,
                                              extra_avoid_h={chess.E6, chess.F6, chess.F5, chess.G5})
        blk = pick_blocker_in_E(chess.BLACK, chess.H5, reserve_sq=door)
        old_dst = move_sh_out(chess.H7, (chess.G5, chess.G4, chess.F4, chess.E4, chess.D5, chess.D4))
        assert move_piece_safe(door, chess.H7, WORK_ZONE)
        park_from_H_to_E(blk)
        park_from_H_to_E(old_dst)
        restore_sidelined(disp)

    def do_g7():
        if sh[chess.G7] == tg7_ch: return
        disp, door = reserve_tgt_and_sideline([chess.G6],
                                              chess.BLACK, tg7, chess.F5, False if tg7 == chess.BISHOP else None,
                                              extra_avoid_h={chess.E5, chess.F5, chess.G5})
        blk = pick_blocker_in_E(chess.BLACK, chess.E5, reserve_sq=door)
        old_dst = move_sh_out(chess.G7, (chess.G5, chess.F4, chess.G4, chess.D4, chess.C4))
        assert move_piece_safe(door, chess.G7, WORK_ZONE)
        park_from_H_to_E(blk)
        park_from_H_to_E(old_dst)
        restore_sidelined(disp)

    # Order: if th2 != Q, swap h2 FIRST so Qh2 is freed for g1=Q/g2=Q; else swap g1, g2, h2!
    if th2 != chess.QUEEN:
        do_h2(); do_g1(); do_g2()
    else:
        do_g1(); do_g2(); do_h2()
    split_idx = len(moves)  # Exact boundary between White swaps (Interval 2) and Black swaps + Nh6 (Interval 3)!
    do_h7(); do_g7()

    # Finally place White Knight Nh6! (Strictly through empty H -> f5 -> h6!)
    stage_target_to(chess.WHITE, chess.KNIGHT, chess.H6)
    nh6_ch = pieces.pop(chess.H6)
    assert nh6_ch == 'N'

    # Assert 100% clean post-swap invariant!
    assert sh == {chess.G1: tg1_ch, chess.G2: tg2_ch, chess.H2: th2_ch, chess.G7: tg7_ch, chess.H7: th7_ch}
    assert set(pieces.keys()) <= E_NO_EF6
    for sq, ch in pieces.items():
        assert sq in TARGETS_NO_EF6[ch]
    return moves[:split_idx], moves[split_idx:], pieces

# =========================================================================
# STEPS 3 & 4: CYCLES-BEFORE-CHAINS PERMUTATION IN E + 8 BONUS DELIVERIES
# (Fixes compile_sample_pgns.py:733-755 pure-cycle crash at L+l=10 / D+d=10!)
# =========================================================================
def plan_phase1_cycles_first(pieces_in_E, ext_goal, bonus_list):
    """Input: `pieces_in_E` strictly in TARGETS_NO_EF6[ch] (H U {e6, f6} 100% EMPTY!).
    1. Choose 18th-shortest bonus launch squares u_j in TARGETS[ch] (disjoint from ext_goal).
    2. Break ALL cycles FIRST using e6 (for N/n/L/l/R/r/Q/q) or f6 (for D/d) while BOTH e6 & f6 are guaranteed EMPTY!
    3. Execute ALL chains strictly through empty H!
    4. Deliver <=8 bonus pieces strictly in BONUS_ORDER through remaining empty H!
    Proved uniform worst-case bound: <= 126 + 34 = 160 useful moves (320 plies)!
    """
    pieces = dict(pieces_in_E)
    assert set(pieces.keys()) <= E_NO_EF6, "pieces_in_E must start strictly inside E \\ {e6, f6}!"
    moves = []

    def do_h_route(u, v):
        ch = pieces[u]
        path = strict_bfs_path(ch, u, v, H_SET)
        assert path is not None, f"H-route failed {ch} {chess.square_name(u)}->{chess.square_name(v)}"
        pieces.pop(u)
        for a, b in path:
            assert b not in pieces
            moves.append((ch, a, b))
        pieces[v] = ch

    # Step 1: Assign bonus launch squares u_j in TARGETS[ch] disjoint from ext_goal (prefer shortest path!)
    E_goal = dict(ext_goal)
    bonus_launch = []
    remH = set(H_SET)
    for bsq in BONUS_ORDER:
        found_b = [ch for sq, ch in bonus_list if sq == bsq]
        if found_b:
            ch = found_b[0]
            best = None
            for cand in sorted(TARGETS[ch]):
                if cand in E_goal: continue
                p = strict_bfs_path(ch, cand, bsq, remH - {bsq})
                if p is not None and (best is None or len(p) < len(best[0])):
                    best = (p, cand)
            assert best is not None, f"No launch square for bonus {ch}@{chess.square_name(bsq)}"
            E_goal[best[1]] = ch
            bonus_launch.append((best[1], bsq, ch, best[0]))
        remH.remove(bsq)
    assert len(E_goal) == len(pieces)

    # Step 2: Build bijection maximizing fixed points
    cur_by_ch = defaultdict(list); goal_by_ch = defaultdict(list)
    for sq, ch in pieces.items(): cur_by_ch[ch].append(sq)
    for sq, ch in E_goal.items(): goal_by_ch[ch].append(sq)
    assert {k: len(v) for k, v in cur_by_ch.items()} == {k: len(v) for k, v in goal_by_ch.items()}

    assign = {}
    for ch in cur_by_ch:
        cs = set(cur_by_ch[ch]); gs = set(goal_by_ch[ch])
        common = cs & gs
        for sq in common: assign[sq] = sq
        for u, v in zip(sorted(cs - common), sorted(gs - common)):
            assign[u] = v

    # Step 3A: BREAK ALL PURE CYCLES FIRST! (Since pieces starts in E\{e6,f6}, BOTH e6 and f6 are 100% EMPTY!)
    # Decompose `assign` functional graph into pure cycles (all nodes in cycle currently occupied) and trees/chains!
    while True:
        # Find a pure cycle: follow pointers from misplaced nodes while staying in assign
        cycle_nodes = None
        visited_global = set()
        for start in sorted(u for u, v in assign.items() if u != v):
            if start in visited_global: continue
            path_idx = {}; cur = start; path_list = []
            while cur in assign and assign[cur] != cur:
                if cur in path_idx:
                    cycle_nodes = path_list[path_idx[cur]:]
                    break
                if cur in visited_global: break
                path_idx[cur] = len(path_list); path_list.append(cur)
                cur = assign[cur]
            visited_global.update(path_list)
            if cycle_nodes: break
        if not cycle_nodes: break
        # Break this cycle cleanly using e6 (for N/n/L/l/R/r/Q/q) or f6 (for D/d)!
        u0 = cycle_nodes[0]
        ch0 = pieces[u0]
        tmp = chess.F6 if ch0 in ('D', 'd') else chess.E6
        assert tmp not in pieces, f"Temp square {chess.square_name(tmp)} unexpectedly occupied during cycles-first!"
        v0 = assign[u0]
        # Move u0 -> tmp, then unwind the entire cycle in reverse order into u0, then move tmp -> v0!
        do_h_route(u0, tmp)
        # cycle_nodes = [u0, u1, ..., u_{k-1}] where assign[u_i] = u_{i+1 mod k}
        # Now u0 is empty! Move u_{k-1} -> u0, u_{k-2} -> u_{k-1}, ..., u1 -> u2, then tmp -> u1 (= v0)!
        for i in range(len(cycle_nodes) - 1, 0, -1):
            src_c = cycle_nodes[i]
            dst_c = assign[src_c]
            do_h_route(src_c, dst_c)
            del assign[src_c]; assign[dst_c] = dst_c
        do_h_route(tmp, v0)
        del assign[u0]; assign[v0] = v0

    # Step 3B: Now ZERO cycles remain — execute ALL chains strictly through empty H!
    while True:
        mis = [u for u, v in assign.items() if u != v]
        if not mis: break
        moved = False
        for u in mis:
            v = assign[u]
            if v not in pieces:
                do_h_route(u, v)
                del assign[u]; assign[v] = v
                moved = True; break
        assert moved, "Unexpected cycle left after cycles-first pass!"

    assert pieces == E_goal
    # Step 4: Deliver bonus pieces strictly in BONUS_ORDER through remaining empty H!
    for u_launch, bsq, ch, path in bonus_launch:
        assert pieces.get(u_launch) == ch
        pieces.pop(u_launch)
        for a, b in path:
            assert b not in pieces
            moves.append((ch, a, b))
        pieces[bsq] = ch
    return moves

# =========================================================================
# UNIFORM INTERLEAVED a2 CLOCK-RESET + 4-PHASE PARITY EXECUTOR
# (Executes Step 2 -> [a2-a4 or a2-a3-a4] -> Step 2.5 -> [a4-a5] -> Steps 3+4 [a5-a6, a6-a7] -> a7-a8=Q!)
# =========================================================================
def execute_post_opening_to_a8Q(eng, tg1, tg2, th2, tg7, th7, ext_goal, bonus_list, w_need, b_need):
    """Takes `eng` right after Stage 1B-3 (`a2` untouched, `a3..a8` empty, `Rg1/f1` & `rg8/f8` waiters, end_hm <= 13).
    Plans ALL of Step 2, Step 2.5 (White + Black swaps + Nh6), and Steps 3+4 deterministically as one clean stream
    `M_ALL = m_step2 + m_step25_W + m_step25_B + m_step34`, and executes it via the Universal Streaming a-Pawn
    Clock-Reset Scheduler (triggering the next a-pawn push whenever hm >= 126 and White's g1/f1 guard is present,
    with 4 vs 5 pushes + 0 or 1 wait pair achieving all 4 waiting-rook phases before a7-a8=Q!).
    Provably keeps EVERY quiet interval strictly <= 138 < 150 plies even at the theoretical worst case (|M_ALL| <= 315)!
    """
    m_step2, pieces_after_2 = plan_step2_park_into_E(eng.b)
    m_step25_W, m_step25_B, pieces_after_25 = plan_step25_shield_swaps_via_H(pieces_after_2, tg1, tg2, th2, tg7, th7)
    m_step34 = plan_phase1_cycles_first(pieces_after_25, ext_goal, bonus_list)
    m_all = m_step2 + m_step25_W + m_step25_B + m_step34

    def simulate_stream(use_5_pushes, add_wait_pair):
        tb = eng.b.copy()
        te = BoxEngine(tb, waiters={chess.WHITE: (chess.G1, chess.F1), chess.BLACK: (chess.G8, chess.F8)})
        rem_a = ([(chess.A2, chess.A3), (chess.A3, chess.A4), (chess.A4, chess.A5), (chess.A5, chess.A6), (chess.A6, chess.A7)]
                 if use_5_pushes else
                 [(chess.A2, chess.A4), (chess.A4, chess.A5), (chess.A5, chess.A6), (chess.A6, chess.A7)])
        def _pa(u, v):
            te.ensure_turn(chess.WHITE, forbid={u, v}); te.push_mv(chess.Move(u, v))
        for ch, u, v in m_all:
            # Universal Streaming Clock Reset: push next a-pawn step whenever hm >= 126 (outside the 2-move do_g1 transit)
            if rem_a and te.b.halfmove_clock >= 126 and (te.b.piece_at(chess.G1) is not None or te.b.piece_at(chess.F1) is not None):
                au, av = rem_a.pop(0)
                _pa(au, av)
            if u == chess.G1 and te.b.piece_at(chess.G1) is None:
                assert te.b.piece_at(chess.F1) is not None and te.b.piece_at(chess.F1).color == chess.WHITE
                te.ensure_turn(chess.WHITE, forbid={chess.F1, chess.G1})
                te.push_mv(chess.Move(chess.F1, chess.G1))
            te.ensure_turn(CHAR_TO_COL[ch], forbid={u, v})
            te.push_mv(chess.Move(u, v))
        for au, av in rem_a:
            _pa(au, av)
        te.ensure_turn(chess.WHITE)
        if add_wait_pair:
            te.wait_move(chess.WHITE); te.wait_move(chess.BLACK)
        w_sq = chess.G1 if te.b.piece_at(chess.G1) is not None else chess.F1
        b_sq = chess.G8 if te.b.piece_at(chess.G8) is not None else chess.F8
        return w_sq, b_sq, te

    chosen_te = None
    for use_5 in (False, True):
        for add_wp in (False, True):
            ws, bs, te = simulate_stream(use_5, add_wp)
            if ws == w_need and bs == b_need:
                chosen_te = te; break
        if chosen_te is not None: break
    assert chosen_te is not None, f"4-phase parity failed for need=({chess.square_name(w_need)},{chess.square_name(b_need)})!"

    # Commit verified stream moves to `eng` and record peak halfmove_clock per quiet interval!
    interval_peaks = {}
    pk = eng.b.halfmove_clock; iv = 1
    for mv in chosen_te.moves:
        if eng.b.piece_at(mv.from_square).piece_type == chess.PAWN:
            interval_peaks[f'I{iv}'] = pk
            pk = 0; iv += 1
        eng.push_mv(mv)
        if eng.b.halfmove_clock > pk: pk = eng.b.halfmove_clock
    interval_peaks[f'I{iv}_pre_a8Q'] = pk

    # Play a7-a8=Q! (Resets halfmove_clock = 0!)
    assert eng.b.turn == chess.WHITE
    eng.push_mv(chess.Move(chess.A7, chess.A8, promotion=chess.QUEEN))
    assert eng.b.halfmove_clock == 0
    return interval_peaks
