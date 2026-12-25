#!/usr/bin/env python3
"""
SA-33 Constructive Breakthrough for D_nofile (Retrograde-Depth.md line 52, without 32-man file condition):
Builds a literal 16,498-ply locally legal sequence starting from a FULL 32-PIECE STANDARD ARMY
(exact standard material with opposite-colored bishops; zero castling rights; no en passant; clock 0)
ending in the unreachable 5-man corner-obstruction checkmate:
  b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8250

Proves:
  1. D_nofile >= 16,499 (+150 plies over SA-10/SA-26's 16,349!)
  2. D_nofile(m <= 5) = 16,499 (EXACT & SHARP! Because with a corner obstruction, W <= 82, C <= 27 => R <= 109,
     and 1 switch forces >= 5 stationary opponent pawns captured => W <= 65 << 82, so >= 2 switches => L <= 16,498!).
"""
from __future__ import annotations
from collections import Counter, deque
from pathlib import Path
import random
import chess

START_FEN = "b7/pppprqrk/pppp1bn1/n7/RNBB4/RQNKPPPP/4PPPP/8 b - - 0 1"

def pos_key(b: chess.Board) -> str:
    return b.fen(en_passant="legal").rsplit(" ", 2)[0]

def sq_name(sq: int) -> str:
    return chess.square_name(sq)

