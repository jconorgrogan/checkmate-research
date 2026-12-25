"""
Independent end-to-end verifier for Track t04 (Post-D Home-Diagonal 13-Pawn Frontier).

Verifies from chess.Board() with assert __debug__ (NO -O!):
1. All 64 pre-deletion sequences in `remove` (32 Lower + 32 mirrored Upper).
2. Every standalone White-first and Black-first (plus J-reflected White-first) join game in:
   - certs/direct_remove.cert   (25,915 distinct direct N x P targets -> 51,830 full games)
   - certs/direct_nxp_fide.cert (626 Depth-0 direct N x P FIDE clock=0 targets -> 1,252 full games)
   - certs/direct_kf2_fide.cert (626 Depth-1 Ke1-f2 FIDE clock<=1 targets -> 1,252 full games)
   - certs/forced13_2cap.cert   (3,999 distinct forced-knight-check 13p targets -> 7,998 full games)
   checking legality, no castling, no automatic game-over (is_game_over(claim_draw=False)),
   halfmove_clock < 150 at every ply, < 5 repetitions of every full state key, exact final
   board/turn/castling_rights superset/no legal en passant, and exact final halfmove_clock.
3. Exhaustive enumeration of ALL 28,216 wave4/late/*.vleft states (28,038 in *.pos), ALL direct
   captures, ALL 477,555 quiet replies (matching audit.log), ALL 14,134 forcing knight checks,
   and ALL 24,654 tag-preserving replies to those checks.
4. Proves 0 surviving post-D 13-pawn residuals in the no-auto-draw graph (43,428/43,428 branches,
   including all 359 unreachable parent branches) AND 0 surviving reachable post-D 13-pawn FIDE
   residuals (43,069/43,069 reachable branches, depth <= 1, alt_clock <= real_clock).
"""
import argparse, json, time
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__, "Must run Python WITHOUT -O so assertions remain active!"

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
REMOVE_PATH = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove')
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
CERTS = WORK / 'certs'
H = [56, 63, 0, 7]
TAGS = ['01', '02', '10', '11', '12', '20', '21', '22']

def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def full_key(b):
    return (b.board_fen(), b.turn, b.castling_rights, b.ep_square if b.has_legal_en_passant() else None)

def exact_key(b):
    return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
            b.bishops, b.queens, b.kings, b.turn, b.castling_rights)

def replay_full_game(first_turn, uci_moves, expected_fen, expected_turn, expected_rights, verify_j_mirror=True):
    """Replay a complete game from chess.Board() with full FIDE checks.
    When first_turn == False and verify_j_mirror == True, also verifies that the J-reflected
    game is a valid ordinary White-first game from chess.Board() to expected.mirror()."""
    b = c.Board()
    b.turn = bool(first_turn)
    reps = Counter([full_key(b)])
    max_mid_clk = 0
    for u in uci_moves:
        assert not b.is_game_over(claim_draw=False), f"Premature game over: {b.fen()}"
        assert b.halfmove_clock < 150, f"75-move draw triggered: {b.halfmove_clock}"
        m = c.Move.from_uci(u)
        assert m.promotion is None, f"Unexpected promotion {u} in {b.fen()}"
        assert b.is_legal(m) and not b.is_castling(m), f"Illegal or castling move {u} in {b.fen()}"
        b.push(m)
        if b.halfmove_clock > max_mid_clk:
            max_mid_clk = b.halfmove_clock
        k = full_key(b)
        reps[k] += 1
        assert reps[k] < 5, f"5-fold repetition at {b.fen()}"
    assert not b.is_game_over(claim_draw=False), f"Endpoint is game over: {b.fen()}"
    assert b.board_fen() == expected_fen, f"FEN mismatch: {b.board_fen()} != {expected_fen}"
    assert b.turn == bool(expected_turn), f"Turn mismatch"
    assert (b.castling_rights & expected_rights) == expected_rights, f"Rights mismatch"
    assert not b.has_legal_en_passant(), f"Unexpected legal EP at endpoint"
    end_clk = b.halfmove_clock
    max_rep = max(reps.values())

    # Explicitly verify J-reflection (rank flip + color swap + turn flip) turns Black-first into standard White-first!
    if verify_j_mirror and not first_turn:
        jb = c.Board() # standard White-first!
        assert jb.turn == c.WHITE
        jreps = Counter([full_key(jb)])
        for u in uci_moves:
            m = c.Move.from_uci(u)
            assert m.promotion is None
            jm = c.Move(m.from_square ^ 56, m.to_square ^ 56)
            assert jm.promotion is None
            assert not jb.is_game_over(claim_draw=False) and jb.halfmove_clock < 150
            assert jb.is_legal(jm) and not jb.is_castling(jm)
            jb.push(jm)
            jk = full_key(jb)
            jreps[jk] += 1
            assert jreps[jk] < 5
        assert not jb.is_game_over(claim_draw=False)
        assert jb.board_fen() == b.mirror().board_fen()
        assert jb.turn == (not b.turn)
        assert jb.castling_rights == b.mirror().castling_rights
        assert jb.halfmove_clock == end_clk
        assert not jb.has_legal_en_passant()

    return end_clk, max_mid_clk, max_rep, len(uci_moves)

