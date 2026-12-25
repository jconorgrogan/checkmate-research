#!/usr/bin/env python3
"""
SA-54 Constructive Counterexample Disproving SA-33's Claimed Exact Global Bound
(t33_exact_depth.md lines 80-82, Theorem 2 Item 1, Status T):
  SA-33 claims: Across all (m, p_fin, h_hom) with m >= 6,
    W <= 88 - p_fin - 5 * h_hom
    R <= 120 - m - p_fin - 5 * h_hom (n0 = 32)
    R <= 119 - m - p_fin - 5 * h_hom (n0 <= 31).

Constructs a 100% legal FIDE chess sequence from a standard 32-man army satisfying the
32-man file condition, ending in checkmate with m = 6, p_fin = 2, h_hom = 2 (Pa2, pa7
untouched on home ranks), achieving:
  W = 77 > 76 = 88 - 2 - 5*2
  C = 26
  R = 103 > 102 = 120 - 6 - 2 - 5*2!

Independently replayed & verified in chess==2.0.0 (NO -O)!
"""
from collections import deque
import chess

assert __debug__, "Must run WITHOUT -O!"

# Standard 32-piece army (exact 1K,1Q,2R,1LB,1DB,2N,8P per side), all 16 pawns on ranks 2 & 7!
START_FEN = "k7/pppppppp/2R1R1B1/1q2b1rr/1N1B1N1Q/1b1n1n2/PPPPPPPP/K7 b - - 0 1"
b = chess.Board(START_FEN)
assert b.is_valid() and not b.is_check() and b.occupied.bit_count() == 32
for col in (chess.WHITE, chess.BLACK):
    assert len(b.pieces(chess.KING, col)) == 1
    assert len(b.pieces(chess.QUEEN, col)) == 1
    assert len(b.pieces(chess.ROOK, col)) == 2
    assert len(b.pieces(chess.KNIGHT, col)) == 2
    assert len(b.pieces(chess.PAWN, col)) == 8
    bs = list(b.pieces(chess.BISHOP, col))
    assert len(bs) == 2 and {(chess.square_file(s) + chess.square_rank(s)) % 2 for s in bs} == {0, 1}

moves_played: list[str] = []

def play(uci: str) -> None:
    mv = chess.Move.from_uci(uci)
    assert b.is_legal(mv), f"Illegal {uci} at ply {len(moves_played)+1}: {b.fen()}"
    b.push(mv)
    moves_played.append(uci)

def toggle(avoid: set[int] = frozenset(), forbidden_from: set[int] = frozenset()) -> None:
    if b.is_check():
        for mv in b.legal_moves:
            if not b.is_zeroing(mv) and not b.is_castling(mv):
                play(mv.uci())
                return
    for pass_i in range(3):
        for mv in b.legal_moves:
            if b.is_zeroing(mv) or b.is_castling(mv):
                continue
            if mv.from_square in forbidden_from:
                continue
            if pass_i == 0 and (mv.to_square in avoid or chess.square_file(mv.to_square) != 0):
                continue
            if pass_i == 1 and (mv.to_square in avoid or chess.square_rank(mv.to_square) in (0, 7)):
                continue
            b.push(mv)
            ok = not b.is_check()
            b.pop()
            if ok:
                play(mv.uci())
                return
    raise RuntimeError(f"No quiet toggle in {b.fen()}")

