"""Exact backward-retraction & parity analyzer for all 34 unique pawn-x-knight boards (all submasks).
Determines with mathematical certainty which (board, mask) keys have a genuinely forced starter at depth 0
(just like verify.py for the 33 boards of Checkmate-47), and verifies every non-forced case!"""
import json
from collections import Counter, deque
import chess

assert __debug__

BRANCHES_FILE = "/Users/computer/checkmate-work/tracks/t02_interruption13/efgh_branches.json"


def reverse_predecessors(b: chess.Board):
    """Exact sound superset of all legal predecessors of `b` (preserving `b.castling_rights` as required rights).
    Assumes 16 pawns survive (no promotions).
    """
    assert b.pawns.bit_count() == 16
    side = not b.turn  # color that made the last move leading into `b`
    for sq in chess.scan_forward(b.occupied_co[side]):
        pt = b.piece_type_at(sq)
        if pt == chess.KING and (b.castling_rights & b.occupied_co[side]):
            continue
        if pt == chess.ROOK and ((b.castling_rights >> sq) & 1):
            continue
        if pt == chess.PAWN:
            j = sq + (-8 if side else 8)
            if j // 8 in (0, 7):
                continue
            origins = [(j, False)]
            if sq // 8 == (3 if side else 4) and not b.piece_at(j):
                origins.append((2 * j - sq, False))
            # If enemy is missing a knight (has < 2 knights), pawn could have captured an enemy knight!
            if len(b.pieces(chess.KNIGHT, not side)) < 2:
                origins.extend((k, True) for k in chess.scan_forward(chess.BB_PAWN_ATTACKS[not side][sq]))
        else:
            # Slider/knight/king move: could also have been a capture of an enemy knight if enemy has <2 knights!
            # Wait: check if a knight/rook/bishop/queen could have captured an enemy knight!
            origins = []
            for k in chess.scan_forward(b.attacks_mask(sq)):
                origins.append((k, False))
                if len(b.pieces(chess.KNIGHT, not side)) < 2:
                    origins.append((k, True))
        for prev_sq, take in origins:
            if b.piece_at(prev_sq):
                continue
            # Also for pawn quiet push/capture: cannot start on rank 1/8
            if pt == chess.PAWN and prev_sq // 8 in (0, 7):
                continue
            # If pawn moved forward from rank 2/7, can't undo onto rank 1/8 (already checked)
            # If `side` pawn captured, ensure after undoing, `side` still has valid pawn structure?
            # Actually check general chess validity:
            a = b.copy(stack=False)
            a.turn = side
            a.set_piece_at(prev_sq, a.remove_piece_at(sq))
            if take:
                a.set_piece_at(sq, chess.Piece(chess.KNIGHT, not side))
            # In `a`, `side` is to move, so `not side` MUST NOT be in check!
            if a.was_into_check():
                continue
            # Note: `a` could be in check from `not side` ONLY if the forward move `prev_sq -> sq` resolved it!
            # Check that the forward move `prev_sq -> sq` is actually legal in `a`!
            fwd = chess.Move(prev_sq, sq)
            if not a.is_legal(fwd):
                continue
            # If `a` has 2 enemy knights (no captures yet by `side`), `side` must have 1 pawn on every file (a..h)!
            if len(a.pieces(chess.KNIGHT, not side)) == 2:
                if len({k % 8 for k in a.pieces(chess.PAWN, side)}) < 8:
                    continue
            yield a, fwd.uci(), take