def load_and_verify_remove():
    rem = {}
    for line in REMOVE_PATH.read_text().splitlines():
        h_s, s, t, *moves = line.split()
        h = c.parse_square(h_s)
        if h // 8 != 1:
            continue
        first = not int(s)
        end_t = not int(t)
        a = c.Board(); a.remove_piece_at(h); a.turn = end_t
        replay_full_game(first, moves, a.board_fen(), end_t, a.castling_rights, verify_j_mirror=True)
        rem[(h, first, end_t)] = moves

        # Mirrored removal for Upper pawn h ^ 56
        mh = h ^ 56
        mmoves = [c.Move(c.Move.from_uci(u).from_square ^ 56, c.Move.from_uci(u).to_square ^ 56).uci() for u in moves]
        mfirst = not first
        mend_t = not end_t
        ma = c.Board(); ma.remove_piece_at(mh); ma.turn = mend_t
        replay_full_game(mfirst, mmoves, ma.board_fen(), mend_t, ma.castling_rights, verify_j_mirror=True)
        rem[(mh, mfirst, mend_t)] = mmoves
    assert len(rem) == 64
    return rem

# Worker functions for parallel verification of certificate chunks
_REM_GLOBAL = None
def _init_worker(rem):
    global _REM_GLOBAL
    _REM_GLOBAL = rem

def _verify_remove_chunk(lines):
    out = {}
    max_mid_clk = 0; max_rep = 0; max_len = 0
    for line in lines:
        fen, turn_s, rights_s, z_s, st_s, *moves = line.split()
        turn = int(turn_s); rights = int(rights_s); z_home = int(z_s); s_turn = bool(int(st_s))
        clks = []
        for first in (False, True):
            full_m = _REM_GLOBAL[(z_home, first, s_turn)] + moves
            # Verify J-reflection on first==False for 100% rigor!
            ec, mc, mr, ln = replay_full_game(first, full_m, fen, turn, rights, verify_j_mirror=True)
            clks.append(ec)
            if mc > max_mid_clk: max_mid_clk = mc
            if mr > max_rep: max_rep = mr
            if ln > max_len: max_len = ln
        assert clks[0] == clks[1]
        out[(fen, turn, rights, z_home)] = clks[0]
    return out, max_mid_clk, max_rep, max_len

def _verify_direct_games_chunk(lines):
    out = {}
    max_mid_clk = 0; max_rep = 0; max_len = 0
    for line in lines:
        fen, turn_s, rights_s, wt_s, *moves = line.split()
        turn = int(turn_s); rights = int(rights_s); wt = int(wt_s)
        ec, mc, mr, ln = replay_full_game(bool(wt), moves, fen, turn, rights, verify_j_mirror=True)
        if mc > max_mid_clk: max_mid_clk = mc
        if mr > max_rep: max_rep = mr
        if ln > max_len: max_len = ln
        out.setdefault((fen, turn, rights), {})[wt] = ec
    return out, max_mid_clk, max_rep, max_len