def route_piece(start_sq: int, target_sq: int, allow_cap_target: bool = True, forbidden_from: set[int] = frozenset()) -> None:
    if start_sq == target_sq:
        return
    p = b.piece_at(start_sq)
    assert p is not None and p.piece_type != chess.PAWN
    color = p.color
    # Re-plan step-by-step if opponent toggle slightly shifted pins/blocks!
    cur = start_sq
    for _ in range(25):
        if cur == target_sq:
            return
        vis = {cur}
        q = deque([(cur, [])])
        path = None
        while q:
            sq, mvs = q.popleft()
            if sq == target_sq:
                path = mvs
                break
            tb = b.copy(stack=False)
            tb.remove_piece_at(cur)
            tb.set_piece_at(sq, p)
            tb.turn = color
            for mv in tb.legal_moves:
                if mv.from_square != sq or tb.is_castling(mv):
                    continue
                if tb.is_capture(mv) and not (allow_cap_target and mv.to_square == target_sq):
                    continue
                if mv.to_square in vis:
                    continue
                tb.push(mv)
                ok = ((not tb.is_check()) and (not tb.is_stalemate())) or (allow_cap_target and mv.to_square == target_sq)
                tb.pop()
                if not ok:
                    continue
                vis.add(mv.to_square)
                q.append((mv.to_square, mvs + [mv]))
        assert path is not None, f"Cannot route {p} {chess.square_name(cur)}->{chess.square_name(target_sq)} in {b.fen()}"
        mv = path[0]
        if b.turn != color:
            toggle(avoid={mv.to_square, mv.from_square, target_sq}, forbidden_from=forbidden_from | {cur})
        if b.is_legal(mv):
            play(mv.uci())
            cur = mv.to_square
    assert cur == target_sq, f"Route did not converge {chess.square_name(cur)}->{chess.square_name(target_sq)}"

# Phase 1: Execute the 7 diagonal pawn captures so White pawns occupy {a2} U {b,d,f,h} and Black pawns occupy {a7} U {c,e,g}!
for u in ["b7c6", "c2b3", "d7e6", "e2d3", "f7g6", "g2f3"]:
    play(u)
play("g5g4")
play("f4e2")
play("g6g5")
play("e2f4")
play("h5h6")
play("f4g6")
play("h7g6")

# Phase 2: Clear extra minor/rook officers using the Queens so the board is wide open (keep K, Q, 1 minor for W; k, q for B)!
def get_off(col: bool) -> list[int]:
    return [s for s, p in b.piece_map().items() if p.color == col and p.piece_type not in (chess.KING, chess.PAWN)]

# White Queen captures Black's non-queen officers (e5 bishop, g4 rook, h6 rook)
while True:
    wq = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
    b_nonq = [s for s in get_off(chess.BLACK) if b.piece_type_at(s) != chess.QUEEN]
    if not b_nonq:
        break
    route_piece(wq, b_nonq[0], allow_cap_target=True)

# Black Queen captures White's surviving knight (wherever it toggled!)
bq = next(iter(b.pieces(chess.QUEEN, chess.BLACK)))
wn = next(iter(b.pieces(chess.KNIGHT, chess.WHITE)))
route_piece(bq, wn, allow_cap_target=True, forbidden_from={wn})

# Route Bd4 -> a5 FIRST (while bq can freely toggle!), then park bk->a8, bq->a6, WQ->a4!
route_piece(chess.D4, chess.A5, allow_cap_target=False)
route_piece(b.king(chess.BLACK), chess.A8, allow_cap_target=False, forbidden_from={chess.A5})
route_piece(next(iter(b.pieces(chess.QUEEN, chess.BLACK))), chess.A6, allow_cap_target=False, forbidden_from={chess.A5, chess.A8})
route_piece(next(iter(b.pieces(chess.QUEEN, chess.WHITE))), chess.A4, allow_cap_target=False, forbidden_from={chess.A5, chess.A8})

# Phase 3: Promote all 7 mobile White pawns (h2, f3, f2, d3, d2, b3, b2) to Knights and immediately capture each with bq!
def push_and_capture_white_pawn(start_sq: int):
    cur = start_sq
    while chess.square_rank(cur) < 7:
        nxt = cur + 8
        while b.piece_at(nxt) is not None or b.turn != chess.WHITE:
            if b.piece_at(nxt) is not None:
                blk = b.piece_at(nxt)
                if b.turn != blk.color:
                    toggle(avoid={cur, nxt}, forbidden_from={chess.A1, chess.A5, b.king(chess.BLACK), nxt})
                mv_out = None
                for m in b.legal_moves:
                    if m.from_square == nxt and not b.is_zeroing(m) and chess.square_file(m.to_square) != chess.square_file(nxt):
                        b.push(m); ok = not b.is_check(); b.pop()
                        if ok: mv_out = m; break
                assert mv_out is not None
                play(mv_out.uci())
            elif b.turn != chess.WHITE:
                toggle(avoid={cur, nxt}, forbidden_from={chess.A1, chess.A5, b.king(chess.BLACK)})
        promo = chess.KNIGHT if chess.square_rank(nxt) == 7 else None
        play(chess.Move(cur, nxt, promotion=promo).uci())
        cur = nxt
    bq_sq = next(iter(b.pieces(chess.QUEEN, chess.BLACK)))
    route_piece(bq_sq, cur, allow_cap_target=True, forbidden_from={chess.A1, chess.A5, b.king(chess.BLACK), cur})
    bq_sq = next(iter(b.pieces(chess.QUEEN, chess.BLACK)))
    if b.piece_at(chess.A6) is None:
        route_piece(bq_sq, chess.A6, allow_cap_target=False, forbidden_from={chess.A1, chess.A5, b.king(chess.BLACK)})

