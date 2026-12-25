"""Construct and independently verify from chess.Board() (assert __debug__, FIDE draw-free)
explicit 2-starter, BOTH-turn paired seeds for ALL THREE pre-D O-O double-slider families:
  1) QBs: missing Qd1 & Bf1, Lower castled O-O (Kg1, Rf1), ALL Upper rights `kq` intact!
  2) QBo: missing Qd8 & Bf1 (J-reflected Qd1 & Bf8 + o-o), Lower castled O-O (Kg1, Rf1), ALL Upper rights `kq` intact!
  3) BB:  missing Bf8 & Bf1, Lower castled O-O (Kg1, Rf1), ALL Upper rights `kq` intact!

Wait: in QBo (`Qd8 & Bf1` missing), if White removes `Qd8` while `kq` stays intact, both `Ra8, Ke8, Rh8` stay unmoved!
Let's verify ALL 3 families x 2 starters x 2 end_turns = 12 full games from chess.Board()!
"""
from collections import deque
from pathlib import Path
import json
import sys
import chess as c

assert __debug__

sys.path.insert(0, '/Users/computer/checkmate-work/tracks/t07_30p_14to16')
import verify_seeds as vs

OUT_DIR = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')

def knight_roundtrip(start_sq, target_sq, forbidden):
    q = deque([(start_sq, [start_sq])])
    seen = {start_sq}
    while q:
        u, path = q.popleft()
        if u == target_sq:
            full = path + list(reversed(path[:-1]))
            return [c.square_name(full[i]) + c.square_name(full[i+1]) for i in range(len(full)-1)]
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen: continue
            if v != target_sq and v in forbidden: continue
            seen.add(v)
            q.append((v, path + [v]))
    raise RuntimeError(f"No roundtrip {c.square_name(start_sq)}->{c.square_name(target_sq)}")

def knight_path(start_sq, target_sq, forbidden):
    q = deque([(start_sq, [start_sq])])
    seen = {start_sq}
    while q:
        u, path = q.popleft()
        if u == target_sq:
            return [c.square_name(path[i]) + c.square_name(path[i+1]) for i in range(len(path)-1)]
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen: continue
            if v != target_sq and v in forbidden: continue
            seen.add(v)
            q.append((v, path + [v]))
    raise RuntimeError(f"No path {c.square_name(start_sq)}->{c.square_name(target_sq)}")

