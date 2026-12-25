"""
Constructive 0-Pawn Opening Compiler & Independent-Slot Verifier for Case 28A (28p) and Case 27A (27p).
Starts from b0 = 1.e4 e5 2.Nf3 Nf6 3.Bc4 Bc5 4.O-O O-O 5.Kh1 Kh8 6.Rg1 Rg8 (all 4 orientations verified).
"""
import chess
from collections import deque
from openings_28 import verify_four_orientations, TARGETS, H_SET, E_SET, A_LANE, EXCL_A56, W_GUARDS

# Promotion-slot vectors for c in {0, 1, 2, 3}:
#   0: (2,0,1,0)  White captures, 2W Light, 1B Light
#   1: (0,2,0,1)  White captures, 2W Dark,  1B Dark
#   2: (1,0,2,0)  Black captures, 1W Light, 2B Light
#   3: (0,1,0,2)  Black captures, 1W Dark,  2B Dark
OPTS4 = [(2,0,1,0), (0,2,0,1), (1,0,2,0), (0,1,0,2)]

def get_30_skeletons():
    """Return 1 canonical (c_ab, c_cd, c_ef, c_gh) with c_ab in {0, 2} for every reachable (wL, wD, bL, bD) with wL >= 1."""
    seen = {}
    for c_ab in (0, 2):
        for c_cd in range(4):
            for c_ef in range(4):
                for c_gh in range(4):
                    s = tuple(OPTS4[c_ab][i] + OPTS4[c_cd][i] + OPTS4[c_ef][i] + OPTS4[c_gh][i] for i in range(4))
                    assert s[0] >= 1
                    if s not in seen:
                        seen[s] = (c_ab, c_cd, c_ef, c_gh)
    assert len(seen) == 30
    return seen