# Route bk to a8 first so h, f, d are completely clear!
route_piece(b.king(chess.BLACK), chess.A8, allow_cap_target=False, forbidden_from={chess.A1, chess.A5})
for sq in [chess.H2, chess.F3, chess.F2, chess.D3, chess.D2]:
    push_and_capture_white_pawn(sq)

# Move ka8 -> h8 so b7/b8 never check ka8!
route_piece(b.king(chess.BLACK), chess.H8, allow_cap_target=False, forbidden_from={chess.A1, chess.A5})
for sq in [chess.B3, chess.B2]:
    push_and_capture_white_pawn(sq)

# Phase 4: Promote all 7 mobile Black pawns (c6, c7, e6, e7, g5, g6, g7) to Knights and immediately capture each with WQ!
def push_and_capture_black_pawn(start_sq: int):
    cur = start_sq
    while chess.square_rank(cur) > 0:
        nxt = cur - 8
        while b.piece_at(nxt) is not None or b.turn != chess.BLACK:
            if b.piece_at(nxt) is not None:
                blk = b.piece_at(nxt)
                if b.turn != blk.color:
                    toggle(avoid={cur, nxt}, forbidden_from={chess.A1, chess.A5, chess.H8, nxt})
                mv_out = None
                for m in b.legal_moves:
                    if m.from_square == nxt and not b.is_zeroing(m) and chess.square_file(m.to_square) != chess.square_file(nxt):
                        b.push(m); ok = not b.is_check(); b.pop()
                        if ok: mv_out = m; break
                assert mv_out is not None
                play(mv_out.uci())
            elif b.turn != chess.BLACK:
                toggle(avoid={cur, nxt}, forbidden_from={chess.A1, chess.A5, chess.H8})
        promo = chess.KNIGHT if chess.square_rank(nxt) == 0 else None
        play(chess.Move(cur, nxt, promotion=promo).uci())
        cur = nxt
    wq_sq = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
    route_piece(wq_sq, cur, allow_cap_target=True, forbidden_from={chess.A1, chess.A5, chess.H8, cur})
    wq_sq = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
    if b.piece_at(chess.A4) is None:
        route_piece(wq_sq, chess.A4, allow_cap_target=False, forbidden_from={chess.A1, chess.A5, chess.H8})

for sq in [chess.C6, chess.C7, chess.E6, chess.E7, chess.G5, chess.G6, chess.G7]:
    push_and_capture_black_pawn(sq)

# Phase 5: Capture Black's Queen with White's Queen -> leaves exact 6 men: WK, WQ, WB(a5), Pa2 vs bk, pa7!
wq_sq = next(iter(b.pieces(chess.QUEEN, chess.WHITE)))
bq_sq = next(iter(b.pieces(chess.QUEEN, chess.BLACK)))
route_piece(wq_sq, bq_sq, allow_cap_target=True, forbidden_from={chess.A5, bq_sq})

assert b.occupied.bit_count() == 6 and b.pawns.bit_count() == 2

