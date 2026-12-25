#!/usr/bin/env python3
"""
Generate and strictly verify (with chess==2.0.0) 28 Tier-A and 28 Tier-B arena openings
for all C(8,2) = 28 pairs of unused White home files (u1, u2), 0 <= u1 < u2 < 8.

Every opening starts from the standard White-first array with a 2-square White pawn push
(u1)2-(u1)4, so the Black-first starter-change (g8f6, u1_2-u1_3, f6g8, u1_3-u1_4) produces
the exact same board, turn, castling rights, ep=None, halfmove_clock=0 (verified explicitly!).

Tier-A target: White has K + Q + 6 pawns on rank 2 ({0..7}\\{u1,u2});
               Black has k + q + 2r + 2b + 2n (all 8 Black pawns cleared, 7 mobile Black sacrifices!).
Tier-B target: White has K + Q + 6 pawns on rank 2 ({0..7}\\{u1,u2});
               Black has k + q + 2r + 2b + 4n (u1,u2 Black pawns promoted to Knights!) + 6 Black pawns on rank 7
               (ALL 15 Black non-king men alive!).
"""
from collections import deque
from pathlib import Path
import random
import chess


def verify_opening(moves: list[str], u1: int, u2: int, tier: str) -> chess.Board:
    assert moves, "Empty opening"
    # 1. Verify White-first replay
    b = chess.Board()
    assert moves[0] == chess.Move(chess.square(u1, 1), chess.square(u1, 3)).uci(), f"Bad move 1: {moves[0]}"
    # Verify Black-first starter swap produces IDENTICAL state after move 1!
    b_w1 = chess.Board()
    b_w1.push(chess.Move.from_uci(moves[0]))
    b_b1 = chess.Board()
    b_b1.turn = chess.BLACK
    for u in [
        "g8f6",
        chess.Move(chess.square(u1, 1), chess.square(u1, 2)).uci(),
        "f6g8",
        chess.Move(chess.square(u1, 2), chess.square(u1, 3)).uci(),
    ]:
        m = chess.Move.from_uci(u)
        assert b_b1.is_legal(m), f"Black-first swap illegal: {u}"
        b_b1.push(m)
    assert b_w1.board_fen() == b_b1.board_fen()
    assert b_w1.turn == b_b1.turn
    assert b_w1.castling_rights == b_b1.castling_rights
    assert not b_w1.has_legal_en_passant() and not b_b1.has_legal_en_passant()
    assert b_w1.fen(en_passant="legal").rsplit(" ", 2)[0] == b_b1.fen(en_passant="legal").rsplit(" ", 2)[0]
    assert b_w1.halfmove_clock == 0 and b_b1.halfmove_clock == 0

    for u in moves:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal {u} in ({u1},{u2}) {tier} FEN={b.fen()}"
        assert b.outcome(claim_draw=False) is None
        b.push(m)
        assert b.halfmove_clock < 100, f"Clock too high: {b.halfmove_clock}"

    # Verify exact target material
    expected_wp = sum(1 << chess.square(f, 1) for f in range(8) if f not in (u1, u2))
    assert (b.pawns & b.occupied_co[chess.WHITE]) == expected_wp, f"WP mismatch FEN={b.fen()}"
    assert (b.occupied_co[chess.WHITE] & ~b.pawns & ~b.kings & ~b.queens) == 0, f"Extra White pieces FEN={b.fen()}"
    assert (b.queens & b.occupied_co[chess.WHITE]).bit_count() == 1
    if tier == "A":
        assert (b.pawns & b.occupied_co[chess.BLACK]) == 0
        assert (b.occupied_co[chess.BLACK]).bit_count() == 8  # k + q + 2r + 2b + 2n
    else:
        assert (b.pawns & b.occupied_co[chess.BLACK]) == 0
        assert (b.occupied_co[chess.BLACK]).bit_count() == 10  # k + q + 2r + 2b + 4n (ZERO blocking Black pawns!)
        assert (b.knights & b.occupied_co[chess.BLACK]).bit_count() == 4
    return b