def build_oo_seed(family, second_sq):
    """Build explicit full games from chess.Board() for BOTH starters and BOTH end_turns
    reaching:
      - missing Bf1 and second_sq (d1, d8, or f8)
      - Lower castled O-O (Kg1, Rf1)
      - White knights on (b1, h3), Black knights on (b8, g8)
      - ALL 16 pawns home, Ra1/Ra8/Rh8 home, Ke8 home, ALL Upper castling rights `kq` intact!
      - 0 EP, 0 check, 0 FIDE draws!
    """
    home_occ = set(range(0, 16)) | set(range(48, 64))
    # White's g1 knight goes to h3 (staying off g1 so O-O is legal! And h3 doesn't block anything!)
    # Black's b8 knight does roundtrips to capture f1 (and d1 if QBs), while White's b1 knight shuttles b1<->a3 (or captures d8/f8)!
    # Wait: make sure Black's trip avoids a3, h3, d3, f3 (check Ke1) and White's trip avoids b8/g8/d6/f6 (check Ke8)!
    # Actually: let's build White-move list W and Black-move list B separately, then interleave!
    # Wait:
    # - In ALL 3 families:
    #   Black's g8 knight takes Bf1 and returns to g8! (Wait: avoids h3, d3, f3, a3!)
    #   White's g1 knight moves g1->h3 FIRST (1 move), then White's b1 knight either:
    #     - If second_sq == d1 (QBs): Black's g8 knight ALSO takes d1 and returns to g8! White's b1 knight shuttles b1<->c3? Wait: c3 attacks d1! Use b1<->a3!
    #     - If second_sq in (d8, f8) (QBo, BB): White's b1 knight takes second_sq and returns to b1! (Avoids Black's trip squares!)
    #   Then White plays `e1g1` (O-O)!
    #   Then we have exact target board with White's knights at (b1, h3), Black's knights at (b8, g8), Kg1, Rf1!
    #   And we can flip parity (starter OR end_turn!) using White's 5-move ODD castle loop:
    #     ['g1h1', 'f1e1', 'e1g1', 'g1f1', 'h1g1'] (5 moves = ODD!)
    #   Notice: White's castle loop doesn't touch ANY knight square (`h3` is off `h1`, `g8`/`b8` don't attack `e1,f1,g1,h1`)!

    forb_b = home_occ | {c.D3, c.F3, c.A3, c.H3, c.C3}
    # Wait: to reach f1, a knight MUST go through g3, e3, or d2/h2 (pawns!). g3 and e3 are FREE!
    # To reach d1, a knight MUST go through c3 or e3! So DON'T forbid c3 for Black if QBs; forbid a3 instead!
    forb_b = home_occ | {c.D3, c.F3, c.A3, c.H3}
    b_trip_f1 = knight_roundtrip(c.G8, c.F1, forb_b)
    if family == 'QBs':
        b_trip_d1 = knight_roundtrip(c.G8, c.D1, forb_b)
        b_core = b_trip_f1 + b_trip_d1 # even length, g8 -> f1 -> g8 -> d1 -> g8
        w_core = ['g1h3'] # 1 move, then b1<->a3 shuttles, then e1g1!
        # Note: make sure g1h3 happens BEFORE Black takes f1? Doesn't matter! Even better: do g1h3 on move 1,
        # then shuttle b1<->a3 during Black's trips, then e1g1 at the end!
    else:
        # QBo (second_sq = d8) or BB (second_sq = f8):
        # First Black does b_trip_f1 (while White moves g1->h3 + b1<->a3 shuttles),
        # THEN White's b1 knight takes second_sq and returns to b1 (while Black shuttles b8<->a6),
        # THEN White plays e1g1!
        forb_w = home_occ | {c.D6, c.F6, c.A6, c.H3}
        w_trip_s2 = knight_roundtrip(c.B1, second_sq, forb_w)
        # Keep phases disjoint so zero collisions!

    castle_loop_w = ['g1h1', 'f1e1', 'e1g1', 'g1f1', 'h1g1'] # 5 White moves!
    # Also a 4-move or 2-move shuttle for Black: ['b8a6', 'a6b8'] (doesn't touch g8/f1/d1/etc.)
    # Wait: to avoid fivefold repetition (count < 5), vary Black's shuttle between b8<->a6 and b8<->c6 and g8<->h6!
    b_shuttles = [['b8a6', 'a6b8'], ['b8c6', 'c6b8'], ['g8h6', 'h6g8']]
    w_shuttles = [['b1a3', 'a3b1'], ['h3g5', 'g5h3'], ['h3f4', 'f4h3']]

    def build_one(starter, end_turn):
        # We construct W_moves and B_moves explicitly so that:
        #  - After Phase 1 (captures + O-O), we are at the exact target placement!
        #  - If current turn != end_turn, append the 5-move odd castle loop for White + 4 or 6 Black shuttle moves!
        # Let's simulate directly on chess.Board()!
        b = c.Board()
        b.turn = starter
        seq = []
        sh_idx_w = 0
        sh_idx_b = 0

        def run_side(col, mlist, sh_pool):
            nonlocal sh_idx_w, sh_idx_b
            # Run all moves in mlist for `col`, letting `not col` shuttle using sh_pool (cycling pairs to avoid 5-fold!)
            opp = not col
            sh_state = None # None = at home, else (pair, step=1)
            i = 0
            while i < len(mlist) or sh_state is not None:
                if b.turn == col:
                    assert i < len(mlist)
                    u = mlist[i]; i += 1
                    m = c.Move.from_uci(u)
                    assert b.is_legal(m), f"Illegal {u} in {b.fen()}"
                    b.push(m); seq.append(u)
                else:
                    if sh_state is None:
                        idx = sh_idx_w if opp == c.WHITE else sh_idx_b
                        pair = sh_pool[idx % len(sh_pool)]
                        if opp == c.WHITE: sh_idx_w += 1
                        else: sh_idx_b += 1
                        u = pair[0]
                        sh_state = pair[1]
                    else:
                        u = sh_state
                        sh_state = None
                    m = c.Move.from_uci(u)
                    assert b.is_legal(m), f"Illegal shuttle {u} in {b.fen()}"
                    b.push(m); seq.append(u)

        # Step 1: Move Ng1 -> h3 (1 White move)
        run_side(c.WHITE, ['g1h3'], [['b8a6', 'a6b8'], ['b8c6', 'c6b8']])
        # Step 2: Black captures Bf1 (and Qd1 if QBs) with g8 knight
        if family == 'QBs':
            run_side(c.BLACK, b_trip_f1 + b_trip_d1, [['b1a3', 'a3b1'], ['h3g5', 'g5h3']])
        else:
            run_side(c.BLACK, b_trip_f1, [['b1a3', 'a3b1'], ['h3g5', 'g5h3']])
            # Step 2b: White captures second_sq with b1 knight!
            run_side(c.WHITE, w_trip_s2, [['b8a6', 'a6b8'], ['g8h6', 'h6g8']])
        # Step 3: White plays O-O!
        run_side(c.WHITE, ['e1g1'], [['b8a6', 'a6b8'], ['b8c6', 'c6b8'], ['g8h6', 'h6g8']])

        # Step 4: If turn != end_turn, run the 5-move ODD castle loop for White!
        if b.turn != end_turn:
            # Wait: check that run_side with odd length 5 flips turn!
            # Before Step 4: b.turn == not end_turn.
            # If b.turn == WHITE (want BLACK): W plays 5 moves, B plays 4 moves -> ends on BLACK!
            # If b.turn == BLACK (want WHITE): B plays 1 shuttle out, W plays 5 moves, B plays 5th shuttle back (6 B moves total!) -> ends on WHITE!!
            run_side(c.WHITE, castle_loop_w, [['b8a6', 'a6b8'], ['b8c6', 'c6b8'], ['g8h6', 'h6g8']])

        # Replay from scratch with FIDE draw assertions!
        bf, hm = vs.replay_full(starter, seq)
        goal = c.Board()
        goal.remove_piece_at(c.F1)
        goal.remove_piece_at(second_sq)
        goal.remove_piece_at(c.E1); goal.remove_piece_at(c.H1)
        goal.remove_piece_at(c.G1)
        goal.set_piece_at(c.G1, c.Piece(c.KING, c.WHITE))
        goal.set_piece_at(c.F1, c.Piece(c.ROOK, c.WHITE))
        goal.set_piece_at(c.H3, c.Piece(c.KNIGHT, c.WHITE))
        goal.castling_rights = c.BB_A8 | c.BB_H8
        goal.turn = end_turn
        assert bf.board_fen() == goal.board_fen(), f"Board mismatch:\n  got:  {bf.board_fen()}\n  want: {goal.board_fen()}"
        assert bf.turn == end_turn, (bf.turn, end_turn)
        assert bf.castling_rights == (c.BB_A8 | c.BB_H8), bin(bf.castling_rights)
        assert not bf.has_legal_en_passant() and not bf.is_check()
        return seq, bf.fen(), hm

    out = {}
    for starter in (False, True):
        for end_turn in (False, True):
            seq, fen, hm = build_one(starter, end_turn)
            out[f"{int(starter)}_{int(end_turn)}"] = {"moves": seq, "fen": fen, "max_hm": hm}
    return out

def main():
    all_seeds = {}
    max_hm = 0
    for fam, sq in [('QBs', c.D1), ('QBo', c.D8), ('BB', c.F8)]:
        res = build_oo_seed(fam, sq)
        all_seeds[fam] = res
        f_hm = max(v['max_hm'] for v in res.values())
        max_hm = max(max_hm, f_hm)
        lens = {k: len(v['moves']) for k, v in res.items()}
        print(f"VERIFIED {fam:3s} O-O seed (missing f1 + {c.square_name(sq)}, kq intact): lens={lens}, max_hm={f_hm}")
    out_path = OUT_DIR / 'oo_seeds.json'
    out_path.write_text(json.dumps(all_seeds, indent=2) + '\n')
    print(f"ALL 12 pre-D O-O double-slider seed games verified from chess.Board() (max FIDE hm={max_hm}, 0 draws)! Saved to {out_path}")

if __name__ == '__main__':
    main()
