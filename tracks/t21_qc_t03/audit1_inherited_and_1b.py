"""
SA-21 Adversarial Audit Script #1:
1. Audit ALL inherited claims against pawn31/full.log, pawn31/filter.log, wave4/unlock/both.log,
   and Checkmate-47!
2. Audit ALL 100 seeds in seeds_1b.txt:
   - Are they bipartite? What happens if turn=0 unverified seeds are removed?
   - Can EVERY ONE of the 100 (seed, turn=0) states ACTUALLY be reached from remove(p_home)
     from BOTH White-first and Black-first starts preserving castling tag & zero EP?
   - Check the true quiet halfmove clock after X7xY6 for turn=0 seeds!
3. Audit ALL 18 certificates in certs_1b_18.txt independently from standard initial array
   (both starters, exact tag preservation, zero EP, exact board/turn match to subcase1b.out).
"""

from pathlib import Path
from collections import Counter, deque
import chess

assert __debug__, "Must run without -O!"

PAWN31_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
UNLOCK_DIR = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/unlock"
)
REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
T03 = Path("/Users/computer/checkmate-work/tracks/t03_home_preD")
H = [chess.A8, chess.H8, chess.A1, chess.H1]


def check_inherited_pawn31_and_unlock():
    print("=== 1. INHERITED PAWN31 & WAVE4/UNLOCK AUDIT ===")
    full_lines = (PAWN31_DIR / "full.log").read_text().splitlines()
    fams = {}
    for l in full_lines:
        t, src, dst, tot, left = l.split()
        fams[(t, int(src), int(dst))] = (int(tot), int(left))

    # Check ALL 4 home diagonals across all 8 nonzero tags!
    home_diags = [(0, 41, "a7xb6"), (5, 44, "f7xe6"), (5, 46, "f7xg6"), (7, 46, "h7xg6")]
    nonzero = ["01", "02", "10", "11", "12", "20", "21", "22"]
    print("Home diagonals in pawn31/full.log:")
    for src, dst, name in home_diags:
        present = [t for t in nonzero if (t, src, dst) in fams]
        absent = [t for t in nonzero if (t, src, dst) not in fams]
        print(f"  {name}: present in full.log={present}, omitted={absent}")

    # Check ALL entries in filter.log matching the 4 home diagonals!
    filter_lines = (PAWN31_DIR / "filter.log").read_text().splitlines()[2:]
    home_in_filter = Counter()
    home_in_filter_examples = {}
    for l in filter_lines:
        t, xs, ys, fen = l.split()
        key = (t, f"{xs}x{ys}")
        if f"{xs}x{ys}" in ("a7xb6", "f7xe6", "f7xg6", "h7xg6"):
            home_in_filter[key] += 1
            home_in_filter_examples.setdefault(key, fen)
    print("Home diagonals in pawn31/filter.log (the 1,075 list):")
    if not home_in_filter:
        print("  NONE!")
    else:
        for k, cnt in sorted(home_in_filter.items()):
            print(f"  {k}: {cnt} entries (e.g. {home_in_filter_examples[k]})")

    # Check ALL entries in full.err matching the 4 home diagonals (before filter.py)!
    err_lines = (PAWN31_DIR / "full.err").read_text().splitlines()
    home_in_err = Counter()
    for l in err_lines:
        t, src, dst, raw, u, v = l.split()
        src, dst = int(src), int(dst)
        if (src, dst) in ((0, 41), (5, 44), (5, 46), (7, 46)):
            home_in_err[(t, src, dst)] += 1
    print("Home diagonals in pawn31/full.err (before filter.py):")
    for k, cnt in sorted(home_in_err.items()):
        print(f"  {k}: {cnt}")

    # Check wave4/unlock/both.log!
    print("wave4/unlock/both.log:")
    print((UNLOCK_DIR / "both.log").read_text().strip())
    print("wave4/unlock/both.err length:", len((UNLOCK_DIR / "both.err").read_text()))