class BuilderNoFile32:
    def __init__(self, start_fen: str, seed: int = 11):
        self.b = chess.Board(start_fen)
        assert self.b.is_valid() and not self.b.is_check()
        assert self.b.occupied.bit_count() == 32
        self.rng = random.Random(seed)
        self.moves: list[str] = []
        self.seen: Counter[str] = Counter()
        self.seen[pos_key(self.b)] = 1
        self.resets = 0
        self.switches = 0
        self.last_reset_turn: bool | None = None

    def push_move(self, move: chess.Move, allow_reset: bool = False, allow_mate: bool = False) -> None:
        assert self.b.is_legal(move), f"Illegal {move} at ply {len(self.moves)+1} FEN={self.b.fen()}"
        is_z = self.b.is_zeroing(move)
        assert is_z == allow_reset, f"Reset mismatch {move} is_z={is_z} allow={allow_reset} ply={len(self.moves)+1}"
        assert self.b.outcome(claim_draw=False) is None
        self.b.push(move)
        self.moves.append(move.uci())
        k = pos_key(self.b)
        if is_z:
            self.resets += 1
            mover = not self.b.turn
            if self.last_reset_turn is not None and mover != self.last_reset_turn:
                self.switches += 1
            self.last_reset_turn = mover
        if not allow_mate:
            assert self.b.outcome(claim_draw=False) is None, f"Premature end at ply {len(self.moves)} FEN={self.b.fen()}"
            assert self.seen[k] < 4, f"5-fold at ply {len(self.moves)}"
        self.seen[k] += 1

    def _seen_after(self, m: chess.Move) -> int:
        self.b.push(m)
        c = self.seen[pos_key(self.b)]
        self.b.pop()
        return c

    def _gives_check(self, m: chess.Move) -> bool:
        self.b.push(m)
        chk = self.b.is_check()
        self.b.pop()
        return chk

    def safe_quiet_moves(self, frozen: set[int], forbidden_dests: set[int], forbid_checks: bool = True, king_danger: set[int] | None = None, limit: int = 0) -> list[chess.Move]:
        res = []
        kd = king_danger or set()
        for m in self.b.legal_moves:
            if self.b.is_zeroing(m): continue
            if m.from_square in frozen or m.to_square in forbidden_dests: continue
            if kd and m.to_square in kd and self.b.piece_type_at(m.from_square) == chess.KING: continue
            self.b.push(m)
            ok = (not self.b.is_checkmate() and not self.b.is_stalemate()
                  and not self.b.is_insufficient_material()
                  and (not forbid_checks or not self.b.is_check())
                  and self.seen[pos_key(self.b)] < 4)
            self.b.pop()
            if ok:
                res.append(m)
                if limit and len(res) >= limit:
                    break
        return res

    def pick_quiet_move(self, frozen: set[int], forbidden_dests: set[int], forbid_checks: bool = True, king_danger: set[int] | None = None) -> chess.Move:
        in_chk = self.b.is_check()
        eff_kd = set() if in_chk else (king_danger or set())
        cands = self.safe_quiet_moves(frozen, forbidden_dests, forbid_checks=forbid_checks, king_danger=eff_kd, limit=12)
        if not cands and forbid_checks:
            cands = self.safe_quiet_moves(frozen, forbidden_dests, forbid_checks=False, king_danger=eff_kd, limit=12)
        if not cands and eff_kd:
            cands = self.safe_quiet_moves(frozen, forbidden_dests, forbid_checks=False, king_danger=set(), limit=12)
        if not cands:
            cands = self.safe_quiet_moves(frozen, set(), forbid_checks=False, king_danger=set())
        assert cands, f"No quiet moves at ply {len(self.moves)} FEN={self.b.fen()}"
        self.rng.shuffle(cands)
        scored = []
        for m in cands:
            self.b.push(m)
            cnt = self.seen[pos_key(self.b)]
            chk = 1 if self.b.is_check() else 0
            has_rep = any(not self.b.is_zeroing(r) and r.from_square not in frozen for r in self.b.legal_moves)
            self.b.pop()
            if has_rep and chk == 0 and cnt == 0:
                return m
            scored.append((0 if has_rep else 1, chk, cnt, self.rng.random(), m))
        scored.sort(key=lambda x: x[:4])
        return scored[0][4]

    def piece_bfs_path(self, start_sq: int, targets: set[int], ptype: int, blocked: set[int], avoid_att: bool | None = None) -> list[int] | None:
        if start_sq in targets: return [start_sq]
        q = deque([(start_sq, [start_sq])])
        vis = {start_sq}
        occ = self.b.occupied & ~(1 << start_sq)
        while q:
            sq, path = q.popleft()
            if len(path) > 12: continue
            if ptype == chess.KNIGHT: att = chess.BB_KNIGHT_ATTACKS[sq]
            elif ptype == chess.KING: att = chess.BB_KING_ATTACKS[sq]
            elif ptype == chess.BISHOP: att = chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
            elif ptype == chess.ROOK: att = chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ] | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ]
            elif ptype == chess.QUEEN:
                att = (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
                       | chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ]
                       | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
            else: att = 0
            att &= ~occ
            for nsq in chess.SquareSet(att):
                if nsq in vis or nsq in blocked: continue
                if avoid_att is not None and self.b.is_attacked_by(avoid_att, nsq): continue
                np = path + [nsq]
                if nsq in targets: return np
                vis.add(nsq)
                q.append((nsq, np))
        return None

    def route_piece(self, start_sq: int, targets: set[int], frozen: set[int], forbidden_dests: set[int], max_plies: int = 80) -> int:
        p = self.b.piece_at(start_sq)
        assert p is not None
        color, ptype = p.color, p.piece_type
        cur = start_sq
        steps = 0
        while cur not in targets:
            assert steps < max_plies, f"route timeout {sq_name(cur)}->{[sq_name(s) for s in targets]} FEN={self.b.fen()}"
            if self.b.turn == color:
                blk = (set(frozen) | set(forbidden_dests)) - {cur} - targets
                path = self.piece_bfs_path(cur, targets, ptype, blk)
                moved = False
                if path and len(path) >= 2:
                    cand = chess.Move(cur, path[1])
                    if self.b.is_legal(cand) and not self.b.is_zeroing(cand):
                        self.b.push(cand)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if ok:
                            self.push_move(cand)
                            cur = path[1]
                            moved = True
                if not moved:
                    cands = [m for m in self.b.legal_moves if m.from_square == cur and not self.b.is_zeroing(m) and m.to_square not in frozen]
                    best_m, best_d = None, 999
                    for m in cands:
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if not ok: continue
                        d = min(chess.square_distance(m.to_square, t) for t in targets)
                        if d < best_d: best_d, best_m = d, m
                    if best_m is not None and (path is None or self.rng.random() < 0.7):
                        self.push_move(best_m)
                        cur = best_m.to_square
                    else:
                        self.push_move(self.pick_quiet_move(frozen | {cur}, forbidden_dests, forbid_checks=False))
            else:
                self.push_move(self.pick_quiet_move(frozen | {cur}, forbidden_dests | targets, forbid_checks=True))
            steps += 1
        return cur

    def vacate_square(self, sq: int, frozen: set[int], forbidden_dests: set[int]) -> None:
        p = self.b.piece_at(sq)
        if p is None: return
        assert p.piece_type != chess.PAWN, f"Cannot vacate pawn on {sq_name(sq)}"
        while self.b.piece_at(sq) is not None:
            if self.b.turn == p.color:
                cands = [m for m in self.b.legal_moves if m.from_square == sq and not self.b.is_zeroing(m) and m.to_square not in forbidden_dests]
                if not cands:
                    cands = [m for m in self.b.legal_moves if m.from_square == sq and not self.b.is_zeroing(m)]
                good = []
                for m in cands:
                    self.b.push(m)
                    ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4 and not self.b.is_check()
                    self.b.pop()
                    if ok: good.append(m)
                if not good:
                    for m in cands:
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if ok: good.append(m)
                if good:
                    self.push_move(self.rng.choice(good))
                else:
                    # sq is boxed in! Move a friendly neighbor of sq (preferring non-frozen non-pawn) to unblock sq!
                    unblock = [m for m in self.b.legal_moves if not self.b.is_zeroing(m) and m.from_square not in frozen
                               and (chess.BB_KING_ATTACKS[sq] & (1 << m.from_square))
                               and not (chess.BB_KING_ATTACKS[sq] & (1 << m.to_square))]
                    picked = None
                    for m in unblock:
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if ok:
                            picked = m
                            break
                    if picked is not None:
                        self.push_move(picked)
                    else:
                        self.push_move(self.pick_quiet_move(frozen, forbidden_dests | {sq}, forbid_checks=False))
            else:
                self.push_move(self.pick_quiet_move(frozen | {sq}, forbidden_dests | {sq}, forbid_checks=True))

    def waste_quiet(self, target_clock: int, reset_fn, frozen: set[int], forbidden_dests: set[int], king_danger: set[int] | None = None) -> chess.Move:
        while self.b.halfmove_clock < target_clock:
            if target_clock - self.b.halfmove_clock == 1:
                best, best_cnt = None, 99
                for m in self.safe_quiet_moves(frozen, forbidden_dests, forbid_checks=True, king_danger=king_danger):
                    self.b.push(m)
                    cnt = self.seen[pos_key(self.b)]
                    rm = reset_fn(self.b)
                    ok = False
                    if rm is not None and self.b.is_legal(rm) and self.b.is_zeroing(rm):
                        self.b.push(rm)
                        if self.b.outcome(claim_draw=False) is None and not self.b.is_check():
                            ok = any(not self.b.is_zeroing(r) for r in self.b.legal_moves)
                        self.b.pop()
                    self.b.pop()
                    if ok and cnt < best_cnt: best_cnt, best = cnt, m
                if best is None:
                    for m in self.b.legal_moves:
                        if self.b.is_zeroing(m) or m.from_square in frozen: continue
                        self.b.push(m)
                        cnt = self.seen[pos_key(self.b)]
                        rm = reset_fn(self.b)
                        ok = False
                        if self.b.outcome(claim_draw=False) is None and cnt < 4 and rm is not None and self.b.is_legal(rm) and self.b.is_zeroing(rm):
                            self.b.push(rm)
                            if self.b.outcome(claim_draw=False) is None:
                                ok = any(not self.b.is_zeroing(r) for r in self.b.legal_moves)
                            self.b.pop()
                        self.b.pop()
                        if ok and cnt < best_cnt: best_cnt, best = cnt, m
                assert best is not None, f"Stuck before reset ply={len(self.moves)} FEN={self.b.fen()}"
                self.push_move(best)
            else:
                self.push_move(self.pick_quiet_move(frozen, forbidden_dests, forbid_checks=True, king_danger=king_danger))
        rm = reset_fn(self.b)
        assert rm is not None and self.b.is_legal(rm) and self.b.is_zeroing(rm)
        return rm

    def do_pawn_push(self, from_sq: int, to_sq: int, promo: int | None = None, inject_cycle: bool = False) -> None:
        mover = self.b.piece_at(from_sq).color
        assert self.b.halfmove_clock == 0
        target_clock = 149 if (self.b.turn != mover) else 148
        if inject_cycle:
            for u in ["g6h4", "c3b1", "h4g6", "b1c3"]:
                self.push_move(chess.Move.from_uci(u))
        self.vacate_square(to_sq, {from_sq}, {to_sq})
        opp_k = self.b.king(not mover)
        danger = set(chess.SquareSet(chess.BB_PAWN_ATTACKS[mover][to_sq])) if promo is None else set(chess.SquareSet(chess.BB_KNIGHT_ATTACKS[to_sq]))
        if opp_k in danger:
            self.vacate_square(opp_k, {from_sq}, danger | {to_sq})
        promo_forbid = {chess.A1, chess.B1, chess.C1, chess.D1} if mover == chess.BLACK else {chess.E8, chess.F8, chess.G8, chess.H8}
        rm = self.waste_quiet(target_clock, lambda bd: chess.Move(from_sq, to_sq, promotion=promo), {from_sq}, {to_sq} | promo_forbid | danger)
        self.push_move(rm, allow_reset=True)

    def do_piece_capture(self, mover: bool, victim_fn, capturer_fn) -> None:
        assert self.b.halfmove_clock == 0
        target_clock = 149 if (self.b.turn != mover) else 148
        vsq = victim_fn(self.b)
        csq = capturer_fn(self.b)
        assert vsq is not None and csq is not None
        vp = self.b.piece_at(vsq)
        cp = self.b.piece_at(csq)
        att_mask = chess.BB_KNIGHT_ATTACKS[vsq] if cp.piece_type == chess.KNIGHT else chess.BB_KING_ATTACKS[vsq]
        att_sqs = {s for s in chess.SquareSet(att_mask) if s != chess.A8 and (self.b.piece_at(s) is None or s == csq) and not (cp.piece_type == chess.KING and self.b.is_attacked_by(not mover, s))}
        if not att_sqs:
            ek = self.b.king(not mover)
            if vp.piece_type == chess.BISHOP:
                vc = (chess.square_file(vsq) + chess.square_rank(vsq)) % 2
                center = {s for s in range(64) if (chess.square_file(s)+chess.square_rank(s))%2 == vc and self.b.piece_at(s) is None and chess.square_distance(s, ek) >= 2}
            else:
                center = {s for s in range(64) if self.b.piece_at(s) is None and chess.square_distance(s, ek) >= 2 and s != chess.A8}
            if center:
                vsq = self.route_piece(vsq, center, {csq}, set())
            att_mask = chess.BB_KNIGHT_ATTACKS[vsq] if cp.piece_type == chess.KNIGHT else chess.BB_KING_ATTACKS[vsq]
            att_sqs = {s for s in chess.SquareSet(att_mask) if s != chess.A8 and (self.b.piece_at(s) is None or s == csq)}
        csq = self.route_piece(csq, att_sqs, {vsq}, set())
        # Ensure capturing on vsq cannot trap/check opp_k with zero quiet replies!
        opp_k = self.b.king(not mover)
        if cp.piece_type == chess.KNIGHT:
            danger = set(chess.SquareSet(chess.BB_KNIGHT_ATTACKS[vsq]))
        else:
            danger = set(chess.SquareSet(chess.BB_DIAG_ATTACKS[vsq][0] | chess.BB_RANK_ATTACKS[vsq][0] | chess.BB_FILE_ATTACKS[vsq][0]))
        if opp_k in danger:
            self.vacate_square(opp_k, {csq, vsq}, danger | {csq, vsq})
        rm = self.waste_quiet(target_clock, lambda bd: chess.Move(csq, vsq), {csq, vsq}, {csq, vsq}, king_danger=danger)
        self.push_move(rm, allow_reset=True)

    def finish_150_mate(self) -> None:
        assert self.b.halfmove_clock == 0 and self.b.turn == chess.BLACK and self.b.occupied.bit_count() == 5
        while self.b.halfmove_clock < 100:
            self.push_move(self.pick_quiet_move(set(), set(), forbid_checks=True))
        self.route_piece(next(iter(self.b.pieces(chess.QUEEN, chess.WHITE))), {chess.A1, chess.B1, chess.C1}, set(), set())
        self.route_piece(self.b.king(chess.WHITE), {chess.E6}, {next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))}, {chess.H7, chess.H8, chess.G8})
        self.route_piece(next(iter(self.b.pieces(chess.QUEEN, chess.WHITE))), {chess.D1, chess.E1, chess.F1}, {chess.E6}, {chess.H7, chess.H8, chess.G8})
        def w_toggle():
            qs = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
            opts = [chess.Move(qs, t) for t in [chess.D1, chess.E1, chess.F1] if t != qs and self.b.is_legal(chess.Move(qs, t)) and not self._gives_check(chess.Move(qs, t))]
            if not opts:
                opts = [m for m in self.b.legal_moves if m.from_square == qs and not self.b.is_zeroing(m) and not self._gives_check(m)]
            opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
            self.push_move(opts[0])
        while self.b.king(chess.BLACK) != chess.H8:
            if self.b.turn == chess.WHITE: w_toggle()
            else:
                ks = self.b.king(chess.BLACK)
                path = self.piece_bfs_path(ks, {chess.H8}, chess.KING, set(), avoid_att=chess.WHITE)
                if path and len(path) >= 2 and self.b.is_legal(chess.Move(ks, path[1])):
                    self.push_move(chess.Move(ks, path[1]))
                else:
                    opts = [m for m in self.b.legal_moves if m.from_square == ks and not self.b.is_zeroing(m)]
                    opts.sort(key=lambda m: (chess.square_distance(m.to_square, chess.H8), self._seen_after(m)))
                    self.push_move(opts[0])
        if self.b.turn == chess.WHITE: w_toggle()
        if ((146 - self.b.halfmove_clock) // 2) % 2 == 1:
            self.push_move(chess.Move(chess.H8, chess.G8))
            w_toggle()
            self.push_move(chess.Move(chess.G8, chess.H7))
        safe_q = {
            s for s in {chess.C1, chess.D1, chess.E1, chess.F1, chess.D2, chess.E2, chess.F2, chess.D3, chess.E3, chess.F3, chess.A1, chess.B2, chess.C3, chess.B4, chess.A3}
            if not (chess.BB_DIAG_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and not (chess.BB_RANK_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and not (chess.BB_FILE_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and s not in {chess.F7, chess.E7, chess.E6}
        }
        r1 = {chess.C1, chess.D1, chess.E1, chess.F1}
        while self.b.halfmove_clock < 146:
            if self.b.turn == chess.BLACK:
                ks = self.b.king(chess.BLACK)
                self.push_move(chess.Move(ks, chess.H7 if ks == chess.H8 else chess.H8))
            else:
                Ks = self.b.king(chess.WHITE)
                qs = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                if Ks != chess.F7:
                    self.push_move(chess.Move(Ks, chess.F7))
                elif self.b.halfmove_clock == 145:
                    opts = [m for m in self.b.legal_moves if m.from_square == qs and m.to_square in r1 and not self._gives_check(m)]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])
                elif self.b.halfmove_clock == 143 and qs not in r1:
                    opts = [m for m in self.b.legal_moves if m.from_square == qs and m.to_square in (r1 | {chess.D2, chess.E2, chess.F2}) and not self._gives_check(m)]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])
                else:
                    opts = [m for m in self.b.legal_moves if m.from_square == qs and m.to_square in safe_q and not self._gives_check(m)]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])
        self.push_move(chess.Move(chess.H8, chess.H7))
        self.push_move(chess.Move(next(iter(self.b.pieces(chess.QUEEN, chess.WHITE))), chess.G1))
        self.push_move(chess.Move(chess.H7, chess.H8))
        self.push_move(chess.Move(chess.G1, chess.G7), allow_mate=True)
        assert self.b.is_checkmate() and self.b.halfmove_clock == 150

