"""Inspect the exact depth-1 continuation tree (quiet moves + captures) of all 53 genuine depth-0 vampire keys
among the 34 pawn-x-knight boards, and check which depth-1 children remain forced under exact retraction!"""
import json
from collections import Counter, deque
import chess

from analyze_pxn_vampires import reverse_predecessors, BRANCHES_FILE

assert __debug__


def classify_retraction(b: chess.Board, max_nodes: int = 8000):
    init_b = chess.Board()
    def is_parity_locked_32(p: chess.Board):
        if p.occupied.bit_count() != 32: return False
        if p.bishops != init_b.bishops or p.queens != init_b.queens or p.kings != init_b.kings: return False
        for side, home_rank, allowed_files in [(True, chess.BB_RANK_2, [0, 5, 7]), (False, chess.BB_RANK_7, [0, 5, 7])]:
            expected = home_rank
            for f in allowed_files:
                h_sq = (8 if side else 48) + f
                step_sq = h_sq + (8 if side else -8)
                if not (p.pawns & (1 << h_sq)):
                    if not (p.pawns & (1 << step_sq)): return False
                    if f == 5 and not (p.castling_rights & (chess.BB_RANK_1 if side else chess.BB_RANK_8)): return False
                    expected ^= (1 << h_sq) | (1 << step_sq)
            if p.pieces_mask(chess.PAWN, side) != expected: return False
        w_r_ok = chess.BB_A1 | chess.BB_B1 | chess.BB_A2 | chess.BB_H1 | chess.BB_G1 | chess.BB_H2
        b_r_ok = chess.BB_A8 | chess.BB_B8 | chess.BB_A7 | chess.BB_H8 | chess.BB_G8 | chess.BB_H7
        if (p.pieces_mask(chess.ROOK, True) & ~w_r_ok) or (p.pieces_mask(chess.ROOK, False) & ~b_r_ok): return False
        return True

    q = deque([b])
    seen = {(b.board_fen(), b.turn)}
    starters = set()
    nodes = 0
    while q and nodes < max_nodes:
        cur = q.popleft()
        nodes += 1
        if is_parity_locked_32(cur):
            st = int(cur.turn) ^ ((cur.occupied & chess.BB_LIGHT_SQUARES).bit_count() % 2)
            starters.add(st)
            if len(starters) > 1:
                return ("BOTH", sorted(starters), nodes)
            continue
        if cur.occupied.bit_count() == 32 and not is_parity_locked_32(cur):
            return ("ESCAPED", cur.fen(), nodes)
        for pred, uci, take in reverse_predecessors(cur):
            pk = (pred.board_fen(), pred.turn)
            if pk not in seen:
                seen.add(pk)
                q.append(pred)
    if nodes >= max_nodes:
        return ("DEEP", sorted(starters), nodes)
    if not starters:
        return ("UNREACHABLE", [], nodes)
    return ("FORCED", next(iter(starters)), nodes)


def main():
    data = json.load(open(BRANCHES_FILE))
    by_bt = {}
    for r in data:
        if r["cap_piece"] == "pawn":
            by_bt.setdefault((r["board_fen"], r["turn"]), []).append(r)

    # Collect all 45 forced tagged (bf, mask) and all 53 forced submask (bf, mask)
    forced_keys = []
    for (bf, turn), recs in sorted(by_bt.items()):
        r0 = recs[0]
        kind = f"{r0['first_from']}{r0['first_to']}+{r0['cap_move']}"
        if kind == "f6g5+g2h3":
            continue
        b0 = chess.Board(bf + " " + turn + " - - 0 1")
        max_mask = int(b0.rooks & chess.BB_CORNERS)
        tag_masks = {r["castling_mask"] for r in recs}
        r_mask = max_mask
        while True:
            b = b0.copy(stack=False); b.castling_rights = r_mask
            st, info, _ = classify_retraction(b)
            if st == "FORCED":
                forced_keys.append((kind, bf, r_mask, b.castling_xfen(), info, r_mask in tag_masks))
            if r_mask == 0:
                break
            r_mask = (r_mask - 1) & max_mask

    print(f"Total forced depth-0 vampire keys: {len(forced_keys)} (in tags: {sum(x[5] for x in forced_keys)})")
    # Expand ALL legal tag-preserving depth-1 moves!
    d1_move_types = Counter()
    d1_quiet_status = Counter()
    d1_still_forced = []
    d1_captures = Counter()
    d1_unique_quiet = set()

    for kind, bf, r_mask, r_str, forced_st, in_tag in forced_keys:
        b = chess.Board(bf + " b - - 0 1")
        b.castling_rights = r_mask
        assert not b.is_checkmate() and not b.is_stalemate()
        for m in b.legal_moves:
            assert not b.is_castling(m)
            q = b.copy(stack=False)
            q.push(m)
            if q.castling_rights != r_mask:
                continue
            if b.is_capture(m):
                d1_captures[(kind, m.uci(), in_tag)] += 1
                continue
            d1_move_types[(kind, m.uci())] += 1
            d1_unique_quiet.add((q.board_fen(), r_mask))
            st, info, nodes = classify_retraction(q, max_nodes=4000)
            d1_quiet_status[(kind, st)] += 1
            if st == "FORCED":
                d1_still_forced.append((kind, r_str, m.uci(), forced_st, info, nodes, bf))

    print("\nDepth-1 CAPTURE exits (3rd capture!) across 53 forced keys:")
    for k, v in sorted(d1_captures.items()):
        print(" ", k, v)
    print(f"\nDepth-1 QUIET edges total: {sum(d1_move_types.values())}, distinct (board, mask): {len(d1_unique_quiet)}")
    print("Depth-1 QUIET move breakdown:")
    for k, v in sorted(d1_move_types.items()):
        print(" ", k, v)
    print("\nDepth-1 QUIET retraction status:")
    for k, v in sorted(d1_quiet_status.items()):
        print(" ", k, v)
    print(f"\nDepth-1 STILL FORCED edges ({len(d1_still_forced)}):")
    for x in d1_still_forced[:25]:
        print(" ", x)


if __name__ == "__main__":
    main()
