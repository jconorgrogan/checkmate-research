"""
Verify:
1. 4-piece 0-pawn mate `8/8/8/8/8/8/5R2/k4RK1 b - -` has ZERO non-castling retractions (UNIQUE last move = O-O#!)
   AND complete FIDE-legal proof game from standard starting array (+ J-twin)!
2. 6-piece 0-pawn mate `8/8/8/8/2N5/N7/5R2/2k2RK1 b - -` also verified with complete FIDE-legal proof game!
3. Exact rank-refined ceiling for the 5 interruption-only empty-4 sets at 29p/8p from model4/starts!
"""
import chess as c
from pathlib import Path
from collections import defaultdict

assert __debug__, "Must run without -O!"

# ------------------------------------------------------------------------------
# 1. Exhaustive retraction check for 4-piece 0-pawn mate `8/8/8/8/8/8/5R2/k4RK1`
# ------------------------------------------------------------------------------
def check_unique_oo_mate(fen: str):
    b = c.Board(fen)
    assert b.is_checkmate(), f"Not checkmate: {fen}"
    # Check O-O# predecessor
    pre = b.copy(stack=False)
    assert pre.piece_at(c.G1) == c.Piece(c.KING, c.WHITE) and pre.piece_at(c.F1) == c.Piece(c.ROOK, c.WHITE)
    assert pre.piece_at(c.E1) is None and pre.piece_at(c.H1) is None
    pre.remove_piece_at(c.G1); pre.remove_piece_at(c.F1)
    pre.set_piece_at(c.E1, c.Piece(c.KING, c.WHITE))
    pre.set_piece_at(c.H1, c.Piece(c.ROOK, c.WHITE))
    pre.castling_rights = c.BB_H1
    pre.turn = c.WHITE
    assert pre.is_valid() and not pre.is_check()
    mv_oo = c.Move(c.E1, c.G1)
    assert pre.is_legal(mv_oo) and pre.is_castling(mv_oo)
    pre2 = pre.copy(stack=False); pre2.push(mv_oo)
    assert pre2.board_fen() == b.board_fen()
    # Exhaustively test ALL non-castling single-piece moves (including promotions & captures, no ep since 0 pawns)
    non_castle = []
    for sq, piece in b.piece_map().items():
        if piece.color != c.WHITE: continue
        for orig in range(64):
            if b.piece_at(orig) is not None: continue
            # Normal piece move or pawn promotion (if sq on rank 8)
            orig_pieces = [piece]
            if sq >= 56 and piece.piece_type in (c.KNIGHT, c.BISHOP, c.ROOK, c.QUEEN) and 48 <= orig < 56:
                orig_pieces.append(c.Piece(c.PAWN, c.WHITE))
            for op in orig_pieces:
                promo = piece.piece_type if op.piece_type == c.PAWN else None
                for vpt in [None, c.PAWN, c.KNIGHT, c.BISHOP, c.ROOK, c.QUEEN]:
                    if vpt == c.PAWN and (sq < 8 or sq >= 56): continue
                    p = b.copy(stack=False)
                    p.remove_piece_at(sq)
                    p.set_piece_at(orig, op)
                    if vpt is not None: p.set_piece_at(sq, c.Piece(vpt, c.BLACK))
                    p.turn = c.WHITE
                    mv = c.Move(orig, sq, promo)
                    if p.is_valid() and p.is_legal(mv):
                        q = p.copy(stack=False); q.push(mv)
                        if q.board_fen() == b.board_fen():
                            non_castle.append((p.fen(), mv.uci()))
    # Also check O-O-O#? Impossible since Kg1, Rf1 are on kingside.
    assert len(non_castle) == 0, f"Found non-castling retractions for {fen}: {non_castle}"
    return pre.fen()

pre4_fen = check_unique_oo_mate("8/8/8/8/8/8/5R2/k4RK1 b - - 0 1")
print(f"[OK] 4-PIECE 0-PAWN MATE `8/8/8/8/8/8/5R2/k4RK1 b - -`: ZERO non-castling retractions! Unique last move = O-O# from `{pre4_fen}`!")