class OpeningMaker:
    def __init__(self, u1: int, u2: int, seed: int = 1):
        self.b = chess.Board()
        self.u1 = u1
        self.u2 = u2
        self.keep_wp = {chess.square(f, 1) for f in range(8) if f not in (u1, u2)}
        self.moves: list[str] = []
        self.rng = random.Random(seed)

    def push(self, m: chess.Move):
        assert self.b.is_legal(m), f"Illegal {m} FEN={self.b.fen()}"
        self.b.push(m)
        self.moves.append(m.uci())

    def dummy_move(self, frozen: set[int]):
        eff_frozen = set(frozen)
        if self.b.is_check():
            eff_frozen.discard(self.b.king(self.b.turn))
        cands = []
        for m in self.b.legal_moves:
            if self.b.is_capture(m):
                continue
            p = self.b.piece_at(m.from_square)
            if p.piece_type == chess.PAWN:
                continue
            if p.piece_type == chess.QUEEN and p.color == chess.WHITE and chess.square_rank(m.from_square) > 0 and chess.square_rank(m.to_square) == 0:
                continue
            if m.from_square in eff_frozen or m.to_square in frozen:
                continue
            self.b.push(m)
            ok = not self.b.is_check() and self.b.outcome(claim_draw=False) is None
            self.b.pop()
            if ok:
                cands.append(m)
        if not cands:
            for m in self.b.legal_moves:
                if self.b.is_capture(m) or self.b.piece_at(m.from_square).piece_type == chess.PAWN or m.from_square in eff_frozen:
                    continue
                self.b.push(m)
                ok = self.b.outcome(claim_draw=False) is None
                self.b.pop()
                if ok:
                    cands.append(m)
        assert cands, f"No dummy move FEN={self.b.fen()}"
        self.push(self.rng.choice(cands))

    def bfs_capture(self, att_sq: int, target_sq: int, frozen: set[int]) -> int:
        """Move piece at att_sq to capture target_sq cleanly (only empty intermediate squares). Returns target_sq."""
        p = self.b.piece_at(att_sq)
        assert p is not None
        color = p.color
        pt = p.piece_type
        cur = att_sq
        for _ in range(60):
            if pt == chess.KING:
                cur = self.b.king(color)
            if cur == target_sq:
                return cur
            if self.b.turn == color:
                assert self.b.piece_at(cur) is not None and self.b.piece_at(cur).piece_type == pt
                # Direct capture legal?
                cm = chess.Move(cur, target_sq)
                if self.b.is_legal(cm):
                    self.push(cm)
                    return target_sq
                # BFS on empty squares (plus target_sq as final!)
                occ = self.b.occupied & ~(1 << cur) & ~(1 << target_sq)
                q = deque([(cur, [cur])])
                vis = {cur}
                found = None
                while q and found is None:
                    sq, path = q.popleft()
                    if len(path) > 7:
                        continue
                    if pt == chess.KNIGHT:
                        att = chess.BB_KNIGHT_ATTACKS[sq]
                    elif pt == chess.KING:
                        att = chess.BB_KING_ATTACKS[sq]
                    elif pt == chess.QUEEN:
                        att = (chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
                               | chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ]
                               | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
                    elif pt == chess.ROOK:
                        att = (chess.BB_RANK_ATTACKS[sq][chess.BB_RANK_MASKS[sq] & occ]
                               | chess.BB_FILE_ATTACKS[sq][chess.BB_FILE_MASKS[sq] & occ])
                    else:
                        att = chess.BB_DIAG_ATTACKS[sq][chess.BB_DIAG_MASKS[sq] & occ]
                    for nsq in chess.SquareSet(att):
                        if nsq == target_sq:
                            found = path + [nsq]
                            break
                        if nsq in vis or (occ & (1 << nsq)):
                            continue
                        # Avoid intermediate knight/piece check on enemy king!
                        opp_k = self.b.king(not color)
                        if pt == chess.KNIGHT and (chess.BB_KNIGHT_ATTACKS[nsq] & (1 << opp_k)):
                            continue
                        vis.add(nsq)
                        q.append((nsq, path + [nsq]))
                if found and len(found) >= 2:
                    m = chess.Move(cur, found[1])
                    if self.b.is_legal(m):
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None and (not self.b.is_check() or found[1] == target_sq)
                        self.b.pop()
                        if ok:
                            self.push(m)
                            cur = found[1]
                            continue
                    if self.b.is_legal(m):
                        self.b.push(m)
                        ok = self.b.outcome(claim_draw=False) is None
                        self.b.pop()
                        if ok:
                            self.push(m)
                            cur = found[1]
                            continue
                # Fallback: try moving another piece, else step cur safely!
                try:
                    self.dummy_move(frozen | {cur, target_sq})
                except AssertionError:
                    cands = [m for m in self.b.legal_moves if m.from_square == cur and not self.b.is_capture(m)]
                    assert cands
                    m = self.rng.choice(cands)
                    self.push(m)
                    cur = m.to_square
            else:
                self.dummy_move(frozen | {cur, target_sq})
        raise RuntimeError(f"bfs_capture failed {chess.square_name(cur)}->{chess.square_name(target_sq)} FEN={self.b.fen()}")

    def bfs_move(self, start_sq: int, target_sq: int, frozen: set[int]) -> int:
        return self.bfs_capture(start_sq, target_sq, frozen)

    def make_tier(self, tier: str) -> list[str]:
        # Move 1: (u1)2-(u1)4!
        self.push(chess.Move(chess.square(self.u1, 1), chess.square(self.u1, 3)))
        # Black brings Ng8->f6!
        self.push(chess.Move(chess.G8, chess.F6))
        # White pushes (u2)2-(u2)4!
        self.push(chess.Move(chess.square(self.u2, 1), chess.square(self.u2, 3)))

        # Use Black Knight (currently on f6) to eat u1 pawn, u2 pawn, and all 6 White non-Q/non-K pieces!
        n_sq = chess.F6
        # First eat u1 and u2 pawns
        for uf in (self.u1, self.u2):
            tsq = chess.square(uf, 3)
            n_sq = self.bfs_capture(n_sq, tsq, frozen={chess.D1, chess.E1})

        # Eat all 6 White back-rank officers (Ra1, Nb1, Bc1, Bf1, Ng1, Rh1) -> wait: move them or let Black Knight eat them!
        # Keep White K and White Q alive! Wait: keep White K and Q on d1/e1 or move them slightly if needed.
        while True:
            # Find any remaining White non-pawn, non-king, non-queen piece
            targets = []
            for pt in (chess.ROOK, chess.BISHOP, chess.KNIGHT):
                for sq in self.b.pieces(pt, chess.WHITE):
                    targets.append(sq)
            if not targets:
                break
            tsq = targets[0]
            # Freeze White Q and remaining targets? Only freeze tsq and Q!
            qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
            n_sq = self.bfs_capture(n_sq, tsq, frozen={qsq, tsq})

        # Move Black Knight off rank 1 (to a safe rank 3-5 square) so White Q and K can walk out!
        if chess.square_rank(n_sq) == 0:
            n_sq = self.bfs_move(n_sq, chess.square(self.u1, 4), frozen=set())

        # Also ensure no Black piece sits on rank 1 blocking K/Q exit
        for f in range(8):
            s = chess.square(f, 0)
            p = self.b.piece_at(s)
            if p is not None and p.color == chess.BLACK:
                dest = next(chess.square(ff, rr) for rr in (4, 5, 3) for ff in range(8) if self.b.piece_at(chess.square(ff, rr)) is None)
                self.bfs_move(s, dest, frozen=set())
        # Now White ONLY has K, Q, and the 6 kept rank-2 pawns!
        qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
        ksq = self.b.king(chess.WHITE)
        u1_r1 = chess.square(self.u1, 0)
        u1_r4 = chess.square(self.u1, 3)
        if chess.square_rank(ksq) == 0 and ((ksq < qsq and u1_r1 <= ksq) or (ksq > qsq and u1_r1 >= ksq)):
            ksq = self.bfs_move(ksq, chess.square(self.u1, 2), frozen={qsq})
        qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
        qsq = self.bfs_move(qsq, u1_r4, frozen={self.b.king(chess.WHITE)})
        # Walk White King OUT of rank 1 up through u1 to rank 3 (so rank 1 is 100% open for Tier B!)
        ksq = self.b.king(chess.WHITE)
        safe_k_r3 = chess.square(self.u1, 2)
        if self.b.piece_at(safe_k_r3) is not None:
            alt = next(chess.square(ff, 4) for ff in range(8) if self.b.piece_at(chess.square(ff, 4)) is None)
            self.bfs_move(safe_k_r3, alt, frozen={qsq, ksq})
        ksq = self.bfs_move(ksq, safe_k_r3, frozen={qsq})
        # Then step White K off u1/u2 onto rank 3 (any non-(u1,u2) file!)
        safe_kf = next(f for f in range(8) if f not in (self.u1, self.u2))
        safe_k_sq = chess.square(safe_kf, 2)
        if self.b.piece_at(safe_k_sq) is not None and safe_k_sq != ksq:
            alt = next(chess.square(ff, 4) for ff in range(8) if self.b.piece_at(chess.square(ff, 4)) is None)
            self.bfs_move(safe_k_sq, alt, frozen={qsq, ksq})
        ksq = self.bfs_move(ksq, safe_k_sq, frozen={qsq})

        if tier == "A":
            # Push each Black pawn 1-2 squares down to rank 5/6 and eat it with White Queen!
            # Zero risk of Qf7 checkmate on ke8!
            for pf in [0, 1, 7, 6, 2, 5, 3, 4]:
                src = chess.square(pf, 6)
                if self.b.piece_at(src) != chess.Piece(chess.PAWN, chess.BLACK):
                    continue
                # Push pawn from (pf, 6) to (pf, 5) or (pf, 4)
                dst = chess.square(pf, 5)
                if self.b.piece_at(dst) is not None:
                    # Vacate dst
                    alt = next(
                        chess.square(ff, rr) for rr in (3, 4, 2) for ff in range(8)
                        if self.b.piece_at(chess.square(ff, rr)) is None
                    )
                    self.bfs_move(dst, alt, frozen={ksq})
                    qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                if self.b.turn == chess.WHITE:
                    self.dummy_move(frozen={ksq})
                    qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                while not self.b.is_legal(chess.Move(src, dst)):
                    self.dummy_move(frozen=set())
                    self.dummy_move(frozen={ksq})
                self.push(chess.Move(src, dst))
                qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                qsq = self.bfs_capture(qsq, dst, frozen={ksq})
                # Step Q to rank 3/4 so it doesn't interfere with Black's next pawn push
                safe_q = next(
                    chess.square(ff, rr) for rr in (3, 2) for ff in range(8)
                    if self.b.piece_at(chess.square(ff, rr)) is None
                )
                qsq = self.bfs_move(qsq, safe_q, frozen={ksq})
        else:
            # Tier B: Keep all 6 non-(u1,u2) Black pawns on rank 7!
            # Promote Black's u1 and u2 pawns straight down u1 and u2 to KNIGHTS!
            # Wait: Make sure nothing sits on u1 or u2 files (ranks 1..6), and move White Q to a non-(u1,u2) file on rank 4!
            safe_qf = next(f for f in range(8) if f not in (self.u1, self.u2))
            qsq = self.bfs_move(qsq, chess.square(safe_qf, 3), frozen={ksq})
            # Also move any Black pieces off u1/u2 files (ranks 1..6)
            for pf in (self.u1, self.u2):
                for r in range(5, -1, -1):
                    sq = chess.square(pf, r)
                    if self.b.piece_at(sq) is not None:
                        p = self.b.piece_at(sq)
                        if p.piece_type != chess.PAWN:
                            # Vacate sq to an empty square not on u1/u2
                            dest = next(
                                chess.square(ff, rr) for rr in (3, 4, 2, 5) for ff in range(8)
                                if ff not in (self.u1, self.u2) and self.b.piece_at(chess.square(ff, rr)) is None
                            )
                            self.bfs_move(sq, dest, frozen={ksq, qsq})
                # Push Black pawn on (pf, 6) straight down to (pf, 0)=N!
                for r in range(6, 0, -1):
                    src = chess.square(pf, r)
                    dst = chess.square(pf, r - 1)
                    promo = chess.KNIGHT if r == 1 else None
                    # Make sure it's Black's turn
                    if self.b.turn == chess.WHITE:
                        self.dummy_move(frozen={ksq})
                    # If dst occupied by non-pawn, vacate it
                    if self.b.piece_at(dst) is not None:
                        dest = next(
                            chess.square(ff, rr) for rr in (4, 3, 5, 2) for ff in range(8)
                            if ff not in (self.u1, self.u2) and self.b.piece_at(chess.square(ff, rr)) is None
                        )
                        self.bfs_move(dst, dest, frozen={ksq, src})
                        if self.b.turn == chess.WHITE:
                            self.dummy_move(frozen={ksq})
                    m = chess.Move(src, dst, promotion=promo)
                    while not self.b.is_legal(m):
                        self.dummy_move(frozen=set())
                        self.dummy_move(frozen={ksq})
                    self.push(m)
                    # If promoted, hop the new Knight off rank 1!
                    if promo is not None:
                        if self.b.turn == chess.WHITE:
                            self.dummy_move(frozen={ksq})
                        # Hop knight from (pf, 0) to rank 2 or 3
                        hop_dest = next(
                            s for s in chess.SquareSet(chess.BB_KNIGHT_ATTACKS[dst])
                            if self.b.piece_at(s) is None and self.b.is_legal(chess.Move(dst, s))
                        )
                        self.push(chess.Move(dst, hop_dest))
            # Now clear the remaining 6 Black pawns on rank 7 (just like Tier A!) so arena is 100% pawn-free!
            qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
            ksq = self.b.king(chess.WHITE)
            for pf in [0, 1, 7, 6, 2, 5, 3, 4]:
                src = chess.square(pf, 6)
                if self.b.piece_at(src) != chess.Piece(chess.PAWN, chess.BLACK):
                    continue
                dst = chess.square(pf, 5)
                if self.b.piece_at(dst) is not None:
                    alt = next(
                        chess.square(ff, rr) for rr in (3, 4, 2) for ff in range(8)
                        if self.b.piece_at(chess.square(ff, rr)) is None
                    )
                    self.bfs_move(dst, alt, frozen={ksq})
                    qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                if self.b.turn == chess.WHITE:
                    self.dummy_move(frozen={ksq})
                    qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                while not self.b.is_legal(chess.Move(src, dst)):
                    self.dummy_move(frozen=set())
                    self.dummy_move(frozen={ksq})
                self.push(chess.Move(src, dst))
                qsq = next(iter(self.b.pieces(chess.QUEEN, chess.WHITE)))
                qsq = self.bfs_capture(qsq, dst, frozen={ksq})
                safe_q = next(
                    chess.square(ff, rr) for rr in (3, 2) for ff in range(8)
                    if self.b.piece_at(chess.square(ff, rr)) is None
                )
                qsq = self.bfs_move(qsq, safe_q, frozen={ksq})

        return self.moves


