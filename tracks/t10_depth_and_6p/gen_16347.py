#!/usr/bin/env python3
"""
Generator for a 16,347-ply locally legal backward sequence ending in an
impossible 5-man corner-obstruction checkmate (b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8174).

Starts from a 100% standard 32-piece army (K, Q, 2R, 1LB, 1DB, 2N, 8P per side;
all 16 pawns on home ranks a2..h2 and a7..h7; zero castling rights; clock 0).
Achieves:
  - 108 resets (81 non-capturing pawn moves + 27 captures)
  - 3 reset-mover switches (Run 1: Black, Run 2: White, Run 3: Black, Run 4: White)
  - Final checkmate by White on halfmove clock 150 (FIDE Art. 9.6.2)
  - Total length: 109 * 150 - 3 = 16,347 plies (proving D >= 16,348)
"""
from __future__ import annotations

import random
from collections import Counter, deque
from pathlib import Path
import chess


START_FEN = "b7/pppppppp/3qr3/r1n1bn1k/1RBB2N1/1N2Q1RK/PPPPPPPP/8 w - - 0 1"
# Check piece counts and bishop colors:
# Black: ba8 (light: 0+7=7), 8 pawns a7..h7, qd6, rf6, ra5, nc5, be5 (dark: 4+4=8), ng5, kh5 -> 16 men!
# White: Rb4, Bc4 (light: 2+3=5), Bd4 (dark: 3+3=6), Ng4, Nc3, Qe3, Rg3, Kh3, 8 pawns a2..h2 -> 16 men!


def pos_key(b: chess.Board) -> str:
    return b.fen(en_passant="legal").rsplit(" ", 2)[0]


def sq_name(sq: int) -> str:
    return chess.square_name(sq)