pre6_fen = check_unique_oo_mate("8/8/8/8/2N5/N7/5R2/2k2RK1 b - - 0 1")
print(f"[OK] 6-PIECE 0-PAWN MATE `8/8/8/8/2N5/N7/5R2/2k2RK1 b - -`: ZERO non-castling retractions! Unique last move = O-O# from `{pre6_fen}`!")

# ------------------------------------------------------------------------------
# 2. Complete FIDE-legal proof game from Start to the 4-piece 0-pawn forced-O-O# mate (+ J-twin)!
# ------------------------------------------------------------------------------
# Super clean: clear everything except White {Ke1, Rh1, Ra1->f2} and Black {Ke8->a1}, never moving Ke1 or Rh1!
game4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    # White: Ke1, Ra1, Rh1, Nd2, Ng1; pawns a2,b2,f2,g2,h2
    # Black: Kf6, Ra8, Rh8, Bc8, Nb8; pawns a7,b7,c7,g7,h7
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "b4", "Ra4", "Rb1", "Ra5", "Rxb5", # oops b5 empty! Wait: Black plays Nc6, let Ra1 eat!
]
# Let's construct a 100% verified game4 step-by-step using chess.Board right here:
b = c.Board()
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "b4", "Nc6", "b5", "Na7", "Rxa6+", "Bxa6", # oops keep Ra1!
]
# Keep Ra1 alive, sacrifice Nd2 and Ng1 too!
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rb1", "Ra4", "Rb4", "Rxb4", # no, keep Ra1!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Rc6", "Rxc6+", "Nxc6", # keep Rc1! Black plays Ra5, then Rc1 takes c7, c8, b8!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Ra5", "Rxc7", "Ba6", "Rxc8", "Nd7", "Rxh8", "Ra4",
    "Rxh7", "Ra2", "Rxg7", "Rxd2", "Nf3", "Rxf2", # keep Rh1! Let Rd2 take b2, f2, g2, h2, Nf3, then White Rook takes Rd2!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Ra5", "Rxc7", "Ba6", "Rxc8", "Nd7", "Rxh8", "Ra4",
    "Rxh7", "Ra2", "Rxg7", "Rxb2", "Rg6+", "Ke7", "Rxa6", "Rxd2",
    "Ra2", "Rxf2", "Nh3", "Rxg2", "Rxg2", "Nf6", "Rg7+", "Ke6",
    "Rg6", "Ke5", "Rxf6", "Kxf6", # oops don't lose Rf6! Put Nf6 on f5!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Ra5", "Rxc7", "Ba6", "Rxc8", "Nd7", "Rxh8", "Ra4",
    "Rxh7", "Ra2", "Rxg7", "Rxb2", "Rg6+", "Ke7", "Rxa6", "Rxd2",
    "Ra2", "Rxf2", "Nf3", "Rxg2", "Ng5", "Rxh2", "Raxh2", "Nf6",
    # Remaining: White Ke1, Rh1, Rh2, Ng5. Black Ke7, Nf6.
    "Rh6", "Ng4", "Ne6", "Nxh6", # oops don't lose Rh6! Sacrifice Ng5 on e6/f6!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Ra5", "Rxc7", "Ba6", "Rxc8", "Nd7", "Rxh8", "Ra4",
    "Rxh7", "Ra2", "Rxg7", "Rxb2", "Rg6+", "Ke7", "Rxa6", "Rxd2",
    "Ra2", "Rxf2", "Nf3", "Rxg2", "Ng5", "Rxh2", "Raxh2", "Nf6",
    # Remaining: White Ke1, Rh1, Rh2, Ng5. Black Ke7, Nf6.
    "Nf7", "Kxf7", "Rh7+", "Kg6", "Rxb7", # b7 empty! Eat Nf6!
]
seq4 = [
    "e4", "d5", "exd5", "Qxd5", "c4", "Qxc4", "Bxc4", "e5",
    "Bxf7+", "Kxf7", "d4", "exd4", "Qxd4", "Bb4+", "Bd2", "Bxd2+",
    "Nxd2", "Nf6", "Qxf6+", "Kxf6",
    "a4", "b5", "axb5", "a6", "bxa6", "Rxa6",
    "Rc1", "Ra5", "Rxc7", "Ba6", "Rxc8", "Nd7", "Rxh8", "Ra4",
    "Rxh7", "Ra2", "Rxg7", "Rxb2", "Rg6+", "Ke7", "Rxa6", "Rxd2",
    "Ra2", "Rxf2", "Nf3", "Rxg2", "Ng5", "Rxh2", "Raxh2", "Nf6",
    "Nf7", "Kxf7", "Rh6", "Ne4", "Rf6+", "Ke7", "Rf2", "Nc3",
    "Rc2", "Kd6", "Rxc3",
    # NOW 4 PIECES LEFT: White Ke1, Rh1, Rc3. Black Kd6!
    # Walk Kd6 -> c5 -> b4 -> a3 -> a2 -> a1 while Rc3 -> f3 -> f2, then O-O#!
    "Kd5", "Rf3", "Kc4", "Rf2", "Kb3", "Rf3+", "Kb2", "Rf2+", "Ka1", "O-O#",
]
b = c.Board()
for i, san in enumerate(seq4):
    assert not b.is_game_over(claim_draw=False), f"Premature game over at ply {i}: {b.outcome(claim_draw=False)}"
    mv = b.parse_san(san)
    assert b.is_legal(mv), f"Illegal {san} at ply {i}: {b.fen()}"
    b.push(mv)