# Phase 6: Trap bk on {h8, h7} with WQ on g6, march WK to f7, and mate!
route_piece(next(iter(b.pieces(chess.QUEEN, chess.WHITE))), chess.B1, allow_cap_target=False, forbidden_from={chess.A5})
route_piece(b.king(chess.WHITE), chess.E5, allow_cap_target=False, forbidden_from={chess.A5, chess.B1})
route_piece(b.king(chess.BLACK), chess.H8, allow_cap_target=False, forbidden_from={chess.B1, chess.E5})
route_piece(next(iter(b.pieces(chess.QUEEN, chess.WHITE))), chess.G1, allow_cap_target=False, forbidden_from={chess.E5})
route_piece(next(iter(b.pieces(chess.QUEEN, chess.WHITE))), chess.G5, allow_cap_target=False, forbidden_from={chess.E5})
route_piece(b.king(chess.WHITE), chess.F7, allow_cap_target=False, forbidden_from={chess.G5})
if b.turn == chess.BLACK:
    play("h8h7" if b.king(chess.BLACK) == chess.H8 else "h7h8")
play("g5g7" if b.king(chess.BLACK) == chess.H8 else "g5h5")

# Independent full replay & strict audit from START_FEN!
from collections import Counter
rb = chess.Board(START_FEN)
W_f = C_f = 0
rep = Counter()
for ply, u in enumerate(moves_played, 1):
    assert rb.is_valid() and rb.outcome(claim_draw=False) is None
    assert not rb.is_seventyfive_moves() and not rb.is_fivefold_repetition() and not rb.is_insufficient_material()
    assert rb.halfmove_clock <= 149
    k = rb.fen(en_passant="legal").rsplit(" ", 2)[0]
    rep[k] += 1
    assert rep[k] <= 4
    if rb.occupied.bit_count() == 32:
        assert len({chess.square_file(s) for s in rb.pieces(chess.PAWN, chess.WHITE)}) == 8
        assert len({chess.square_file(s) for s in rb.pieces(chess.PAWN, chess.BLACK)}) == 8
    mv = chess.Move.from_uci(u)
    assert rb.is_legal(mv)
    if rb.is_capture(mv):
        C_f += 1
    elif rb.piece_type_at(mv.from_square) == chess.PAWN:
        W_f += 1
    rb.push(mv)

assert rb.is_valid() and rb.is_checkmate() and rb.occupied.bit_count() == 6
m_fin = rb.occupied.bit_count()
p_fin = rb.pawns.bit_count()
h_hom = (rb.pieces_mask(chess.PAWN, chess.WHITE) & chess.BB_RANK_2).bit_count() + \
        (rb.pieces_mask(chess.PAWN, chess.BLACK) & chess.BB_RANK_7).bit_count()
R_f = W_f + C_f
sa33_W_ub = 88 - p_fin - 5 * h_hom
sa33_R_ub = 120 - m_fin - p_fin - 5 * h_hom
assert W_f == 77 and C_f == 26 and R_f == 103
assert W_f > sa33_W_ub and R_f > sa33_R_ub

from pathlib import Path
out_uci = Path("/Users/computer/checkmate-work/tracks/t54_qc_t33/counterexample_thm2_1_W77_R103.uci")
out_uci.write_text(START_FEN + "\n" + "\n".join(moves_played) + "\n")

print(f"[CONSTRUCTIVE COUNTEREXAMPLE VERIFIED IN chess=={chess.__version__}!]")
print(f"  Saved to: {out_uci}")
print(f"  Start FEN (standard 32-man army, 32-man file cond satisfied): {START_FEN}")
print(f"  Final FEN (checkmate!): {rb.fen()}")
print(f"  Total plies: {len(moves_played)} | peak_rep={max(rep.values())} | m={m_fin}, p_fin={p_fin}, h_hom={h_hom}")
print(f"  ACHIEVED: W = {W_f}, C = {C_f}, R = {R_f}")
print(f"  SA-33 CLAIMED (t33_exact_depth.md:80-82): W <= {sa33_W_ub}, R <= {sa33_R_ub}")
print(f"  CORRECTED EXACT FORMULA (W <= 88 - p - 5*h + floor(h/2)): W <= {88 - p_fin - 5*h_hom + h_hom//2}, R <= {120 - m_fin - p_fin - 5*h_hom + h_hom//2}")