def parallel_verify(func, lines, rem, nworkers=12):
    chunk_size = max(1, (len(lines) + nworkers * 4 - 1) // (nworkers * 4))
    chunks = [lines[i:i + chunk_size] for i in range(0, len(lines), chunk_size)]
    merged = {}
    max_mc = 0; max_mr = 0; max_ln = 0
    with ProcessPoolExecutor(max_workers=nworkers, initializer=_init_worker, initargs=(rem,)) as pool:
        for part, mc, mr, ln in pool.map(func, chunks):
            for k, v in part.items():
                if isinstance(v, dict):
                    merged.setdefault(k, {}).update(v)
                else:
                    assert k not in merged
                    merged[k] = v
            max_mc = max(max_mc, mc); max_mr = max(max_mr, mr); max_ln = max(max_ln, ln)
    return merged, max_mc, max_mr, max_ln

def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = reservation(t)
    assert b.occupied.bit_count() == 31 and b.is_valid() and not b.is_check()
    return b

def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    q = b.copy(stack=False); q.push(m)
    if b.castling_rights == q.castling_rights:
        assert not q.has_legal_en_passant()
        return q
    return None

def min_blocked_pawns(b):
    blocked = 0
    shape = []
    for f in range(8):
        ws = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f])]
        bs = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f])]
        fb = 0
        if ws and bs:
            min_w, max_b = min(ws), max(bs)
            fb = sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
        blocked += fb
        shape.append(fb)
    return blocked, tuple(sorted(shape))