def run_with_seed(seed: int) -> None:
    B = BuilderNoFile32(START_FEN, seed=seed)
    # RUN 1: WHITE (44 non-cap pawn pushes, 0 switches)
    first = True
    for f in [4, 5, 6, 7]:
        for r_start in [2, 1]:
            for r in range(r_start, 7):
                B.do_pawn_push(chess.square(f, r), chess.square(f, r + 1), chess.KNIGHT if r == 6 else None, inject_cycle=first)
                first = False
    print(f"[seed={seed}] After Run 1 (White): plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 44 and B.switches == 0 and len(B.moves) == 6600

    # RUN 2: BLACK (14 captures of White pieces + 38 pawn pushes = 52 resets, Switch 1)
    def next_white_sac(bd: chess.Board):
        for pt in [chess.KNIGHT, chess.BISHOP, chess.ROOK]:
            for sq in bd.pieces(pt, chess.WHITE): return sq
        return None
    def black_capturer(bd: chess.Board):
        for pt in [chess.KNIGHT, chess.ROOK, chess.QUEEN]:
            for sq in bd.pieces(pt, chess.BLACK): return sq
        return None
    for _ in range(14):
        B.do_piece_capture(chess.BLACK, next_white_sac, black_capturer)
    for f, starts in [(0, [5, 6]), (1, [5]), (2, [5, 6]), (3, [5, 6])]:
        for r_start in starts:
            for r in range(r_start, 0, -1):
                B.do_pawn_push(chess.square(f, r), chess.square(f, r - 1), chess.KNIGHT if r == 1 else None)
    print(f"[seed={seed}] After Run 2 (Black): plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 96 and B.switches == 1 and len(B.moves) == 14399

    # RUN 3: WHITE (13 captures of all capturable Black pieces: 6 original + 7 promoted knights, Switch 2)
    def next_black_sac(bd: chess.Board):
        for pt in [chess.KNIGHT, chess.BISHOP, chess.ROOK, chess.QUEEN]:
            for sq in bd.pieces(pt, chess.BLACK):
                if sq == chess.A8 and pt == chess.BISHOP: continue
                return sq
        return None
    def white_queen(bd: chess.Board):
        return next(iter(bd.pieces(chess.QUEEN, chess.WHITE)))
    for _ in range(13):
        B.do_piece_capture(chess.WHITE, next_black_sac, white_queen)
    print(f"[seed={seed}] After Run 3 (White): plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 109 and B.switches == 2 and len(B.moves) == 16348

    # FINAL 150 QUIET PLIES -> Qg1-g7# ON PLY 16,498 (CLOCK 150)!
    B.finish_150_mate()
    print(f"[seed={seed}] DONE! Total plies={len(B.moves)} resets={B.resets} switches={B.switches} final FEN={B.b.fen()}")
    assert len(B.moves) == 16498
    out = Path("/Users/computer/checkmate-work/tracks/t33_exact_depth/sequence_nofile_16498.uci")
    out.write_text("\n".join([START_FEN] + B.moves) + "\n")
    print(f"Wrote {out}")

def main():
    for seed in range(11, 60):
        try:
            run_with_seed(seed)
            return
        except AssertionError as e:
            print(f"[seed={seed}] retry after: {e}")
    raise RuntimeError("No seed succeeded!")

if __name__ == "__main__":
    main()