def check_bipartiteness_and_turn0_seeds():
    print("\n=== 2. SUBCASE 1b TURN=0 SEED AUDIT ===")
    # Check whether every seed in seeds_1b.txt is ACTUALLY verified at turn=0 or ONLY turn=1,
    # and check if a turn=0 legal history from remove(p_home) exists for ALL 100 seeds!
    seeds = (T03 / "seeds_1b.txt").read_text().splitlines()
    print(f"Total seeds in seeds_1b.txt: {len(seeds)}")
    modes = Counter()
    init_turns = Counter()
    for line in seeds:
        parts = line.split()
        tag, x, y, ph, cm, r, um, v, it = (
            parts[0], int(parts[1]), int(parts[2]), int(parts[3]),
            parts[4], int(parts[5]), int(parts[6]), int(parts[7]), int(parts[8])
        )
        modes[cm] += 1
        init_turns[it] += 1
    print(f"Modes: {dict(modes)}, init_turns: {dict(init_turns)}")

    # Load remove64
    rem = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if chess.square_rank(sq) != 1:
            continue
        s, t = int(s_str), int(t_str)
        for mirror in (False, True):
            tsq = chess.square_mirror(sq) if mirror else sq
            sw = (not bool(s)) ^ mirror
            ew = (not bool(t)) ^ mirror
            ms = [
                chess.Move(
                    chess.square_mirror(chess.parse_square(u[:2])) if mirror else chess.parse_square(u[:2]),
                    chess.square_mirror(chess.parse_square(u[2:])) if mirror else chess.parse_square(u[2:]),
                ).uci()
                for u in moves
            ]
            rem[(tsq, sw, ew)] = ms

    # For EVERY seed in seeds_1b.txt, try to construct and python-chess-verify an ACTUAL
    # legal tag-preserving path from remove(p_home) ending at the EXACT SAME BOARD with turn=0 (Black to move)!
    def reservation(tag):
        res = 0
        if tag[0] == "1": res |= chess.BB_A8
        if tag[0] == "2": res |= chess.BB_H8
        if tag[1] == "1": res |= chess.BB_A1
        if tag[1] == "2": res |= chess.BB_H1
        return res

    ok_t0 = 0
    fail_t0 = []
    for idx, line in enumerate(seeds):
        parts = line.split()
        tag, x, y, ph, cm, r, um, v, it = (
            parts[0], int(parts[1]), int(parts[2]), int(parts[3]),
            parts[4], int(parts[5]), int(parts[6]), int(parts[7]), int(parts[8])
        )
        suffix = parts[9:]
        res = reservation(tag)
        # Replay original suffix to get target board_fen
        b0 = chess.Board()
        b0.remove_piece_at(ph)
        b0.turn = bool(it)
        for u in suffix:
            b0.push(chess.Move.from_uci(u))
        assert b0.turn is True  # ONLY turn=1 was built!
        target_fen = b0.board_fen()

        # Now try to build a turn=0 (Black to move) path from remove(ph) to target_fen!
        # Idea: right before the last move (X7xY6), White must have a legal reversible quiet move `m_out`
        # (knight or unreserved rook) that stays legal across X7xY6 and returns `m_back` AFTER X7xY6!
        # Wait: inserting (m_out before X7xY6) + (m_back after X7xY6) adds +2 White moves!
        # Check parity:
        #   If original suffix started with Black (it == 0), then len(suffix) is ODD (b = w + 1).
        #   Replacing suffix with [m_out] + suffix + [m_back] has White starting (it' = 1),
        #   w' = w + 2 = b + 1, ending with m_back (White's move -> turn = 0)!
        #   WAIT: m_out must not collide with suffix! Even simpler: put m_out RIGHT BEFORE the last 2 plies?
        #   No, if it == 0: suffix = B0 W0 B1 W1 ... B_{k-1} W_{k-1} B_cap.
        #   Wait: we can't put m_out right before B0 unless m_out doesn't interfere with W0..W_{k-1},
        #   OR put m_out right before B_cap? If we put m_out right before B_cap, then it's W_{k-1}, m_out (2 White moves in a row)!
        #   So to insert m_out BEFORE B0, we just pick a White piece untouched by suffix (or an unreserved rook Ra1/Rh1)!
        #   What if it == 1 (White starts, w == b)?
        #   Then we ALSO need a 2-ply Black wait (b_out, b_back) somewhere, starting with Black (it' = 0):
        #   [b_out, m_out, b_back] + suffix + [m_back] -> starts Black, ends White (m_back), turn=0!
        #   Wait: if we put [m_out] at the start, we just need m_out to be untouched throughout suffix!
        #   Let's check ALL candidate White reversible moves at start of suffix (after remove(ph)):
        #   wait: in corner_mode=='lower', Ra1-b1 or Rh1-g1 is blocked at start by Nb1/Ng1!
        #   In that case, insert m_out AFTER Nb1/Ng1 has left b1/g1 (just before the last Black move B_cap? No,
        #   anywhere AFTER b1/g1 is vacated, shifting parity!).
        #   Actually, let's test direct insertion at ANY ply `p` in suffix!
        found = False
        # Build board states along suffix:
        states = []
        bt = chess.Board()
        bt.remove_piece_at(ph)
        bt.turn = bool(it)
        for u in suffix:
            states.append(bt.copy(stack=False))
            bt.push(chess.Move.from_uci(u))
        states.append(bt.copy(stack=False))

        # For turn=0, the LAST move must be White's return `m_back` (after B_cap = suffix[-1]).
        # So right before B_cap, the piece that will play `m_back` must ALREADY be on `m_back.from_square`!
        # Try finding ANY valid White reversible move `w_out` at the end (on target board b0, wait: reverse of `m_back`
        # is a legal quiet tag-preserving White move `w_out` on `b0`!)
        # Wait: if `w_out` is legal on `b0` (`turn=1`) and preserves `res` and isn't a pawn move,
        # then playing `w_out` BEFORE `B_cap` and `w_back` AFTER `B_cap`?
        # Wait: right before `B_cap`, `states[-2]` has `turn=0` (Black to move).
        # Let's check if we can do:
        #   start from `b0` (which has `turn=1`, White to move!) -> NO! In the forward graph,
        #   you CAN'T change parity without starting from `remove(ph)` with opposite turn!
        # Wait: from `remove(ph)` with `it' = 1 - it`:
        #   If `it == 0`: we want `W_0, B_0, W_1, B_1, ..., B_cap, W_last` where we insert ONE White move `w_out`
        #   at index `p` (shifting all `W` moves before `p`? No! Look at `suffix = B0, W0, B1, W1, ..., B_{k-1}, W_{k-1}, B_cap`):
        #   Simply prepend `w_out` at index 0 -> `w_out, B0, W0, B1, W1, ..., B_{k-1}, W_{k-1}, B_cap, w_back`!
        #   Wait: `w_out` at index 0 works IF `w_out` is legal at index 0 AND doesn't collide with `suffix`!
        #   What if `w_out` is ONLY free at some later index (e.g. `Ra1-b1` after `Nb1` moves away)?
        #   Suppose `Nb1` leaves at `W_j`. We can't shift `W_0..W_j` earlier without `W_0` coming before `B_0` —
        #   OH! `W_0` CAN come before `B_0`! Because `W_0, B_0, W_1, B_1, ..., W_j, B_j, [w_out], B_{j+1}, ..., B_cap, w_back`!
        #   WAIT A SECOND! That shifts `W_0..W_j` one ply EARLIER (before `B_0..B_j`), inserts `w_out` right after `B_j`,
        #   and appends `w_back` right after `B_cap`!!
        #   AND if `it == 1` (`suffix = W0, B0, ..., W_{k-1}, B_cap`):
        #   Do a 2-ply Black wait `b_out, b_back` on some untouched Black piece (or put `b_out` at index 0, `b_back` at some index),
        #   e.g. `b_out, W0, b_back, B0`? Wait: `b_back, B0` is two Black moves!
        #   Instead: `b_out, W0, B0, W1, B1, ..., B_j, w_out, B_{j+1} ...` — NO, count lengths:
        #   `B` list: `[b_out] + [b_back] + B_orig` (length `k + 2`), `W` list: `W_orig[:j+1] + [w_out] + W_orig[j+1:] + [w_back]` (length `k + 2`)!
        #   Interleave starting with Black: `B[0], W[0], B[1], W[1], ..., B[k+1] (= B_cap), W[k+1] (= w_back)`!
        # Let's try this automatically for all 100 seeds!
        W_moves = [chess.Move.from_uci(u) for k, u in enumerate(suffix) if (k % 2 == 0) == bool(it)]
        B_moves = [chess.Move.from_uci(u) for k, u in enumerate(suffix) if (k % 2 == 0) != bool(it)]

        def test_seq(start_turn, w_list, b_list):
            # Interleave starting with start_turn
            seq = []
            if start_turn:
                if len(w_list) != len(b_list) + 1:
                    return False
                for wm, bm in zip(w_list, b_list):
                    seq.extend([wm, bm])
                seq.append(w_list[-1])
            else:
                if len(w_list) != len(b_list):
                    return False
                for bm, wm in zip(b_list, w_list):
                    seq.extend([bm, wm])
            b = chess.Board()
            b.remove_piece_at(ph)
            b.turn = start_turn
            for m in seq:
                if not b.is_legal(m) or b.is_castling(m):
                    return False
                b.push(m)
                if (b.castling_rights & res) != res:
                    return False
            return (b.board_fen() == target_fen and b.turn is False and not b.has_legal_en_passant() and not b.is_check())

        # Candidate w_out moves from target board b0 (turn=1)
        w_cands = []
        for m in b0.legal_moves:
            if b0.is_capture(m) or b0.is_castling(m) or b0.piece_type_at(m.from_square) == chess.PAWN:
                continue
            q = b0.copy(stack=False)
            q.push(m)
            if (q.castling_rights & res) == res and not q.is_check():
                w_cands.append((m, chess.Move(m.to_square, m.from_square)))

        if it == 0:
            # Need start_turn = True, len(w_list) = len(B_moves) + 1 = len(W_moves) + 2
            for w_out, w_back in w_cands:
                for pos in range(len(W_moves) + 1):
                    w_list = W_moves[:pos] + [w_out] + W_moves[pos:] + [w_back]
                    if test_seq(True, w_list, B_moves):
                        found = True
                        break
                if found:
                    break
        else:
            # it == 1: len(W_moves) == len(B_moves). Need start_turn = False, len(w_list) == len(b_list).
            # Add (w_out, w_back) to W_moves and a 2-ply Black wait (b_out, b_back) at start!
            b_start = chess.Board()
            b_start.remove_piece_at(ph)
            b_start.turn = False
            b_cands = []
            for m in b_start.legal_moves:
                if b_start.is_capture(m) or b_start.is_castling(m) or b_start.piece_type_at(m.from_square) == chess.PAWN:
                    continue
                q = b_start.copy(stack=False)
                q.push(m)
                if (q.castling_rights & res) == res and not q.is_check():
                    b_cands.append((m, chess.Move(m.to_square, m.from_square)))
            for b_out, b_back in b_cands:
                for bpos in range(len(B_moves)):
                    b_list = B_moves[:bpos] + [b_out, b_back] + B_moves[bpos:]
                    for w_out, w_back in w_cands:
                        for wpos in range(len(W_moves) + 1):
                            w_list = W_moves[:wpos] + [w_out] + W_moves[wpos:] + [w_back]
                            if test_seq(False, w_list, b_list):
                                found = True
                                break
                        if found:
                            break
                    if found:
                        break
                if found:
                    break
        if found:
            ok_t0 += 1
        else:
            fail_t0.append((idx, tag, x, y, ph, cm, it))
    print(f"Constructed & verified turn=0 legal paths for {ok_t0} / {len(seeds)} seeds (failures: {len(fail_t0)})")
    for f in fail_t0[:10]:
        print("  FAIL t0:", f)