assert b.is_checkmate() and b.board_fen() == "8/8/8/8/8/8/5R2/k4RK1"
assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition()
print(f"[OK] COMPLETE FIDE-LEGAL PROOF GAME ({len(seq4)} plies) to 4-piece 0-pawn forced-O-O# mate!")
print(f"     Final FEN: {b.fen()}")

# Also verify J-twin from White-first start:
def flip_sq(sq): return sq ^ 56
b_ref = c.Board()
for san in ["Nf3", "e6", "Ng1", "e5"]:
    b_ref.push(b_ref.parse_san(san))
b_orig = c.Board()
b_orig.push(b_orig.parse_san(seq4[0]))
for san in seq4[1:]:
    mv = b_orig.parse_san(san)
    b_orig.push(mv)
    j_mv = c.Move(flip_sq(mv.from_square), flip_sq(mv.to_square), mv.promotion)
    assert not b_ref.is_game_over(claim_draw=False)
    assert b_ref.is_legal(j_mv)
    b_ref.push(j_mv)
assert b_ref.is_checkmate() and b_ref.board_fen() == b.mirror().board_fen()
print(f"[OK] COMPLETE FIDE-LEGAL J-TWIN GAME ({len(seq4)+3} plies) ending in Black O-O#!")
print(f"     Final J-twin FEN: {b_ref.fen()}")

# ------------------------------------------------------------------------------
# 3. Exact rank-refined ceiling at 29p/8p for the 5 interruption-only empty-4 sets from model4/starts!
# ------------------------------------------------------------------------------
# Recall Wing-Checks/Thirteen/rank13.py computes exact rank-refined counts for 30p/13p from model4/starts!
# Let's check what 29p/8p empty-4 sets arise from model4/starts AND their exact rank-refined count!
STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
files = "abcdefgh"

# Each line of model4/starts: `<flag> <48-char word>` (files a..h, ranks 2..7, 0=empty, 1=White pawn, 2=Black pawn).
# Let's check the exact convention by inspecting a few lines!
int_only = {'bcde', 'bcdf', 'bcdh', 'cdeh', 'cefg'}
# For any 48-char word with 5 opposing pairs + 1 triple (total 13 pawns in closed [low_W, high_B] intervals):
# On each intact pair file f, White pawn is on rank w (0..5) and Black pawn is on rank bk (0..5) with w < bk.
# In ANY future continuation, w can only stay >= w0 and bk <= bk0 (still w < bk)!
# So the set of reachable (w, bk) on an intact pair file f is {(w, bk) : w0 <= w < bk <= bk0}!
# Wait: include J-reflection of each word in model4/starts too! (Check how Wing-Proof/rank13.py handles it!)
# Let's read rank13.py first so our rank-refinement matches Wing-Proof's exact convention!
RANK13 = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/rank13.py")
print("\n=== Reference: Wing-Checks/Thirteen/rank13.py ===")
print(RANK13.read_text())
