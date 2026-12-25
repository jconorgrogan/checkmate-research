"""Demonstrate an explicit FIDE 5-fold repetition counterexample to VERBATIM concatenation
G_alt + S on direct_kf2_fide.cert (442/626 entries), AND prove that suffix loop-erasure
G_alt + loop_erase(S) resolves it cleanly with max_rep <= 2 and alt_clock <= real_clock."""
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

CERTS = Path('/Users/computer/checkmate-work/tracks/t04_home_postD/certs')
REMOVE_PATH = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove')

rem = {}
for line in REMOVE_PATH.read_text().splitlines():
    h_s, s, t, *moves = line.split()
    h = c.parse_square(h_s)
    if h // 8 != 1: continue
    first = not int(s); end_t = not int(t)
    rem[(h, first, end_t)] = moves
    mmoves = [c.Move(c.Move.from_uci(u).from_square ^ 56, c.Move.from_uci(u).to_square ^ 56).uci() for u in moves]
    rem[(h ^ 56, not first, not end_t)] = mmoves

def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

# Find a direct_kf2_fide entry ending in a reversible quiet White move (e.g. a1b1) with clk == 1
for line in (CERTS / 'direct_kf2_fide.cert').read_text().splitlines():
    fen, turn_s, rights_s, z_s, st_s, *moves = line.split()
    z_home = int(z_s); s_turn = bool(int(st_s))
    full_m = rem[(z_home, True, s_turn)] + moves
    b = c.Board()
    for u in full_m[:-1]: b.push_uci(u)
    p_prev = b.copy(stack=False)
    last_u = full_m[-1]
    b.push_uci(last_u)
    if b.halfmove_clock != 1 or last_u != 'a1b1':
        continue
    # Found one! Verify Black has a reversible knight move mB from qa (= b) and White can play b1a1
    qa = b.copy(stack=False)
    assert qa.turn == c.BLACK
    rev_pair = None
    for mB in qa.legal_moves:
        if qa.is_capture(mB) or qa.piece_type_at(mB.from_square) != c.KNIGHT: continue
        q1 = qa.copy(stack=False); q1.push(mB)
        mW = c.Move.from_uci('b1a1')
        if not q1.is_legal(mW): continue
        q2 = q1.copy(stack=False); q2.push(mW)
        mB_rev = c.Move(mB.to_square, mB.from_square)
        if not q2.is_legal(mB_rev): continue
        q3 = q2.copy(stack=False); q3.push(mB_rev)
        if full_key(q3) == full_key(p_prev):
            # Now find a simple 4-ply cycle starting from p_prev (White to move): [a1b1, mB, b1a1, mB_rev]!
            rev_pair = (mB.uci(), mB_rev.uci())
            break
    if rev_pair:
        mB_u, mB_rev_u = rev_pair
        print(f"Selected direct_kf2_fide entry: fen={fen}, rights={rights_s}, z_home={z_home}, last_move={last_u}")
        print(f"  p_prev FEN: {p_prev.fen()}")
        print(f"  qa     FEN: {qa.fen()}")
        print(f"  p_prev.castling_rights == qa.castling_rights: {p_prev.castling_rights == qa.castling_rights}")
        print(f"  Suffix S = [{mB_u}, b1a1, {mB_rev_u}] + 3 * [a1b1, {mB_u}, b1a1, {mB_rev_u}] (visits p_prev 4 times!)")
        S = [mB_u, 'b1a1', mB_rev_u] + 3 * ['a1b1', mB_u, 'b1a1', mB_rev_u]

        # 1. Simulate G_real suffix starting from qa (real_clock = 1, p_prev never occurred before qa because a had Ke1!)
        b_real = qa.copy(stack=False)
        b_real.halfmove_clock = 1
        real_reps = Counter([full_key(b_real)])
        for u in S:
            assert not b_real.is_game_over(claim_draw=False)
            b_real.push_uci(u)
            real_reps[full_key(b_real)] += 1
        print(f"  In G_real (P_real + S): max_rep={max(real_reps.values())}, p_prev count={real_reps[full_key(p_prev)]}, is_fivefold={b_real.is_fivefold_repetition()}, is_game_over={b_real.is_game_over(claim_draw=False)}, end_clk={b_real.halfmove_clock}")
        assert real_reps[full_key(p_prev)] == 4 and not b_real.is_fivefold_repetition() and not b_real.is_game_over(claim_draw=False)

        # 2. Simulate VERBATIM G_alt + S from chess.Board()!
        b_alt = c.Board()
        for u in full_m:
            assert not b_alt.is_game_over(claim_draw=False)
            b_alt.push_uci(u)
        hit_5fold_at = None
        for step_i, u in enumerate(S, 1):
            b_alt.push_uci(u)
            if b_alt.is_fivefold_repetition():
                hit_5fold_at = step_i
                break
        print(f"  In VERBATIM G_alt + S: HIT AUTOMATIC 5-FOLD REPETITION at suffix ply {hit_5fold_at}/{len(S)}! is_fivefold={b_alt.is_fivefold_repetition()}, is_game_over={b_alt.is_game_over(claim_draw=False)}, end_clk={b_alt.halfmove_clock}")
        assert hit_5fold_at is not None and b_alt.is_fivefold_repetition() and b_alt.is_game_over(claim_draw=False)

        # 3. Simulate LOOP-ERASED G_alt + loop_erase(S) from chess.Board()!
        # Erase cycles in S starting from qa (state index 0)
        states = [full_key(qa)]
        moves_erased = []
        tmp = qa.copy(stack=False)
        for u in S:
            tmp.push_uci(u)
            k = full_key(tmp)
            if k in states:
                idx = states.index(k)
                states = states[:idx+1]
                moves_erased = moves_erased[:idx]
            else:
                states.append(k)
                moves_erased.append(u)
        b_le = c.Board()
        le_reps = Counter([full_key(b_le)])
        for u in full_m + moves_erased:
            assert not b_le.is_game_over(claim_draw=False)
            b_le.push_uci(u)
            le_reps[full_key(b_le)] += 1
        print(f"  In LOOP-ERASED G_alt + loop_erase(S): suffix len {len(S)} -> {len(moves_erased)}, max_rep={max(le_reps.values())}, is_fivefold={b_le.is_fivefold_repetition()}, is_game_over={b_le.is_game_over(claim_draw=False)}, end_clk={b_le.halfmove_clock} <= {b_real.halfmove_clock}")
        assert not b_le.is_game_over(claim_draw=False) and b_le.halfmove_clock <= b_real.halfmove_clock
        assert full_key(b_le) == full_key(b_real)
        break