def check_18_certs_independently():
    print("\n=== 3. INDEPENDENT AUDIT OF 18 CERTS IN certs_1b_18.txt ===")
    out_lines = [l for l in (T03 / "subcase1b.out").read_text().splitlines() if l.startswith("MISS ")]
    cert_lines = (T03 / "certs_1b_18.txt").read_text().splitlines()
    assert len(out_lines) == len(cert_lines) == 18

    rem = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_str, s_str, t_str, *moves = line.split()
        sq = chess.parse_square(sq_str)
        if chess.square_rank(sq) != 1:
            continue
        s, t = int(s_str), int(t_str)
        for mirror in (False, True):
            tsq = chess.square_mirror(sq) if mirror else sq
            sw = (not bool(s)) ^ mirror
            ew = (not bool(t)) ^ mirror
            ms = [
                chess.Move(
                    chess.square_mirror(chess.parse_square(u[:2])) if mirror else chess.parse_square(u[:2]),
                    chess.square_mirror(chess.parse_square(u[2:])) if mirror else chess.parse_square(u[2:]),
                ).uci()
                for u in moves
            ]
            rem[(tsq, sw, ew)] = ms

    def reservation(tag):
        res = 0
        if tag[0] == "1": res |= chess.BB_A8
        if tag[0] == "2": res |= chess.BB_H8
        if tag[1] == "1": res |= chess.BB_A1
        if tag[1] == "2": res |= chess.BB_H1
        return res

    for i, (ol, cl) in enumerate(zip(out_lines, cert_lines)):
        op = ol.split()
        cp = cl.split()
        tag, x, y, ph = cp[0], int(cp[1]), int(cp[2]), int(cp[3])
        r, u1, u2, v, it = int(cp[4]), int(cp[5]), int(cp[6]), int(cp[7]), int(cp[8])
        suffix = cp[9:]
        # Check exact match to subcase1b.out!
        assert op[1] == tag and int(op[2]) == x and int(op[3]) == y and int(op[4]) == ph
        assert int(op[5].split("=")[1]) == r
        ou1, ou2 = map(int, op[6].split("=")[1].strip("()").split(","))
        assert {ou1, ou2} == {u1, u2} and int(op[7].split("=")[1]) == v
        res = reservation(tag)
        fens = []
        for start_w in (True, False):
            full = rem[(ph, start_w, bool(it))] + suffix
            b = chess.Board()
            b.turn = start_w
            for ply, uci in enumerate(full):
                m = chess.Move.from_uci(uci)
                assert b.is_legal(m), f"Illegal cert {i} start={start_w} ply={ply} {uci}"
                assert not b.is_castling(m)
                b.push(m)
                assert (b.castling_rights & res) == res
            assert b.turn is False  # Upper to move (victim was Upper a6/h6)
            assert not b.is_check() and not b.has_legal_en_passant()
            assert b.occupied.bit_count() == 30
            assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition()
            assert b.halfmove_clock == 1
            fens.append(b.board_fen())
        assert fens[0] == fens[1]
    print("[PASS] All 18/18 certificates independently verified (both starters, exact match to subcase1b.out, zero 5-fold/75-move triggers, halfmove_clock=1)!")


if __name__ == "__main__":
    check_inherited_pawn31_and_unlock()
    check_bipartiteness_and_turn0_seeds()
    check_18_certs_independently()