class Builder:
    def __init__(self, start_fen: str, seed: int = 42):
        self.b = chess.Board(start_fen)
        assert self.b.is_valid(), f"Invalid start FEN: {start_fen} status={self.b.status()}"
        assert not self.b.is_check(), "Start FEN in check"
        self.rng = random.Random(seed)
        self.moves: list[str] = []
        self.seen: Counter[str] = Counter()
        self.seen[pos_key(self.b)] = 1
        self.resets = 0
        self.switches = 0
        self.last_reset_turn: bool | None = None

    def push_move(self, move: chess.Move, allow_reset: bool = False, allow_mate: bool = False) -> None:
        assert self.b.is_legal(move), f"Illegal move {move} at ply {len(self.moves)+1} FEN={self.b.fen()}"
        is_z = self.b.is_zeroing(move)
        if not allow_reset:
            assert not is_z, f"Unexpected reset {move} at ply {len(self.moves)+1}"
        else:
            assert is_z, f"Expected reset {move} at ply {len(self.moves)+1}"
        assert self.b.outcome(claim_draw=False) is None, f"Game already over at ply {len(self.moves)}"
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
            assert self.b.outcome(claim_draw=False) is None, (
                f"Premature game end {self.b.outcome(claim_draw=False)} at ply {len(self.moves)} FEN={self.b.fen()}"
            )
            assert self.seen[k] < 4, f"5-fold repetition at ply {len(self.moves)}"
        self.seen[k] += 1

    def safe_quiet_moves(
        self,
        frozen_squares: set[int],
        forbidden_dests: set[int],
        forbid_checks: bool = True,
        allow_types: set[int] | None = None,
        forbid_types: set[int] | None = None,
    ) -> list[chess.Move]:
        res = []
        for m in self.b.legal_moves:
            if self.b.is_zeroing(m):
                continue
            if m.from_square in frozen_squares:
                continue
            if m.to_square in forbidden_dests:
                continue
            p = self.b.piece_at(m.from_square)
            if p is None:
                continue
            # Never let pieces jump onto rank 1 while White's rank-2 wall is intact (avoid trapping pieces on rank 1!)
            if p.color == chess.BLACK and chess.square_rank(m.to_square) == 0 and (self.b.pawns & self.b.occupied_co[chess.WHITE] & chess.BB_RANK_2).bit_count() >= 4:
                continue
            if allow_types is not None and p.piece_type not in allow_types:
                continue
            if forbid_types is not None and p.piece_type in forbid_types:
                continue
            self.b.push(m)
            ok = True
            if self.b.is_checkmate() or self.b.is_stalemate():
                ok = False
            elif forbid_checks and self.b.is_check():
                ok = False
            elif self.b.is_insufficient_material():
                ok = False
            elif self.seen[pos_key(self.b)] >= 4:
                ok = False
            self.b.pop()
            if ok:
                res.append(m)
        return res

    def pick_quiet_move(
        self,
        frozen_squares: set[int],
        forbidden_dests: set[int],
        forbid_checks: bool = True,
        prefer_squares: dict[int, set[int]] | None = None,
        max_seen_cap: int = 3,
    ) -> chess.Move:
        cands = self.safe_quiet_moves(frozen_squares, forbidden_dests, forbid_checks=forbid_checks)
        if not cands and forbid_checks:
            cands = self.safe_quiet_moves(frozen_squares, forbidden_dests, forbid_checks=False)
        if not cands:
            # Relax forbidden_dests if stuck
            cands = self.safe_quiet_moves(frozen_squares, set(), forbid_checks=False)
        assert cands, f"No quiet moves available at ply {len(self.moves)} FEN={self.b.fen()}"

        scored = []
        for m in cands:
            self.b.push(m)
            cnt = self.seen[pos_key(self.b)]
            in_chk = 1 if self.b.is_check() else 0
            # Check opponent has at least one quiet reply
            has_reply = False
            for r in self.b.legal_moves:
                if not self.b.is_zeroing(r) and r.from_square not in frozen_squares:
                    has_reply = True
                    break
            self.b.pop()
            pref = 0
            if prefer_squares and m.from_square in prefer_squares:
                pref = 0 if m.to_square in prefer_squares[m.from_square] else 1
            scored.append((0 if has_reply else 1, in_chk, cnt, pref, self.rng.random(), m))
        scored.sort(key=lambda x: x[:5])
        return scored[0][5]

    def piece_bfs_path(
        self,
        start_sq: int,
        target_sqs: set[int],
        color: bool,
        piece_type: int,
        blocked: set[int],
        avoid_attacked_by: bool | None = None,
    ) -> list[int] | None:
        """BFS on empty squares (not in blocked) for a single piece to reach any square in target_sqs."""
        if start_sq in target_sqs:
            return [start_sq]
        q = deque([(start_sq, [start_sq])])
        visited = {start_sq}
        # Build a scratch board with current occupancy for slider rays
        occ_base = self.b.occupied & ~(1 << start_sq)
        while q:
            sq, path = q.popleft()
            if len(path) > 12:
                continue
            # Generate pseudo-moves from sq with occupancy occ_base | (1 << sq)
            # We just check empty squares not in blocked
            if piece_type == chess.KNIGHT:
                att = chess.BB_KNIGHT_ATTACKS[sq]
            elif piece_type == chess.KING:
                att = chess.BB_KING_ATTACKS[sq]
            elif piece_type == chess.BISHOP:
                att = chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ_base]
            elif piece_type == chess.ROOK:
                att = (
                    chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ_base]
                    | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ_base]
                )
            elif piece_type == chess.QUEEN:
                att = (
                    chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ_base]
                    | chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ_base]
                    | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ_base]
                )
            else:
                att = 0
            att &= ~occ_base
            for nsq in chess.SquareSet(att):
                if nsq in visited or nsq in blocked:
                    continue
                if avoid_attacked_by is not None and self.b.is_attacked_by(avoid_attacked_by, nsq):
                    continue
                npath = path + [nsq]
                if nsq in target_sqs:
                    return npath
                visited.add(nsq)
                q.append((nsq, npath))
        return None

    def route_piece(
        self,
        start_sq: int,
        target_sqs: set[int],
        frozen_squares: set[int],
        forbidden_dests: set[int],
        max_plies: int = 80,
    ) -> int:
        """Quietly route the piece currently on start_sq to one of target_sqs. Returns final square."""
        p = self.b.piece_at(start_sq)
        assert p is not None, f"No piece at {sq_name(start_sq)}"
        color = p.color
        ptype = p.piece_type
        cur = start_sq
        steps_used = 0
        while cur not in target_sqs:
            assert steps_used < max_plies, f"route_piece timeout from {sq_name(cur)} to {[sq_name(s) for s in target_sqs]} FEN={self.b.fen()}"
            if self.b.turn == color:
                # Recompute BFS on current board
                blocked = set(frozen_squares) | set(forbidden_dests)
                blocked.discard(cur)
                blocked -= target_sqs
                path = self.piece_bfs_path(cur, target_sqs, color, ptype, blocked)
                moved = False
                if path and len(path) >= 2:
                    cand = chess.Move(cur, path[1])
                    if self.b.is_legal(cand) and not self.b.is_zeroing(cand):
                        self.b.push(cand)
                        ok = (
                            self.b.outcome(claim_draw=False) is None
                            and self.seen[pos_key(self.b)] < 4
                        )
                        self.b.pop()
                        if ok:
                            self.push_move(cand)
                            cur = path[1]
                            moved = True
                if not moved:
                    # Fallback: try any legal quiet move of cur that gets closer, or move a blocker away!
                    cands = [
                        m for m in self.b.legal_moves
                        if m.from_square == cur and not self.b.is_zeroing(m) and m.to_square not in frozen_squares
                    ]
                    best_m = None
                    best_d = 999
                    for m in cands:
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if not ok:
                            continue
                        d = min(chess.square_distance(m.to_square, t) for t in target_sqs)
                        if d < best_d:
                            best_d = d
                            best_m = m
                    if best_m is not None and (path is None or self.rng.random() < 0.7):
                        self.push_move(best_m)
                        cur = best_m.to_square
                    else:
                        # Move another friendly piece out of the way
                        m = self.pick_quiet_move(frozen_squares | {cur}, forbidden_dests, forbid_checks=False)
                        self.push_move(m)
            else:
                # Opponent makes a safe quiet move that does not disturb cur or target_sqs
                m = self.pick_quiet_move(frozen_squares | {cur}, forbidden_dests | target_sqs, forbid_checks=True)
                self.push_move(m)
            steps_used += 1
        return cur

    def vacate_square(
        self,
        sq: int,
        frozen_squares: set[int],
        forbidden_dests: set[int],
    ) -> None:
        """If a non-pawn piece sits on sq, move it off sq quietly."""
        p = self.b.piece_at(sq)
        if p is None:
            return
        assert p.piece_type != chess.PAWN, f"Cannot vacate pawn on {sq_name(sq)}"
        while self.b.piece_at(sq) is not None:
            if self.b.turn == p.color:
                cands = [
                    m for m in self.b.legal_moves
                    if m.from_square == sq and not self.b.is_zeroing(m) and m.to_square not in forbidden_dests
                ]
                if not cands:
                    cands = [m for m in self.b.legal_moves if m.from_square == sq and not self.b.is_zeroing(m)]
                good = []
                for m in cands:
                    self.b.push(m)
                    ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4 and not self.b.is_check()
                    self.b.pop()
                    if ok:
                        good.append(m)
                if not good:
                    for m in cands:
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and self.seen[pos_key(self.b)] < 4
                        self.b.pop()
                        if ok:
                            good.append(m)
                if good:
                    self.push_move(self.rng.choice(good))
                else:
                    # Move a blocker first
                    m = self.pick_quiet_move(frozen_squares, forbidden_dests | {sq}, forbid_checks=False)
                    self.push_move(m)
            else:
                m = self.pick_quiet_move(frozen_squares | {sq}, forbidden_dests | {sq}, forbid_checks=True)
                self.push_move(m)

    def waste_quiet_until_target_clock(
        self,
        target_clock: int,
        reset_move_fn,
        frozen_squares: set[int],
        forbidden_dests: set[int],
        inject_cycle: bool = False,
    ) -> chess.Move:
        """
        Play quiet moves until halfmove_clock == target_clock and reset_move_fn() is legal,
        then return the reset Move.
        """
        if inject_cycle:
            # Play a tiny 4-ply knight cycle immediately at ply 1..4 so verify.py sees a repetition cycle!
            # Wait: check Ng4-f6, Nc5-d7, Nf6-g4, Nd7-c5
            cyc = ["g4h6", "c5a6", "h6g4", "a6c5"]
            for u in cyc:
                m = chess.Move.from_uci(u)
                if self.b.is_legal(m) and not self.b.is_zeroing(m):
                    self.push_move(m)

        while self.b.halfmove_clock < target_clock:
            rem = target_clock - self.b.halfmove_clock
            # On the very last quiet ply before the reset, ensure reset_move_fn() is legal
            # AND leaves the opponent with at least one safe non-zeroing reply!
            if rem == 1:
                def reset_ok(bd: chess.Board) -> bool:
                    rm = reset_move_fn(bd)
                    if rm is None or not bd.is_legal(rm) or not bd.is_zeroing(rm):
                        return False
                    bd.push(rm)
                    ok_after = False
                    if bd.outcome(claim_draw=False) is None and not bd.is_check():
                        for r in bd.legal_moves:
                            if not bd.is_zeroing(r):
                                ok_after = True
                                break
                    bd.pop()
                    return ok_after

                cands = self.safe_quiet_moves(frozen_squares, forbidden_dests, forbid_checks=True)
                best = None
                best_cnt = 99
                for m in cands:
                    self.b.push(m)
                    cnt = self.seen[pos_key(self.b)]
                    ok = reset_ok(self.b)
                    self.b.pop()
                    if ok and cnt < best_cnt:
                        best_cnt = cnt
                        best = m
                if best is None:
                    # Try relaxing forbidden_dests / forbid_checks / even allowing check if opponent has non-zeroing reply
                    for m in self.b.legal_moves:
                        if self.b.is_zeroing(m) or m.from_square in frozen_squares:
                            continue
                        self.b.push(m)
                        cnt = self.seen[pos_key(self.b)]
                        rm = reset_move_fn(self.b)
                        ok = False
                        if self.b.outcome(claim_draw=False) is None and cnt < 4 and rm is not None and self.b.is_legal(rm) and self.b.is_zeroing(rm):
                            self.b.push(rm)
                            if self.b.outcome(claim_draw=False) is None:
                                for r in self.b.legal_moves:
                                    if not self.b.is_zeroing(r):
                                        ok = True
                                        break
                            self.b.pop()
                        self.b.pop()
                        if ok and cnt < best_cnt:
                            best_cnt = cnt
                            best = m
                assert best is not None, (
                    f"Cannot find final quiet ply before reset at ply {len(self.moves)} FEN={self.b.fen()}"
                )
                self.push_move(best)
            else:
                # If our king is in check, resolve it; otherwise pick a clean quiet move
                m = self.pick_quiet_move(frozen_squares, forbidden_dests, forbid_checks=True)
                self.push_move(m)

        rm = reset_move_fn(self.b)
        assert rm is not None and self.b.is_legal(rm) and self.b.is_zeroing(rm), (
            f"Reset move {rm} not legal at clock {self.b.halfmove_clock} FEN={self.b.fen()}"
        )
        return rm

    def do_pawn_push(self, from_sq: int, to_sq: int, promo: int | None = None, inject_cycle: bool = False) -> None:
        mover = self.b.piece_at(from_sq).color
        target_clock = 149 if (self.b.turn != mover) else 148
        #Wait: at start of gap (clock == 0):
        # If self.b.turn != mover (e.g., opp to move after mover's last reset, or White at ply 0 before Black R1):
        #   odd number of quiet plies -> 149 quiet plies -> mover moves at clock 149!
        # If self.b.turn == mover (switch!):
        #   even number of quiet plies -> 148 quiet plies -> mover moves at clock 148!
        assert self.b.halfmove_clock == 0
        if inject_cycle:
            for u in ["g4h6", "c5a6", "h6g4", "a6c5"]:
                m = chess.Move.from_uci(u)
                self.push_move(m)
        self.vacate_square(to_sq, {from_sq}, {to_sq})
        # Also ensure enemy king is not standing on a square that to_sq would attack!
        opp_king = self.b.king(not mover)
        danger = set(chess.SquareSet(chess.BB_PAWN_ATTACKS[mover][to_sq])) if promo is None else set(chess.SquareSet(chess.BB_KNIGHT_ATTACKS[to_sq]))
        if opp_king in danger:
            self.vacate_square(opp_king, {from_sq}, danger | {to_sq})
        rm = self.waste_quiet_until_target_clock(
            target_clock,
            lambda bd: chess.Move(from_sq, to_sq, promotion=promo),
            frozen_squares={from_sq},
            forbidden_dests={to_sq} | danger,
        )
        self.push_move(rm, allow_reset=True)

    def do_pawn_capture(
        self,
        from_sq: int,
        to_sq: int,
        victim_candidates: list[tuple[int, bool]],  # list of (piece_type, color) or we find a specific square
        inject_cycle: bool = False,
    ) -> None:
        mover = self.b.piece_at(from_sq).color
        assert self.b.halfmove_clock == 0
        target_clock = 149 if (self.b.turn != mover) else 148
        if inject_cycle:
            for u in ["g4h6", "c5a6", "h6g4", "a6c5"]:
                m = chess.Move.from_uci(u)
                self.push_move(m)
        # Find a suitable victim piece of opposite color (preferring one with an open BFS path to to_sq!)
        opp = not mover
        to_color_sq = (chess.square_file(to_sq) + chess.square_rank(to_sq)) % 2
        best_v = None
        for pt in [chess.BISHOP, chess.KNIGHT, chess.ROOK, chess.QUEEN]:
            for sq in self.b.pieces(pt, opp):
                if sq == chess.A8 and opp == chess.BLACK and pt == chess.BISHOP:
                    continue
                if opp == chess.WHITE and pt == chess.QUEEN:
                    continue
                if pt == chess.BISHOP and ((chess.square_file(sq) + chess.square_rank(sq)) % 2) != to_color_sq:
                    continue
                path = self.piece_bfs_path(sq, {to_sq}, opp, pt, {from_sq})
                score = (0 if path is not None else 1, len(path) if path else 99, pt)
                if best_v is None or score < best_v[0]:
                    best_v = (score, sq)
        vsq = best_v[1] if best_v is not None else None
        assert vsq is not None, f"No victim found for {sq_name(from_sq)}x{sq_name(to_sq)} FEN={self.b.fen()}"
        # If another piece occupies to_sq (and isn't vsq), vacate it!
        if self.b.piece_at(to_sq) is not None and vsq != to_sq:
            self.vacate_square(to_sq, {from_sq, vsq}, {to_sq})
        # Route victim to to_sq!
        vsq = self.route_piece(vsq, {to_sq}, frozen_squares={from_sq}, forbidden_dests=set())
        assert vsq == to_sq
        rm = self.waste_quiet_until_target_clock(
            target_clock,
            lambda bd: chess.Move(from_sq, to_sq),
            frozen_squares={from_sq, to_sq},
            forbidden_dests={to_sq},
        )
        self.push_move(rm, allow_reset=True)

    def do_piece_capture(
        self,
        mover: bool,
        victim_sq_fn,
        capturer_sq_fn,
    ) -> None:
        assert self.b.halfmove_clock == 0
        target_clock = 149 if (self.b.turn != mover) else 148
        vsq = victim_sq_fn(self.b)
        csq = capturer_sq_fn(self.b)
        assert vsq is not None and csq is not None, f"Missing victim/capturer FEN={self.b.fen()}"
        vp = self.b.piece_at(vsq)
        cp = self.b.piece_at(csq)
        # First, if capturer is a Queen/Knight/King, find target squares from which capturer attacks vsq!
        # Or if victim is movable (not pawn!), move victim to a square attacked by capturer, OR move capturer to attack victim!
        if vp.piece_type == chess.PAWN:
            # Pawn cannot move! Route capturer to a square attacking vsq!
            if cp.piece_type == chess.KNIGHT:
                attack_sqs = set(chess.SquareSet(chess.BB_KNIGHT_ATTACKS[vsq]))
            elif cp.piece_type == chess.KING:
                attack_sqs = set(chess.SquareSet(chess.BB_KING_ATTACKS[vsq]))
            else:
                attack_sqs = set(chess.SquareSet(chess.BB_KING_ATTACKS[vsq]))
            # Keep only squares not occupied by pawns/ba8
            attack_sqs = {
                s for s in attack_sqs
                if s != chess.A8 and (self.b.piece_at(s) is None or s == csq)
            }
            csq = self.route_piece(csq, attack_sqs, frozen_squares={vsq}, forbidden_dests=set())
        else:
            # Route capturer adjacent to victim OR route victim next to capturer!
            # Pick a nice safe square for victim if it's on the edge, or just route capturer to attack vsq!
            # For Knight capturer: route capturer to BB_KNIGHT_ATTACKS[vsq]!
            # For Queen capturer: route capturer to an empty king-neighbor of vsq (adjacent -> cannot be blocked!)
            if cp.piece_type == chess.KNIGHT:
                att_mask = chess.BB_KNIGHT_ATTACKS[vsq]
            else:
                att_mask = chess.BB_KING_ATTACKS[vsq]
            attack_sqs = {
                s for s in chess.SquareSet(att_mask)
                if s != chess.A8 and (self.b.piece_at(s) is None or s == csq)
                and not (cp.piece_type == chess.KING and self.b.is_attacked_by(not mover, s))
            }
            if not attack_sqs:
                # Move victim to an open center square first
                center = {chess.D5, chess.E5, chess.D4, chess.E4, chess.C5, chess.F5, chess.D6, chess.E6}
                if vp.piece_type == chess.BISHOP:
                    vc = (chess.square_file(vsq) + chess.square_rank(vsq)) % 2
                    center = {s for s in range(64) if (chess.square_file(s)+chess.square_rank(s))%2 == vc and self.b.piece_at(s) is None}
                else:
                    center = {s for s in center if self.b.piece_at(s) is None}
                vsq = self.route_piece(vsq, center, frozen_squares={csq}, forbidden_dests=set())
                att_mask = chess.BB_KNIGHT_ATTACKS[vsq] if cp.piece_type == chess.KNIGHT else chess.BB_KING_ATTACKS[vsq]
                attack_sqs = {s for s in chess.SquareSet(att_mask) if s != chess.A8 and (self.b.piece_at(s) is None or s == csq)}
            csq = self.route_piece(csq, attack_sqs, frozen_squares={vsq}, forbidden_dests=set())

        rm = self.waste_quiet_until_target_clock(
            target_clock,
            lambda bd: chess.Move(csq, vsq),
            frozen_squares={csq, vsq},
            forbidden_dests={csq, vsq},
        )
        self.push_move(rm, allow_reset=True)

    def finish_150_mate(self) -> None:
        """
        Starting from 5 men (ba8, pb7, k, K, Q) at halfmove_clock == 0, Black to move,
        play exactly 149 quiet plies ending with Black playing kh7-h8 on ply 149,
        and White playing Qg1-g7# on ply 150 (total 150 plies, clock 150)!
        """
        assert self.b.halfmove_clock == 0 and self.b.turn == chess.BLACK
        assert self.b.occupied.bit_count() == 5

        # Phase 1: Dance freely for 100 quiet plies with zero repeats
        while self.b.halfmove_clock < 100:
            m = self.pick_quiet_move(set(), set(), forbid_checks=True)
            self.push_move(m)

        # Phase 2: Route K -> e6, Q -> d1/e1/f1, k -> h8 WITHOUT freezing all opponent pieces!
        # Step 2a: Move K to e6 (k moves freely)
        K_sq = self.b.king(chess.WHITE)
        K_sq = self.route_piece(K_sq, {chess.E6}, set(), {chess.H7, chess.H8, chess.G8})

        # Step 2b: Move k to h8 (White moves Q freely, K frozen on e6)
        k_sq = self.b.king(chess.BLACK)
        k_sq = self.route_piece(k_sq, {chess.H8}, {chess.E6}, set())

        # Step 2c: Move Q to {d1, e1, f1} (k moves freely, K frozen on e6)
        q_sq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
        q_sq = self.route_piece(q_sq, {chess.D1, chess.E1, chess.F1}, {chess.E6}, {chess.H7, chess.H8, chess.G8})

        # Step 2d: Ensure k is back on h8 while Q slides on {d1, e1, f1} and K stays on e6!
        # (Use direct BFS for k while White toggles Q on d1/e1/f1!)
        def white_toggle_q():
            qs = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
            opts = [chess.Move(qs, t) for t in [chess.D1, chess.E1, chess.F1] if t != qs and self.b.is_legal(chess.Move(qs, t)) and not self._gives_check(chess.Move(qs, t))]
            if not opts:
                opts = [m for m in self.b.legal_moves if m.from_square == qs and not self.b.is_zeroing(m) and not self._gives_check(m)]
            opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
            self.push_move(opts[0])

        while self.b.king(chess.BLACK) != chess.H8:
            if self.b.turn == chess.WHITE:
                white_toggle_q()
            else:
                ks = self.b.king(chess.BLACK)
                # BFS for black king avoiding white attacks
                path = self.piece_bfs_path(ks, {chess.H8}, chess.BLACK, chess.KING, set(), avoid_attacked_by=chess.WHITE)
                if path and len(path) >= 2 and self.b.is_legal(chess.Move(ks, path[1])):
                    self.push_move(chess.Move(ks, path[1]))
                else:
                    # Step closest legal king move to h8
                    opts = [m for m in self.b.legal_moves if m.from_square == ks and not self.b.is_zeroing(m)]
                    opts.sort(key=lambda m: (chess.square_distance(m.to_square, chess.H8), self._seen_after(m)))
                    self.push_move(opts[0])

        # Ensure Q is in {d1, e1, f1} and it's Black's turn with k on h8!
        if self.b.turn == chess.WHITE:
            white_toggle_q()
        assert self.b.turn == chess.BLACK and self.b.king(chess.BLACK) == chess.H8
        # Make sure Q is on {d1, e1, f1}
        q_sq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
        assert q_sq in {chess.D1, chess.E1, chess.F1}, f"Q at {sq_name(q_sq)}"

        # Fix Black king parity using triangle h8 -> g8 -> h7 if needed!
        # We want k on h8 at clock == 146 (Black to move -> 146->147: h8h7, 147->148: Q->g1, 148->149: h7h8, 149->150: Qg1-g7#).
        rem_b_moves_to_146 = (146 - self.b.halfmove_clock) // 2
        if rem_b_moves_to_146 % 2 == 1:
            self.push_move(chess.Move(chess.H8, chess.G8))
            white_toggle_q()
            self.push_move(chess.Move(chess.G8, chess.H7))

        # Now bounce k strictly on h8 <-> h7 while White moves K -> f7, then Q dances on safe squares!
        safe_q_sq = {chess.C1, chess.D1, chess.E1, chess.F1, chess.D2, chess.E2, chess.F2, chess.D3, chess.E3, chess.F3, chess.A1, chess.B2, chess.C3, chess.B4, chess.A3}
        # Remove any square that attacks h7 or h8!
        safe_q_sq = {
            s for s in safe_q_sq
            if not (chess.BB_DIAG_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and not (chess.BB_RANK_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and not (chess.BB_FILE_ATTACKS[s][0] & ((1 << chess.H7) | (1 << chess.H8)))
            and s != chess.F7 and s != chess.E7 and s != chess.E6
        }
        rank1_ready = {chess.C1, chess.D1, chess.E1, chess.F1}

        while self.b.halfmove_clock < 146:
            if self.b.turn == chess.BLACK:
                k_sq = self.b.king(chess.BLACK)
                nxt = chess.H7 if k_sq == chess.H8 else chess.H8
                self.push_move(chess.Move(k_sq, nxt))
            else:
                K_sq = self.b.king(chess.WHITE)
                q_sq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                if K_sq != chess.F7:
                    # Step K -> f7 directly!
                    m = chess.Move(K_sq, chess.F7)
                    assert self.b.is_legal(m), f"K->f7 illegal from {sq_name(K_sq)} FEN={self.b.fen()}"
                    self.push_move(m)
                elif self.b.halfmove_clock == 145:
                    # Must land Q on c1/d1/e1/f1 so it reaches g1 in 1 move at clock 147!
                    opts = [
                        m for m in self.b.legal_moves
                        if m.from_square == q_sq and m.to_square in rank1_ready and not self._gives_check(m)
                    ]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])
                elif self.b.halfmove_clock == 143 and q_sq not in rank1_ready:
                    # Ensure Q can reach rank1_ready on clock 145 (e.g. put on rank1_ready or d2/e2/f2)
                    opts = [
                        m for m in self.b.legal_moves
                        if m.from_square == q_sq and m.to_square in (rank1_ready | {chess.D2, chess.E2, chess.F2}) and not self._gives_check(m)
                    ]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])
                else:
                    opts = [
                        m for m in self.b.legal_moves
                        if m.from_square == q_sq and m.to_square in safe_q_sq and not self._gives_check(m)
                    ]
                    opts.sort(key=lambda m: (self._seen_after(m), self.rng.random()))
                    self.push_move(opts[0])

        # Clock 146 -> 147: Black plays h8-h7!
        assert self.b.halfmove_clock == 146 and self.b.turn == chess.BLACK
        assert self.b.king(chess.BLACK) == chess.H8 and self.b.king(chess.WHITE) == chess.F7
        self.push_move(chess.Move(chess.H8, chess.H7))
        # Clock 147 -> 148: White plays Q -> g1!
        assert self.b.halfmove_clock == 147 and self.b.turn == chess.WHITE
        q_sq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
        self.push_move(chess.Move(q_sq, chess.G1))
        # Clock 148 -> 149: Black plays h7-h8!
        assert self.b.halfmove_clock == 148 and self.b.turn == chess.BLACK
        self.push_move(chess.Move(chess.H7, chess.H8))
        # Clock 149 -> 150: White plays Qg1-g7#!
        assert self.b.halfmove_clock == 149 and self.b.turn == chess.WHITE
        self.push_move(chess.Move(chess.G1, chess.G7), allow_mate=True)
        assert self.b.is_checkmate() and self.b.halfmove_clock == 150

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