class OpeningEngine:
    """Deterministic legal chess move builder with safe waiting & dynamic BFS routing."""
    def __init__(self, board):
        self.b = board.copy()
        self.locked = set()

    def push_mv(self, mv):
        assert self.b.is_legal(mv), f"Illegal {mv.uci()} on {self.b.fen()}"
        self.b.push(mv)
        assert not self.b.is_seventyfive_moves(), f"75-move hit at ply {len(self.b.move_stack)}"
        assert not self.b.is_check(), f"Check after {mv.uci()} on {self.b.fen()}"

    def strip_loops(self):
        """Erase any exact transposition-key loops (preserving captures/pawn moves & shortening quiet intervals)."""
        # Rebuild clean move list eliminating any repeated transposition key!
        b = chess.Board()
        stack = []
        key_pos = {b._transposition_key(): 0}
        for mv in self.b.move_stack:
            b.push(mv)
            stack.append(mv)
            k = b._transposition_key()
            if k in key_pos:
                # Erase loop back to key_pos[k]!
                cut = key_pos[k]
                # Pop back
                while len(stack) > cut:
                    stack.pop()
                    b.pop()
                # Rebuild key_pos up to cut
                key_pos = {}
                tb = chess.Board()
                key_pos[tb._transposition_key()] = 0
                for idx, m in enumerate(stack):
                    tb.push(m)
                    key_pos[tb._transposition_key()] = idx + 1
            else:
                key_pos[k] = len(stack)
        self.b = b

    def wait_once(self, forbid_sq=set()):
        c = self.b.turn
        # Prefer bouncing a safe rook or knight or bishop not in locked/forbid_sq
        # Check f1<->g1 or f8<->g8 first if safe
        prefs = [(chess.G1, chess.F1), (chess.F1, chess.G1)] if c == chess.WHITE else [(chess.G8, chess.F8), (chess.F8, chess.G8)]
        for u, v in prefs:
            if u in self.locked or v in self.locked or u in forbid_sq or v in forbid_sq: continue
            p = self.b.piece_at(u)
            if p and p.color == c and p.piece_type == chess.ROOK:
                mv = chess.Move(u, v)
                if self.b.is_legal(mv) and not self.b.is_capture(mv) and not self.b.gives_check(mv):
                    self.push_mv(mv); return mv
        # Avoid repeating the exact reverse of the previous same-color move only if 4-fold risk (strip_loops handles loops!)
        cands = []
        for mv in self.b.legal_moves:
            if mv.from_square in self.locked or mv.to_square in self.locked: continue
            if mv.from_square in forbid_sq or mv.to_square in forbid_sq: continue
            if self.b.is_capture(mv) or self.b.gives_check(mv): continue
            p = self.b.piece_at(mv.from_square)
            if p.piece_type == chess.PAWN: continue
            # Prefer non-king, non-back-rank moves, avoiding squares that block pawns
            score = (2 if p.piece_type == chess.KING else 0)
            cands.append((score, mv.from_square, mv.to_square, mv))
        if not cands:
            # Relax forbid_sq on to_square if needed
            for mv in self.b.legal_moves:
                if mv.from_square in self.locked or mv.from_square in forbid_sq: continue
                if self.b.is_capture(mv) or self.b.gives_check(mv): continue
                p = self.b.piece_at(mv.from_square)
                if p.piece_type == chess.PAWN: continue
                cands.append((1 if p.piece_type == chess.KING else 0, mv.from_square, mv.to_square, mv))
        assert cands, f"No waiting move for {'W' if c else 'B'} on {self.b.fen()}"
        cands.sort(key=lambda x: (x[0], x[1], x[2]))
        mv = cands[0][3]
        self.push_mv(mv)
        return mv

    def ensure_turn(self, color, forbid_sq=set()):
        if self.b.turn != color:
            self.wait_once(forbid_sq)

    def bfs_path(self, u, v, avoid=set()):
        p = self.b.piece_at(u)
        assert p is not None
        col = p.color
        bd = self.b.copy()
        bd.turn = col
        occ_other = bd.occupied & ~(1 << u)
        q = deque([u])
        parent = {u: None}
        while q:
            x = q.popleft()
            if x == v: break
            test = bd.copy()
            test.remove_piece_at(u)
            test.set_piece_at(x, p)
            test.turn = col
            for mv in test.legal_moves:
                if mv.from_square != x: continue
                y = mv.to_square
                if y in parent or (occ_other & (1 << y)): continue
                if y in avoid and y != v: continue
                if test.gives_check(mv): continue
                parent[y] = x
                q.append(y)
        if v not in parent:
            return None
        path = []
        cur = v
        while cur != u:
            path.append((parent[cur], cur))
            cur = parent[cur]
        path.reverse()
        return path

    def evacuate(self, sq, avoid=set(), depth=0):
        """Move officer off sq onto any legal non-avoid empty square (recursively clearing a neighbor if boxed in)."""
        p = self.b.piece_at(sq)
        if p is None: return
        assert p.piece_type != chess.PAWN, f"Cannot evacuate pawn at {chess.square_name(sq)}"
        col = p.color
        bd = self.b.copy(); bd.turn = col
        cands = []
        for mv in bd.legal_moves:
            if mv.from_square != sq or bd.is_capture(mv) or bd.gives_check(mv): continue
            if mv.to_square in avoid or mv.to_square in self.locked: continue
            r = chess.square_rank(mv.to_square)
            pref = 0 if 3 <= r <= 6 else 1
            cands.append((pref, -mv.to_square))
        if cands:
            cands.sort()
            dst = -cands[0][1]
            btw = set(chess.SquareSet(chess.between(sq, dst))) if p.piece_type != chess.KNIGHT else set()
            self.ensure_turn(col, forbid_sq={sq, dst} | btw)
            self.push_mv(chess.Move(sq, dst))
            return
        # Multi-move BFS evacuation
        cand_dsts = sorted([s for s in range(64) if s not in avoid and s not in self.locked and self.b.piece_at(s) is None],
                           key=lambda s: (0 if 3 <= chess.square_rank(s) <= 6 else 1, -s))
        for dst in cand_dsts:
            path = self.bfs_path(sq, dst, avoid=self.locked)
            if path is not None:
                psqs = {a for a, b in path} | {b for a, b in path}
                if p.piece_type != chess.KNIGHT:
                    for a, b_sq in path:
                        psqs |= set(chess.SquareSet(chess.between(a, b_sq)))
                for a, b_sq in path:
                    self.ensure_turn(col, forbid_sq=psqs)
                    self.push_mv(chess.Move(a, b_sq))
                return
        # If boxed in by adjacent mobile officers, clear one blocker recursively!
        if depth < 3:
            # Find any square attacked by p on an empty board that currently holds an unlocked non-pawn non-king officer!
            tb = chess.Board.empty(); tb.set_piece_at(sq, p)
            for nb in chess.SquareSet(tb.attacks_mask(sq)):
                if nb in self.locked or nb in avoid: continue
                q = self.b.piece_at(nb)
                if q and q.piece_type not in (chess.PAWN, chess.KING):
                    # Verify nb is directly reachable (0 between squares occupied)
                    if p.piece_type == chess.KNIGHT or not (chess.between(sq, nb) & self.b.occupied):
                        self.evacuate(nb, avoid=avoid | {sq, nb}, depth=depth + 1)
                        # Now sq can step into nb (or escape through nb)!
                        return self.evacuate(sq, avoid=avoid, depth=depth + 1)
        raise RuntimeError(f"Failed to evacuate {p.symbol()} at {chess.square_name(sq)} on {self.b.fen()}")

    def move_officer(self, u, v, avoid=set()):
        if u == v: return
        if self.b.piece_at(v) is not None:
            self.evacuate(v, avoid=avoid | {u, v})
        path = self.bfs_path(u, v, avoid=avoid)
        if path is None:
            # Try relaxing avoid for transit (still avoiding locked!)
            path = self.bfs_path(u, v, avoid=self.locked - {v})
        assert path is not None, f"Cannot move {self.b.piece_at(u)} {chess.square_name(u)}->{chess.square_name(v)} on {self.b.fen()}"
        col = self.b.piece_at(u).color
        psqs = {a for a, b in path} | {b for a, b in path}
        for a, b_sq in path:
            if self.b.piece_at(u).piece_type != chess.KNIGHT:
                psqs |= set(chess.SquareSet(chess.between(a, b_sq)))
        for a, b_sq in path:
            self.ensure_turn(col, forbid_sq=psqs)
            self.push_mv(chess.Move(a, b_sq))

    def move_pawn_1(self, u, v, promo=None, avoid_evac=set()):
        p = self.b.piece_at(u)
        assert p and p.piece_type == chess.PAWN, f"Expected pawn at {chess.square_name(u)}, got {p} on {self.b.fen()}"
        col = p.color
        if u % 8 == v % 8 and self.b.piece_at(v) is not None:
            self.evacuate(v, avoid=avoid_evac | {u, v})
        self.ensure_turn(col, forbid_sq={u, v})
        mv = chess.Move(u, v, promotion=promo)
        self.push_mv(mv)

    def march_pawn_to_promo(self, sq, promo_pt=chess.QUEEN, avoid_evac=set()):
        """Advance pawn at sq along its file to rank 8 (White) or rank 1 (Black) and promote to promo_pt!"""
        p = self.b.piece_at(sq)
        assert p and p.piece_type == chess.PAWN
        step = 8 if p.color == chess.WHITE else -8
        target_rank = 7 if p.color == chess.WHITE else 0
        cur = sq
        while chess.square_rank(cur) != target_rank:
            nxt = cur + step
            pr = promo_pt if chess.square_rank(nxt) == target_rank else None
            self.move_pawn_1(cur, nxt, promo=pr, avoid_evac=avoid_evac | {cur, nxt})
            cur = nxt
        return cur