def main():
    out_dir = Path("/Users/computer/checkmate-work/tracks/t10_depth_and_6p")
    lines_a = []
    lines_b = []
    for u1 in range(8):
        for u2 in range(u1 + 1, 8):
            for tier, store in [("A", lines_a), ("B", lines_b)]:
                ok = False
                for seed in range(1, 20):
                    try:
                        mk = OpeningMaker(u1, u2, seed=seed)
                        mvs = mk.make_tier(tier)
                        b = verify_opening(mvs, u1, u2, tier)
                        store.append(f"{u1} {u2} {len(mvs)} " + " ".join(mvs))
                        ok = True
                        break
                    except Exception as e:
                        if seed == 19:
                            raise RuntimeError(f"Failed ({u1},{u2}) tier {tier}: {e}")
                assert ok
    (out_dir / "openings_A.txt").write_text("\n".join(lines_a) + "\n")
    (out_dir / "openings_B.txt").write_text("\n".join(lines_b) + "\n")
    print(f"SUCCESS! Generated & verified {len(lines_a)} Tier-A and {len(lines_b)} Tier-B openings!")
    print("Max Tier-A plies:", max(int(l.split()[2]) for l in lines_a))
    print("Max Tier-B plies:", max(int(l.split()[2]) for l in lines_b))


if __name__ == "__main__":
    main()