def build_sequence(seed: int = 42) -> Builder:
    B = Builder(START_FEN, seed=seed)

    # ==========================================================
    # RUN 1: BLACK (24 resets: 4 pawn caps + 18 pawn pushes + 2 piece caps)
    # ==========================================================
    # 1..4: Black clears a, d, f, h files via 4 pawn captures on White's sacrificial pieces
    B.do_pawn_capture(chess.A7, chess.B6, [], inject_cycle=True)  # R01 (ply 150)
    B.do_pawn_capture(chess.D7, chess.C6, [])                      # R02
    B.do_pawn_capture(chess.F7, chess.E6, [])                      # R03
    B.do_pawn_capture(chess.H7, chess.G6, [])                      # R04

    # 5..10: Push c6->c3 (3) then c7->c4 (3)
    for f_sq, t_sq in [(chess.C6, chess.C5), (chess.C5, chess.C4), (chess.C4, chess.C3),
                       (chess.C7, chess.C6), (chess.C6, chess.C5), (chess.C5, chess.C4)]:
        B.do_pawn_push(f_sq, t_sq)

    # 11..16: Push e6->e3 (3) then e7->e4 (3)
    for f_sq, t_sq in [(chess.E6, chess.E5), (chess.E5, chess.E4), (chess.E4, chess.E3),
                       (chess.E7, chess.E6), (chess.E6, chess.E5), (chess.E5, chess.E4)]:
        B.do_pawn_push(f_sq, t_sq)

    # 17..22: Push g6->g3 (3) then g7->g4 (3)
    for f_sq, t_sq in [(chess.G6, chess.G5), (chess.G5, chess.G4), (chess.G4, chess.G3),
                       (chess.G7, chess.G6), (chess.G6, chess.G5), (chess.G5, chess.G4)]:
        B.do_pawn_push(f_sq, t_sq)

    # 23..24: Black captures the remaining 2 sacrificial original White pieces (leaving only White K, Q, 8P)
    def next_white_sac(bd: chess.Board):
        for pt in [chess.BISHOP, chess.KNIGHT, chess.ROOK]:
            for sq in bd.pieces(pt, chess.WHITE):
                return sq
        return None

    def black_queen_or_rook(bd: chess.Board):
        for pt in [chess.QUEEN, chess.ROOK, chess.KNIGHT, chess.KING]:
            for sq in bd.pieces(pt, chess.BLACK):
                return sq
        return None

    for _ in range(2):
        B.do_piece_capture(chess.BLACK, next_white_sac, black_queen_or_rook)

    print(f"After Run 1: plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 24 and B.switches == 0

    # ==========================================================
    # RUN 2: WHITE (49 resets: 4 pawn caps + 43 pawn pushes + 2 piece caps)
    # ==========================================================
    # c2xd3 -> d8=N, then d2 -> d8=N
    B.do_pawn_capture(chess.C2, chess.D3, [])
    for f_sq, t_sq, pr in [
        (chess.D3, chess.D4, None), (chess.D4, chess.D5, None), (chess.D5, chess.D6, None),
        (chess.D6, chess.D7, None), (chess.D7, chess.D8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)
    for f_sq, t_sq, pr in [
        (chess.D2, chess.D3, None), (chess.D3, chess.D4, None), (chess.D4, chess.D5, None),
        (chess.D5, chess.D6, None), (chess.D6, chess.D7, None), (chess.D7, chess.D8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)

    # e2xf3 -> f8=N, then f2 -> f8=N
    B.do_pawn_capture(chess.E2, chess.F3, [])
    for f_sq, t_sq, pr in [
        (chess.F3, chess.F4, None), (chess.F4, chess.F5, None), (chess.F5, chess.F6, None),
        (chess.F6, chess.F7, None), (chess.F7, chess.F8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)
    for f_sq, t_sq, pr in [
        (chess.F2, chess.F3, None), (chess.F3, chess.F4, None), (chess.F4, chess.F5, None),
        (chess.F5, chess.F6, None), (chess.F6, chess.F7, None), (chess.F7, chess.F8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)

    # g2xh3 -> h8=N, then h2 -> h8=N
    B.do_pawn_capture(chess.G2, chess.H3, [])
    for f_sq, t_sq, pr in [
        (chess.H3, chess.H4, None), (chess.H4, chess.H5, None), (chess.H5, chess.H6, None),
        (chess.H6, chess.H7, None), (chess.H7, chess.H8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)
    for f_sq, t_sq, pr in [
        (chess.H2, chess.H3, None), (chess.H3, chess.H4, None), (chess.H4, chess.H5, None),
        (chess.H5, chess.H6, None), (chess.H6, chess.H7, None), (chess.H7, chess.H8, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)

    # b2->b5, b5xc6, c6->c8=N
    for f_sq, t_sq in [(chess.B2, chess.B3), (chess.B3, chess.B4), (chess.B4, chess.B5)]:
        B.do_pawn_push(f_sq, t_sq)
    B.do_pawn_capture(chess.B5, chess.C6, [])
    for f_sq, t_sq, pr in [(chess.C6, chess.C7, None), (chess.C7, chess.C8, chess.KNIGHT)]:
        B.do_pawn_push(f_sq, t_sq, pr)

    # a2 -> a7 (5 pushes, stays on a7!)
    for f_sq, t_sq in [
        (chess.A2, chess.A3), (chess.A3, chess.A4), (chess.A4, chess.A5),
        (chess.A5, chess.A6), (chess.A6, chess.A7),
    ]:
        B.do_pawn_push(f_sq, t_sq)

    # Capture remaining 2 original Black pieces (not ba8!)
    def next_black_sac(bd: chess.Board):
        for pt in [chess.BISHOP, chess.KNIGHT, chess.ROOK, chess.QUEEN]:
            for sq in bd.pieces(pt, chess.BLACK):
                if sq == chess.A8 and pt == chess.BISHOP:
                    continue
                return sq
        return None

    def white_queen(bd: chess.Board):
        return next(iter(bd.pieces(chess.QUEEN, chess.WHITE)))

    for _ in range(2):
        B.do_piece_capture(chess.WHITE, next_black_sac, white_queen)

    print(f"After Run 2: plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 73 and B.switches == 1

    # ==========================================================
    # RUN 3: BLACK (28 resets: 20 pawn pushes + 8 captures of Pa7 & 7 White Knights)
    # ==========================================================
    # Promote c3->c1=N first so Black immediately has a mobile Knight to capture White's Pa7 and 7 Knights!
    for f_sq, t_sq, pr in [(chess.C3, chess.C2, None), (chess.C2, chess.C1, chess.KNIGHT)]:
        B.do_pawn_push(f_sq, t_sq, pr)
    for f_sq, t_sq, pr in [
        (chess.C4, chess.C3, None), (chess.C3, chess.C2, None), (chess.C2, chess.C1, chess.KNIGHT),
        (chess.E3, chess.E2, None), (chess.E2, chess.E1, chess.KNIGHT),
        (chess.E4, chess.E3, None), (chess.E3, chess.E2, None), (chess.E2, chess.E1, chess.KNIGHT),
        (chess.G3, chess.G2, None), (chess.G2, chess.G1, chess.KNIGHT),
        (chess.G4, chess.G3, None), (chess.G3, chess.G2, None), (chess.G2, chess.G1, chess.KNIGHT),
        (chess.B6, chess.B5, None), (chess.B5, chess.B4, None), (chess.B4, chess.B3, None),
        (chess.B3, chess.B2, None), (chess.B2, chess.B1, chess.KNIGHT),
    ]:
        B.do_pawn_push(f_sq, t_sq, pr)

    # Capture White's a7 pawn using a Black Knight!
    def black_knight(bd: chess.Board):
        return next(iter(bd.pieces(chess.KNIGHT, chess.BLACK)))

    B.do_piece_capture(chess.BLACK, lambda bd: chess.A7, black_knight)

    # Capture all 7 White promoted Knights!
    for _ in range(7):
        B.do_piece_capture(
            chess.BLACK,
            lambda bd: next(iter(bd.pieces(chess.KNIGHT, chess.WHITE))),
            black_knight,
        )

    print(f"After Run 3: plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 101 and B.switches == 2

    # ==========================================================
    # RUN 4: WHITE (7 resets: capture all 7 Black promoted Knights!)
    # ==========================================================
    for _ in range(7):
        B.do_piece_capture(
            chess.WHITE,
            lambda bd: next(iter(bd.pieces(chess.KNIGHT, chess.BLACK))),
            white_queen,
        )

    print(f"After Run 4: plies={len(B.moves)} resets={B.resets} switches={B.switches}")
    assert B.resets == 108 and B.switches == 3

    # ==========================================================
    # FINAL 150 QUIET PLIES -> Qg7# ON CLOCK 150!
    # ==========================================================
    B.finish_150_mate()
    print(f"DONE! Total plies={len(B.moves)} resets={B.resets} switches={B.switches} final FEN={B.b.fen()}")
    return B


if __name__ == "__main__":
    B = build_sequence(seed=42)
    out_path = Path("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/sequence_new.uci")
    out_path.write_text("\n".join([START_FEN] + B.moves) + "\n")
    print(f"Wrote {out_path} ({len(B.moves)} plies)")