def test_one_skeleton(c_ab, c_cd, c_ef, c_gh, promo_types=None):
    """Build a complete legal 0-pawn opening from b0 -> canonical Phase-1 board (with a2 held back!).
    Order:
      1) Right after b0 (open board!), park Kh1 on e1 (behind e4,d2,f2) and Kh8 on e8 (behind e5,d7,f7),
         clear & promote all 3 (g, h) pawns FIRST!
      2) Immediately tuck Kh1 back on h1 (behind Rg1, g2, h2) and Kh8 back on h8 (behind Rg8, g7, h7) + Nh6!
      3) Now BOTH kings are 100% shielded for all remaining captures & 8 promotions on files (e,f), (c,d), (a,b) (keeping a2 untouched)!
    """
    if promo_types is None:
        promo_types = [chess.QUEEN] * 11
    b0 = chess.Board()
    for s in "e4 e5 Nf3 Nf6 Bc4 Bc5 O-O O-O Kh1 Kh8 Rg1 Rg8".split():
        b0.push_san(s)
    eng = OpeningEngine(b0)
    eng.locked = {chess.A2, chess.E4, chess.E5, chess.D2, chess.D7, chess.F2, chess.F7, chess.C2, chess.C7, chess.B2, chess.B7, chess.A7,
                  chess.C4, chess.C5, chess.D1, chess.D8, chess.G1, chess.G8, chess.H1, chess.H8, chess.F3, chess.F6}

    # Note: Nb1 (b1<->a3/c3) and Nb8 (b8<->a6/c6) are UNLOCKED waiters during this 10-move setup!
    def mv_unlock(u, v, keep_locked=True):
        eng.locked.discard(u)
        eng.move_officer(u, v, avoid=eng.locked)
        if keep_locked: eng.locked.add(v)

    mv_unlock(chess.F3, chess.H4)
    mv_unlock(chess.F6, chess.H5)
    mv_unlock(chess.D1, chess.F3)
    mv_unlock(chess.D8, chess.F6)
    mv_unlock(chess.G1, chess.D1)
    mv_unlock(chess.G8, chess.D8)
    mv_unlock(chess.H1, chess.E1)
    mv_unlock(chess.H8, chess.E8)
    mv_unlock(chess.C4, chess.F1)
    mv_unlock(chess.C5, chess.F8)
    mv_unlock(chess.F3, chess.E2)
    mv_unlock(chess.F6, chess.E7)
    mv_unlock(chess.H4, chess.D3, keep_locked=False)
    mv_unlock(chess.H5, chess.D6, keep_locked=False)

    # Clear & promote (g, h) pair FIRST!
    p_idx = 0
    if c_gh == 0:   # 2W on g8(L), 1B on h1(L): step h7-h6-h5 so BOTH h7 (for B) and h6 (for N) are empty!
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.H4, chess.G5)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G5, chess.G2, chess.H5]
    elif c_gh == 1: # 2W on h8(D), 1B on g1(D): step h2-h3-h4 so BOTH h2 (for b) and h3 (for n) are empty!
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.G4, chess.H5)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G7, chess.H5, chess.H4]
    elif c_gh == 2: # 1W on g8(L), 2B on h1(L): step h7-h6-h5 so BOTH h7 and h6 are empty!
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        eng.move_pawn_1(chess.G7, chess.G6); eng.move_pawn_1(chess.G6, chess.G5)
        eng.move_pawn_1(chess.G5, chess.H4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        gh_pawns = [chess.G2, chess.H4, chess.H5]
    else:           # 1W on h8(D), 2B on g1(D): step h2-h3-h4 so BOTH h2 and h3 are empty!
        eng.move_pawn_1(chess.G2, chess.G3); eng.move_pawn_1(chess.G3, chess.G4)
        eng.move_pawn_1(chess.H7, chess.H6); eng.move_pawn_1(chess.H6, chess.H5)
        eng.move_pawn_1(chess.H5, chess.G4)
        eng.move_pawn_1(chess.H2, chess.H3); eng.move_pawn_1(chess.H3, chess.H4)
        gh_pawns = [chess.G4, chess.G7, chess.H4]

    gh_avoid = {chess.G1, chess.H1, chess.G2, chess.H2, chess.G7, chess.H7, chess.G8, chess.H8, chess.F1, chess.F8}
    for sq in gh_pawns:
        psq = eng.march_pawn_to_promo(sq, promo_types[p_idx], avoid_evac=gh_avoid)
        p_idx += 1
        eng.evacuate(psq, avoid=eng.locked | gh_avoid | {psq})

    # 2. Tuck Kh1 -> h1 and Kh8 -> h8 behind shields!
    # First move any newly promoted officers currently attacking f1,g1,h1 or f8,g8,h8? Better: move Bf1->c4, Bf8->c5, walk Ke1->h1, Ke8->h8!
    # Clear any enemy attacks on f1,g1,h1 and f8,g8,h8 by moving newly promoted pieces on g/h? They already left g/h!
    # Unlock shields around Ke1, Ke8 (KEEP E1, E8, D1, D8 LOCKED until moved!)
    eng.locked -= {chess.F1, chess.E2, chess.F8, chess.E7}
    # Move Bf1 -> g2 (light->light!!), Bf8 -> g7 (dark->dark!!) -> INSTANT DIAGONAL SHIELDS FOR h1 AND h8!!
    eng.move_officer(chess.F1, chess.G2, avoid=eng.locked)
    eng.locked.add(chess.G2)
    eng.move_officer(chess.F8, chess.G7, avoid=eng.locked)
    eng.locked.add(chess.G7)
    # Put White Knight on h2 (or Qd1/Rd1 -> h2), Black Queen/Knight on h7!
    # First ensure rank 1 (f1,g1,h1) and rank 8 (f8,g8,h8) are safe from enemy sliders:
    # Put temporary shields on h2 (White) and h7 (Black) BEFORE walking kings back!
    # Use White Qe2 -> h2? Better: Rd1 -> h2 or Qe2 -> h2! (Qe2-h5-h2 or Qe2-g4-h3-h2!)
    eng.move_officer(chess.E2, chess.H2, avoid=eng.locked | {chess.G1, chess.H1, chess.F1})
    eng.locked.add(chess.H2)
    eng.move_officer(chess.E7, chess.H7, avoid=eng.locked | {chess.G8, chess.H8, chess.F8})
    eng.locked.add(chess.H7)
    # Now f1,g1,h1 are shielded from above by f2(P), g2(B), h2(Q)! And f8,g8,h8 are shielded from below by f7(p), g7(b), h7(q)!
    # Walk Ke1 -> h1 and Ke8 -> h8! (Just evacuate any piece sitting on f1,g1,h1,f8,g8,h8 first!)
    for s in (chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8):
        if eng.b.piece_at(s) is not None:
            eng.evacuate(s, avoid=eng.locked | {chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8})
    # Ensure NO enemy piece attacks f1, g1, h1 (for White king walk e1->h1) or f8, g8, h8 (for Black king walk e8->h8)!
    for k_col, target_sqs in [(chess.WHITE, [chess.F1, chess.G1, chess.H1]),
                              (chess.BLACK, [chess.F8, chess.G8, chess.H8])]:
        enemy = not k_col
        for _ in range(10):
            bad = None
            for sq in target_sqs:
                if eng.b.is_attacked_by(enemy, sq):
                    for att in chess.SquareSet(eng.b.attackers_mask(enemy, sq)):
                        if att not in eng.locked:
                            bad = att; break
                if bad is not None: break
            if bad is None: break
            # Move attacker to a square that doesn't attack target_sqs!
            avoid_att = eng.locked | set(target_sqs)
            # Find any safe destination for bad where it does NOT attack target_sqs
            p = eng.b.piece_at(bad)
            moved = False
            for dst in range(64):
                if dst in avoid_att or eng.b.piece_at(dst) is not None: continue
                tb = eng.b.copy(); tb.remove_piece_at(bad); tb.set_piece_at(dst, p)
                if any(tb.is_attacked_by(enemy, tsq) and (tb.attackers_mask(enemy, tsq) & (1 << dst)) for tsq in target_sqs):
                    continue
                if eng.bfs_path(bad, dst, avoid=eng.locked | set(target_sqs)) is not None:
                    eng.move_officer(bad, dst, avoid=eng.locked | set(target_sqs))
                    moved = True; break
            assert moved, f"Could not clear attacker {chess.square_name(bad)} on {eng.b.fen()}"

    # Also prevent wait_once from moving an enemy piece to attack f1,g1,h1 or f8,g8,h8 while kings walk!
    # We do that simply by locking all enemy pieces? No, just lock e1,e8 after moving and verify!
    # Better: pass king walk squares in a tiny wrapper!
    for k_from, k_to in [(chess.E1, chess.H1), (chess.E8, chess.H8)]:
        eng.locked.discard(k_from)
        p = eng.b.piece_at(k_from)
        col = p.color
        step = 1
        cur = k_from
        while cur != k_to:
            nxt = cur + step
            if eng.b.piece_at(nxt) is not None:
                eng.evacuate(nxt, avoid=eng.locked | {chess.F1, chess.G1, chess.H1, chess.F8, chess.G8, chess.H8})
            # Ensure turn with a wait that does NOT attack nxt!
            if eng.b.turn != col:
                c = eng.b.turn
                wmv = None
                for mv in eng.b.legal_moves:
                    if mv.from_square in eng.locked or mv.to_square in eng.locked: continue
                    if eng.b.is_capture(mv) or eng.b.gives_check(mv): continue
                    if eng.b.piece_at(mv.from_square).piece_type == chess.PAWN: continue
                    tb = eng.b.copy(); tb.push(mv)
                    if not tb.is_attacked_by(c, nxt) and not tb.is_attacked_by(c, k_to):
                        wmv = mv; break
                assert wmv is not None, f"No safe wait during king walk on {eng.b.fen()}"
                eng.push_mv(wmv)
            eng.push_mv(chess.Move(cur, nxt))
            cur = nxt
        eng.locked.add(k_to)
    # Bring White Rook Rd1 -> g1 and Black Rook Rd8 -> g8!
    eng.locked.discard(chess.D1)
    eng.move_officer(chess.D1, chess.G1, avoid=eng.locked)
    eng.locked.add(chess.G1)
    eng.locked.discard(chess.D8)
    eng.move_officer(chess.D8, chess.G8, avoid=eng.locked)
    eng.locked.add(chess.G8)
    # NOW BOTH KINGS ARE 100% LOCKED IN h1 (behind Rg1, Bg2, Qh2) AND h8 (behind rg8, bg7, qh7)!!

    # Unlock pawns on files a..f (keeping a2 locked!)
    eng.locked = {chess.H1, chess.G1, chess.G2, chess.H2, chess.H8, chess.G8, chess.G7, chess.H7, chess.A2}

    # 3. Execute (e, f), (c, d), (a, b) captures!
    if c_ef == 0:
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.F4, chess.E5)
        w_ef = [chess.E5, chess.E4]; b_ef = [chess.F5]
    elif c_ef == 1:
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.E4, chess.F5)
        w_ef = [chess.F5, chess.F2]; b_ef = [chess.E5]
    elif c_ef == 2:
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.E5, chess.F4)
        w_ef = [chess.E4]; b_ef = [chess.F4, chess.F7]
    else:
        eng.move_pawn_1(chess.F7, chess.F6); eng.move_pawn_1(chess.F6, chess.F5)
        eng.move_pawn_1(chess.F2, chess.F3); eng.move_pawn_1(chess.F3, chess.F4)
        eng.move_pawn_1(chess.F5, chess.E4)
        w_ef = [chess.F4]; b_ef = [chess.E4, chess.E5]

    if c_cd == 0:
        eng.move_pawn_1(chess.D2, chess.D3); eng.move_pawn_1(chess.D3, chess.D4)
        eng.move_pawn_1(chess.C7, chess.C6); eng.move_pawn_1(chess.C6, chess.C5)
        eng.move_pawn_1(chess.D4, chess.C5)
        w_cd = [chess.C5, chess.C2]; b_cd = [chess.D7]
    elif c_cd == 1:
        eng.move_pawn_1(chess.C2, chess.C3); eng.move_pawn_1(chess.C3, chess.C4)
        eng.move_pawn_1(chess.D7, chess.D6); eng.move_pawn_1(chess.D6, chess.D5)
        eng.move_pawn_1(chess.C4, chess.D5)
        w_cd = [chess.D5, chess.D2]; b_cd = [chess.C7]
    elif c_cd == 2:
        eng.move_pawn_1(chess.D2, chess.D3); eng.move_pawn_1(chess.D3, chess.D4)
        eng.move_pawn_1(chess.C7, chess.C6); eng.move_pawn_1(chess.C6, chess.C5)
        eng.move_pawn_1(chess.C5, chess.D4)
        w_cd = [chess.C2]; b_cd = [chess.D4, chess.D7]
    else:
        eng.move_pawn_1(chess.C2, chess.C3); eng.move_pawn_1(chess.C3, chess.C4)
        eng.move_pawn_1(chess.D7, chess.D6); eng.move_pawn_1(chess.D6, chess.D5)
        eng.move_pawn_1(chess.D5, chess.C4)
        w_cd = [chess.D2]; b_cd = [chess.C4, chess.C7]

    eng.move_pawn_1(chess.B2, chess.B3); eng.move_pawn_1(chess.B3, chess.B4)
    eng.move_pawn_1(chess.A7, chess.A6); eng.move_pawn_1(chess.A6, chess.A5)
    if c_ab == 0:
        eng.move_pawn_1(chess.B4, chess.A5)
        w_ab = [chess.A5]; b_ab = [chess.B7]
    else:
        eng.move_pawn_1(chess.A5, chess.B4)
        w_ab = []; b_ab = [chess.B4, chess.B7]

    af_pawns = w_ef + b_ef + w_cd + b_cd + w_ab + b_ab
    # Evacuate original c1/c8 bishops off back rank BEFORE promoting onto c8/c1 while b7/d7 pawns exist!
    for bsq in (chess.C1, chess.C8):
        p = eng.b.piece_at(bsq)
        if p and p.piece_type == chess.BISHOP:
            try: eng.evacuate(bsq, avoid=eng.locked | {bsq})
            except Exception: pass
    # Order af_pawns: (c,d) FIRST (d before c so c8/c1 bishops open, AND c2 empties before b1=b!), then (e,f), then (a,b) LAST!
    def af_prio(sq):
        f = chess.square_file(sq)
        return {3: 0, 2: 1, 4: 2, 5: 3, 1: 4, 0: 5}[f]
    af_pawns.sort(key=af_prio)
    assert len(af_pawns) == 8
    for sq in af_pawns:
        psq = eng.march_pawn_to_promo(sq, promo_types[p_idx])
        p_idx += 1
        eng.evacuate(psq, avoid=eng.locked | {psq})

    eng.strip_loops()
    assert eng.b.occupied.bit_count() == 28
    assert len(eng.b.pieces(chess.PAWN, chess.WHITE)) == 1 and eng.b.piece_at(chess.A2) == chess.Piece(chess.PAWN, chess.WHITE)
    assert len(eng.b.pieces(chess.PAWN, chess.BLACK)) == 0
    assert eng.b.piece_at(chess.H1) == chess.Piece(chess.KING, chess.WHITE)
    assert eng.b.piece_at(chess.H8) == chess.Piece(chess.KING, chess.BLACK)
    return eng.b

if __name__ == '__main__':
    verify_four_orientations()
    skels = get_30_skeletons()
    print(f"Testing all {len(skels)} capture-split skeletons from b0...")
    ok = 0
    max_plies = 0
    for s, (cab, ccd, cef, cgh) in sorted(skels.items()):
        # Test with mixed promotions (N, B, R, Q) to stress-test!
        promos = [chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN] * 3
        b = test_one_skeleton(cab, ccd, cef, cgh, promos[:11])
        ok += 1
        max_plies = max(max_plies, len(b.move_stack))
    print(f"[PASS] ALL {ok}/30 capture-split skeletons reached 28 pieces with ONLY a2 pawn left! (max plies={max_plies})")