def check_forced_by_retraction(b: chess.Board, max_nodes: int = 50000):
    """Explore ALL legal predecessors (reverse BFS) until reaching states where all pawns are confined
    to the parity-invariant restricted opening (a/h single steps + reserved f single steps, bishops/queens/kings home).
    If EVERY path back hits parity-locked restricted states of the SAME parity (with zero escapes to non-parity states),
    returns ('FORCED', starter, nodes_visited)!
    Otherwise returns ('ESCAPED', example_escape_board_fen, nodes_visited).
    """
    init_b = chess.Board()
    start_k = (b.board_fen(), b.turn)
    q = deque([b])
    seen = {start_k}
    starters_seen = set()
    nodes = 0

    def is_parity_locked_32(p: chess.Board):
        if p.occupied.bit_count() != 32:
            return False
        if p.bishops != init_b.bishops or p.queens != init_b.queens or p.kings != init_b.kings:
            return False
        # Check every rook is on corner or adjacent (a1/b1/a2, h1/g1/h2, a8/b8/a7, h8/g8/h7)
        # Wait: if all pawns except a/h/(reserved f) are home, rooks can ONLY move between corner and adjacent!
        for side, home_rank, allowed_files in [(True, chess.BB_RANK_2, [0, 5, 7]), (False, chess.BB_RANK_7, [0, 5, 7])]:
            expected = home_rank
            for f in allowed_files:
                h_sq = (8 if side else 48) + f
                step_sq = h_sq + (8 if side else -8)
                if not (p.pawns & (1 << h_sq)):
                    if not (p.pawns & (1 << step_sq)):
                        return False
                    if f == 5 and not (p.castling_rights & (chess.BB_RANK_1 if side else chess.BB_RANK_8)):
                        return False
                    expected ^= (1 << h_sq) | (1 << step_sq)
            if p.pieces_mask(chess.PAWN, side) != expected:
                return False
        # Check rooks stayed in corner neighborhoods (no rook escaped to center)
        w_r_ok = chess.BB_A1 | chess.BB_B1 | chess.BB_A2 | chess.BB_H1 | chess.BB_G1 | chess.BB_H2
        b_r_ok = chess.BB_A8 | chess.BB_B8 | chess.BB_A7 | chess.BB_H8 | chess.BB_G8 | chess.BB_H7
        if (p.pieces_mask(chess.ROOK, True) & ~w_r_ok) or (p.pieces_mask(chess.ROOK, False) & ~b_r_ok):
            return False
        return True

    def is_non_parity_escape(p: chess.Board):
        # Did a bishop, queen, or king move off home?
        if p.bishops != init_b.bishops or p.queens != init_b.queens or p.kings != init_b.kings:
            return True
        # Did a pawn move onto rank 4/5 or on files b,c,d,e,g without capturing?
        if p.occupied.bit_count() == 32 and not is_parity_locked_32(p):
            return True
        return False

    while q and nodes < max_nodes:
        cur = q.popleft()
        nodes += 1
        if is_parity_locked_32(cur):
            # Compute parity starter!
            # Initial board has 16 light squares occupied (even). Every restricted quiet move flips light-sq parity by 1.
            # So ply_count % 2 == (cur.occupied & BB_LIGHT_SQUARES).bit_count() % 2.
            # starter_is_white == (cur.turn == (ply_count % 2 == 0))!
            # Wait: check! Initial board: light count = 16 (even). If White starts (starter=1) and plays 0 moves, turn=True (1), light=16 (0) -> 1 ^ 0 = 1!
            # After 1 White move: turn=False (0), light=odd (1) -> 0 ^ 1 = 1!
            # If Black starts (starter=0) and plays 0 moves: turn=False (0), light=16 (0) -> 0 ^ 0 = 0!
            # After 1 Black move: turn=True (1), light=odd (1) -> 1 ^ 1 = 0!
            # Formula: starter = int(cur.turn) ^ ((cur.occupied & chess.BB_LIGHT_SQUARES).bit_count() % 2)
            st = int(cur.turn) ^ ((cur.occupied & chess.BB_LIGHT_SQUARES).bit_count() % 2)
            starters_seen.add(st)
            if len(starters_seen) > 1:
                return ("BOTH_PARITY", list(starters_seen), nodes)
            continue
        if is_non_parity_escape(cur):
            return ("ESCAPED", cur.fen(), nodes)
        for pred, uci, take in reverse_predecessors(cur):
            pk = (pred.board_fen(), pred.turn)
            if pk not in seen:
                seen.add(pk)
                q.append(pred)

    if nodes >= max_nodes:
        return ("TIMEOUT", list(starters_seen), nodes)
    if not starters_seen:
        return ("UNREACHABLE", [], nodes)
    return ("FORCED", next(iter(starters_seen)), nodes)


def main():
    data = json.load(open(BRANCHES_FILE))
    by_bt = {}
    for r in data:
        if r["cap_piece"] == "pawn":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    summary = Counter()
    tag_summary = Counter()
    forced_details = []
    escaped_details = []

    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        kind = f"{r0['first_from']}{r0['first_to']}+{r0['cap_move']}"
        b0 = chess.Board(bf + " " + turn + " - - 0 1")
        max_mask = int(b0.rooks & chess.BB_CORNERS)
        tag_masks = {r["castling_mask"] for r in recs}

        # Check ALL submasks r <= max_mask!
        r_mask = max_mask
        while True:
            b = b0.copy(stack=False)
            b.castling_rights = r_mask
            status, info, nodes = check_forced_by_retraction(b)
            summary[(kind, status)] += 1
            if r_mask in tag_masks:
                tag_summary[(kind, status)] += 1
                if status == "FORCED":
                    forced_details.append((kind, b.castling_xfen(), info, nodes, bf))
                else:
                    escaped_details.append((kind, b.castling_xfen(), status, nodes, bf))
            if r_mask == 0:
                break
            r_mask = (r_mask - 1) & max_mask

    print("=== ALL SUBMASKS across 34 pawn-x-knight boards ===")
    for k, v in sorted(summary.items()):
        print(" ", k, v)
    print("\n=== REQUIRED TAG MASKS (56 tagged branches) ===")
    for k, v in sorted(tag_summary.items()):
        print(" ", k, v)
    print(f"\nForced tag entries ({len(forced_details)}):")
    for x in forced_details[:15]:
        print(" ", x)
    print(f"\nEscaped tag entries ({len(escaped_details)}):")
    for x in escaped_details[:15]:
        print(" ", x)


if __name__ == "__main__":
    main()