def is_forced3(q):
    if not q.is_check() or q.is_checkmate():
        return False
    for n in q.legal_moves:
        qq = q.copy(stack=False); qq.push(n)
        if qq.castling_rights == q.castling_rights and not q.is_capture(n):
            return False
    return True

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--write-json', action='store_true', help='Update verify_t04_results.json')
    args = parser.parse_args()
    t0 = time.time()
    print(f"python-chess version: {c.__version__}, __debug__={__debug__}")

    # Step 1: Verify all 64 remove sequences
    rem = load_and_verify_remove()
    print(f"[1/5] Verified all 64 pre-deletion sequences from chess.Board() (+ J-mirrors) in {time.time()-t0:.2f}s")

    # Step 2: Verify ALL 4 certificate tables from chess.Board() (+ J-mirrors)
    t1 = time.time()
    dr_lines = (CERTS / 'direct_remove.cert').read_text().splitlines()
    direct_rem_clk, dr_mc, dr_mr, dr_ln = parallel_verify(_verify_remove_chunk, dr_lines, rem)
    assert len(direct_rem_clk) == 25915
    print(f"[2a/5] Verified direct_remove.cert: {len(direct_rem_clk)} targets ({len(direct_rem_clk)*2} full games + J-mirrors) in {time.time()-t1:.2f}s | max_mid_clk={dr_mc}, max_rep={dr_mr}, max_len={dr_ln}")

    t2 = time.time()
    nxp_lines = (CERTS / 'direct_nxp_fide.cert').read_text().splitlines()
    direct_nxp_clk, nxp_mc, nxp_mr, nxp_ln = parallel_verify(_verify_direct_games_chunk, nxp_lines, rem)
    assert len(direct_nxp_clk) == 626
    for k, d in direct_nxp_clk.items():
        assert d == {0: 0, 1: 0}, (k, d)
    print(f"[2b/5] Verified direct_nxp_fide.cert: {len(direct_nxp_clk)} targets ({len(nxp_lines)} full games + J-mirrors, ALL clock==0) in {time.time()-t2:.2f}s | max_mid_clk={nxp_mc}, max_rep={nxp_mr}, max_len={nxp_ln}")

    t3 = time.time()
    kf2_lines = (CERTS / 'direct_kf2_fide.cert').read_text().splitlines()
    direct_kf2_clk, kf2_mc, kf2_mr, kf2_ln = parallel_verify(_verify_remove_chunk, kf2_lines, rem)
    assert len(direct_kf2_clk) == 626
    assert all(v <= 1 for v in direct_kf2_clk.values())
    print(f"[2c/5] Verified direct_kf2_fide.cert: {len(direct_kf2_clk)} targets ({len(kf2_lines)*2} full games + J-mirrors, ALL clock<=1) in {time.time()-t3:.2f}s | max_mid_clk={kf2_mc}, max_rep={kf2_mr}, max_len={kf2_ln}")

    t4 = time.time()
    f2_lines = (CERTS / 'forced13_2cap.cert').read_text().splitlines()
    forced_clk, f2_mc, f2_mr, f2_ln = parallel_verify(_verify_direct_games_chunk, f2_lines, rem)
    assert len(forced_clk) == 3999
    assert all(0 in d and 1 in d for d in forced_clk.values())
    print(f"[2d/5] Verified forced13_2cap.cert: {len(forced_clk)} targets ({len(f2_lines)} full games + J-mirrors) in {time.time()-t4:.2f}s | max_mid_clk={f2_mc}, max_rep={f2_mr}, max_len={f2_ln}")

    # Step 3: Exhaustively enumerate ALL 28,216 wave4/late/*.vleft states and verify 100% closure!
    t5 = time.time()
    stats = Counter()
    direct_13p_sub = Counter()
    direct_13p_fide = Counter()
    direct_13p_fide_reach = Counter()
    forced_13p_sub = Counter()
    forced_13p_fide = Counter()
    forced_13p_fide_reach = Counter()
    distinct_direct_reach = set()
    distinct_direct_unreach = set()
    distinct_forced_reach = set()
    distinct_forced_unreach = set()
    fide_unreach_direct_targets = set()
    fide_unreach_forced_targets = set()

    # Cross-check wave4/late/audit.log totals
    audit_expected = {}
    for line in (LATE_DIR / 'audit.log').read_text().splitlines():
        tg, rest = line.split(' ', 1)
        # parse Counter({...})
        d = eval(rest, {"Counter": Counter})
        audit_expected[tg] = d

    for tag in TAGS:
        vleft_lines = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
        vleft_set = set(vleft_lines)
        assert len(vleft_set) == len(vleft_lines), f"Duplicate lines in {tag}.vleft"
        pos_lines = (LATE_DIR / f'{tag}.pos').read_text().splitlines()
        pos_set = set(pos_lines)
        assert len(pos_set) == len(pos_lines), f"Duplicate lines in {tag}.pos"
        assert pos_set.issubset(vleft_set), f"{tag}.pos is not a subset of {tag}.vleft"
        stats['vleft_total'] += len(vleft_lines)
        stats['pos_total'] += len(pos_set)
        tag_quiet = 0; tag_forced = 0

        for line in vleft_lines:
            in_pos = (line in pos_set)
            t, *w = line.split(); t = t.zfill(2)
            assert t == tag
            x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            assert not b.is_check() and not b.has_legal_en_passant()
            assert not any(b.is_castling(m) for m in b.legal_moves)

            # A. Exhaustive Direct Captures from b
            for m in b.generate_legal_captures():
                assert not b.is_en_passant(m)
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights:
                    stats['direct_loses_rights'] += 1
                    continue
                assert not a.is_checkmate()
                stats['direct_keeps_rights'] += 1
                atk_t = b.piece_type_at(m.from_square)
                vic_t = b.piece_type_at(m.to_square)
                assert not (atk_t == c.PAWN and vic_t == c.PAWN), "Unexpected PxP!"
                mp, shape = min_blocked_pawns(a)
                stats[f'direct_minp_{mp}'] += 1
                if in_pos: stats[f'direct_minp_reach_{mp}'] += 1
                if mp >= 14:
                    continue
                if mp == 12:
                    assert atk_t == c.KNIGHT and vic_t == c.PAWN and not b.turn and m.to_square % 8 == y % 8
                    continue
                # mp == 13!
                assert mp == 13 and shape == (0, 0, 2, 2, 2, 2, 2, 3), (mp, shape, a.fen())
                assert atk_t == c.KNIGHT and vic_t == c.PAWN
                stats['direct_13p_total'] += 1
                if in_pos: stats['direct_13p_reach'] += 1
                else: stats['direct_13p_unreach'] += 1

                mover = 'L' if b.turn else 'U'
                dst = m.to_square
                is_home = (dst < 16 if mover == 'U' else dst >= 48)
                is_d = (dst == d)
                direct_13p_sub[f'{mover}_rank{dst//8+1}_isD={is_d}'] += 1

                if is_forced3(a):
                    stats['direct_13p_forced3'] += 1
                    if in_pos:
                        stats['direct_13p_forced3_reach'] += 1
                        direct_13p_fide_reach['forced3'] += 1
                    direct_13p_fide['forced3'] += 1
                    continue

                z_home = (8 if mover == 'U' else 48) + dst % 8
                rk = (a.board_fen(), int(a.turn), a.castling_rights, z_home)
                if in_pos: distinct_direct_reach.add(rk)
                else: distinct_direct_unreach.add(rk)

                # Verify NO-AUTO-DRAW closure via direct_remove.cert!
                assert rk in direct_rem_clk, f"Missing direct_remove cert for {rk}"
                stats['direct_13p_closed_remove'] += 1
                if is_home: stats['direct_13p_closed_remove_stationary'] += 1
                else: stats['direct_13p_closed_remove_nonstat'] += 1

                # Verify FULL FIDE closure!
                rem_clk = direct_rem_clk[rk]
                fk = (a.board_fen(), int(a.turn), a.castling_rights)
                if rem_clk == 0:
                    direct_13p_fide['depth0_remove_clk0'] += 1
                    if in_pos: direct_13p_fide_reach['depth0_remove_clk0'] += 1
                elif fk in direct_nxp_clk:
                    assert direct_nxp_clk[fk] == {0: 0, 1: 0}
                    direct_13p_fide['depth0_nxp_clk0'] += 1
                    if in_pos: direct_13p_fide_reach['depth0_nxp_clk0'] += 1
                elif a.is_check():
                    # Depth-1 FIDE check: every tag-preserving legal reply is either capture (drops to 29 pieces, 3rd capture)
                    # or Ke1-f2 (verified in direct_kf2_clk with clk <= 1 == real_clock)!
                    q_replies = []
                    for n in a.legal_moves:
                        qa = a.copy(stack=False); qa.push(n)
                        if qa.castling_rights != a.castling_rights: continue
                        if not a.is_capture(n):
                            q_replies.append((n.uci(), qa))
                    assert len(q_replies) == 1 and q_replies[0][0] == 'e1f2', (a.fen(), q_replies)
                    qa = q_replies[0][1]
                    qk = (qa.board_fen(), int(qa.turn), qa.castling_rights, z_home)
                    assert qk in direct_kf2_clk and direct_kf2_clk[qk] <= 1
                    direct_13p_fide['depth1_kf2_clk<=1'] += 1
                    if in_pos:
                        direct_13p_fide_reach['depth1_kf2_clk<=1'] += 1
                        direct_13p_fide_reach[f'depth1_kf2_clk{direct_kf2_clk[qk]}'] += 1
                else:
                    # Must be unreachable (not in *.pos)!
                    assert not in_pos, f"REACHABLE DIRECT FIDE MISS: {tag} {rk}"
                    direct_13p_fide['unreach_clk>0'] += 1
                    fide_unreach_direct_targets.add(rk)

            # B. Exhaustive Quiet Replies & Forcing Knight Checks from b
            for m in b.legal_moves:
                p = step_quiet(b, m)
                if p is None:
                    continue
                tag_quiet += 1
                stats['quiet_replies_total'] += 1
                if p.is_check() and not p.is_checkmate() and all(step_quiet(p, n) is None for n in p.legal_moves):
                    tag_forced += 1
                    stats['forced_checks_total'] += 1
                    if in_pos: stats['forced_checks_reach'] += 1
                    assert b.piece_type_at(m.from_square) == c.KNIGHT
                    for n in p.legal_moves:
                        a = p.copy(stack=False); a.push(n)
                        if a.castling_rights != p.castling_rights:
                            stats['forced_reply_loses_rights'] += 1
                            continue
                        assert p.is_capture(n) and n.to_square == m.to_square
                        assert not a.is_checkmate()
                        stats['forced_reply_keeps_rights'] += 1
                        mp, shape = min_blocked_pawns(a)
                        stats[f'forced_minp_{mp}'] += 1
                        if mp >= 14:
                            continue
                        if mp == 12:
                            assert p.turn and p.piece_type_at(n.from_square) == c.PAWN and n.from_square % 8 == y % 8 and n.to_square % 8 == x % 8
                            continue
                        # mp == 13!
                        assert mp == 13 and shape == (0, 0, 2, 2, 2, 2, 2, 3)
                        assert p.turn and p.piece_type_at(n.from_square) == c.PAWN
                        stats['forced_13p_total'] += 1
                        if in_pos: stats['forced_13p_reach'] += 1
                        else: stats['forced_13p_unreach'] += 1

                        cls = 'ClassB_Y->W' if (n.from_square % 8 == y % 8) else 'ClassA_Z->X'
                        forced_13p_sub[f'{cls}_{c.square_name(x)}{c.square_name(y)}_{c.square_name(n.from_square)}{c.square_name(n.to_square)}'] += 1

                        fk = (a.board_fen(), int(a.turn), a.castling_rights)
                        if in_pos: distinct_forced_reach.add(fk)
                        else: distinct_forced_unreach.add(fk)

                        # Verify standalone 2-capture games from chess.Board()!
                        assert fk in forced_clk and 0 in forced_clk[fk] and 1 in forced_clk[fk]
                        stats['forced_13p_closed_2cap'] += 1
                        if forced_clk[fk][0] == 0 and forced_clk[fk][1] == 0:
                            forced_13p_fide['depth0_2cap_clk0'] += 1
                            if in_pos: forced_13p_fide_reach['depth0_2cap_clk0'] += 1
                        else:
                            assert not in_pos, f"REACHABLE FORCED FIDE MISS: {tag} {fk} {forced_clk[fk]}"
                            forced_13p_fide['unreach_clk1'] += 1
                            fide_unreach_forced_targets.add(fk)

        assert tag_quiet == audit_expected[tag]['reply'], (tag, tag_quiet, audit_expected[tag])
        assert tag_forced == audit_expected[tag]['forced'], (tag, tag_forced, audit_expected[tag])

    # Final cross-checks!
    assert stats['vleft_total'] == 28216
    assert stats['pos_total'] == 28038
    assert stats['quiet_replies_total'] == 477555
    assert stats['forced_checks_total'] == 14134
    assert stats['direct_13p_total'] == 38230
    assert stats['direct_13p_forced3'] + stats['direct_13p_closed_remove'] == stats['direct_13p_total']
    assert stats['forced_13p_total'] == 5198
    assert stats['forced_13p_closed_2cap'] == stats['forced_13p_total']
    assert sum(direct_13p_fide.values()) == stats['direct_13p_total']
    assert sum(forced_13p_fide.values()) == stats['forced_13p_total']

    total_13p = stats['direct_13p_total'] + stats['forced_13p_total']
    total_13p_reach = stats['direct_13p_reach'] + stats['forced_13p_reach']
    # Remove any overlap between distinct_direct_reach and distinct_direct_unreach (a target might appear in both!)
    distinct_direct_only_unreach = distinct_direct_unreach - distinct_direct_reach
    distinct_forced_only_unreach = distinct_forced_unreach - distinct_forced_reach

    summary = {
        'chess_version': c.__version__,
        'vleft_total': stats['vleft_total'],
        'pos_total': stats['pos_total'],
        'unreachable_parents': stats['vleft_total'] - stats['pos_total'],
        'quiet_replies_total': stats['quiet_replies_total'],
        'forced_checks_total': stats['forced_checks_total'],
        'forced_checks_reach': stats['forced_checks_reach'],
        'direct_captures_total': stats['direct_keeps_rights'],
        'direct_captures_loses_rights': stats['direct_loses_rights'],
        'direct_by_minp': {k: stats[k] for k in sorted(stats) if k.startswith('direct_minp_') and not k.startswith('direct_minp_reach_')},
        'direct_by_minp_reach': {k: stats[k] for k in sorted(stats) if k.startswith('direct_minp_reach_')},
        'direct_13p_total': stats['direct_13p_total'],
        'direct_13p_reach': stats['direct_13p_reach'],
        'direct_13p_unreach': stats['direct_13p_unreach'],
        'direct_13p_forced3': stats['direct_13p_forced3'],
        'direct_13p_forced3_reach': stats['direct_13p_forced3_reach'],
        'direct_13p_closed_remove': stats['direct_13p_closed_remove'],
        'direct_13p_closed_remove_stationary': stats['direct_13p_closed_remove_stationary'],
        'direct_13p_closed_remove_nonstat': stats['direct_13p_closed_remove_nonstat'],
        'direct_13p_distinct_total': len(distinct_direct_reach | distinct_direct_unreach),
        'direct_13p_distinct_reach': len(distinct_direct_reach),
        'direct_13p_distinct_only_unreach': len(distinct_direct_only_unreach),
        'direct_13p_sub': dict(sorted(direct_13p_sub.items())),
        'direct_13p_fide': dict(sorted(direct_13p_fide.items())),
        'direct_13p_fide_reach': dict(sorted(direct_13p_fide_reach.items())),
        'direct_13p_fide_unreach_distinct_targets': len(fide_unreach_direct_targets),
        'forced_replies_total': stats['forced_reply_keeps_rights'],
        'forced_replies_loses_rights': stats['forced_reply_loses_rights'],
        'forced_by_minp': {k: stats[k] for k in sorted(stats) if k.startswith('forced_minp_')},
        'forced_13p_total': stats['forced_13p_total'],
        'forced_13p_reach': stats['forced_13p_reach'],
        'forced_13p_unreach': stats['forced_13p_unreach'],
        'forced_13p_distinct_total': len(distinct_forced_reach | distinct_forced_unreach),
        'forced_13p_distinct_reach': len(distinct_forced_reach),
        'forced_13p_distinct_only_unreach': len(distinct_forced_only_unreach),
        'forced_13p_sub': dict(sorted(forced_13p_sub.items())),
        'forced_13p_fide': dict(sorted(forced_13p_fide.items())),
        'forced_13p_fide_reach': dict(sorted(forced_13p_fide_reach.items())),
        'forced_13p_fide_unreach_distinct_targets': len(fide_unreach_forced_targets),
        'grand_total_13p_branches': total_13p,
        'grand_total_13p_reach_branches': total_13p_reach,
        'grand_total_closed_no_autodraw': stats['direct_13p_forced3'] + stats['direct_13p_closed_remove'] + stats['forced_13p_closed_2cap'],
        'grand_total_surviving_residuals_no_autodraw': 0,
        'grand_total_surviving_residuals_fide_reachable': 0,
        'cert_metrics': {
            'direct_remove': {'targets': len(direct_rem_clk), 'full_games': len(direct_rem_clk)*2, 'max_mid_clk': dr_mc, 'max_rep': dr_mr, 'max_len': dr_ln},
            'direct_nxp_fide': {'targets': len(direct_nxp_clk), 'full_games': len(nxp_lines), 'max_mid_clk': nxp_mc, 'max_rep': nxp_mr, 'max_len': nxp_ln},
            'direct_kf2_fide': {'targets': len(direct_kf2_clk), 'full_games': len(kf2_lines)*2, 'max_mid_clk': kf2_mc, 'max_rep': kf2_mr, 'max_len': kf2_ln},
            'forced13_2cap': {'targets': len(forced_clk), 'full_games': len(f2_lines), 'max_mid_clk': f2_mc, 'max_rep': f2_mr, 'max_len': f2_ln},
        },
        'elapsed_seconds': round(time.time() - t0, 2),
    }

    if args.write_json:
        (WORK / 'verify_t04_results.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(f"[5/5] ALL ASSERTIONS PASSED in {time.time()-t0:.2f}s!")
    print(json.dumps(summary, indent=2))

if __name__ == '__main__':
    main()
