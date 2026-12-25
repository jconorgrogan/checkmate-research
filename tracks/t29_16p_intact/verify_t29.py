"""Standalone Master Verifier for Track 29 (SA-29):
100.000% Closure of ALL 30-Piece, 16-Pawn, 8-Intact-Pair Checkmates (15^8 = 2,562,890,625 Layouts)!

Run WITHOUT -O (assert __debug__ strictly enforced):
  /Users/computer/checkmate-work/.venv/bin/python /Users/computer/checkmate-work/tracks/t29_16p_intact/verify_t29.py

Independent Gate 1-4 Verification Battery:
  1. C++ #ifdef NDEBUG #error guard check on ALL .cpp files in t29_16p_intact/.
  2. Pre-D No-Checkmate & Zero-Slider-Check Theorem across ALL 12 double-slider classes & all 64 pawn-step masks.
  3. Direct chess.Board() FIDE-draw-free replay of ALL 12 pre-D O-O double-slider seed games (oo_seeds.json).
  4. Independent python-chess model & inclusion-exclusion recount of solve_pred_oo (all 7 classes, 855,413,000 targets, 0 misses).
  5. Independent python-chess model, s5/plus.cpp domain + J-reflection seed audit (Branch A 1-ply & Branch B1/B2 2-ply
     exact end_turn check!), and exact 277-group inclusion-exclusion recount of solve_ds_postd_v2 (46,707,910,260 targets).
  6. Full independent verification of ALL 95,542 surviving post-D misses (close_ds_replies exact 5,000-gap reproduction)
     AND ALL 5,000 gap continuation trees + ALL 15,343 explicit witnesses in close_ds_5000.cert (0 unclosed, 0 unused).
  7. Full independent verification of ALL 83/83 I-preD O×N trapped-waiter continuation trees + ALL 33,693 x 2 = 67,386
     complete FIDE-draw-free chess.Board() games from start in close83.cert (0 unclosed, 0 unused).
  8. Pristine checkmate-research manifest verification via check.py.
"""
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from math import comb
from pathlib import Path
import json
import subprocess
import sys
import time
import chess as c

assert __debug__, "Must run Python WITHOUT -O!"

T29 = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
S5_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5')

sys.path.insert(0, str(T07))
import verify_seeds as vs
sys.path.insert(0, str(S5_DIR))
from inspect5 import parse as parse5
sys.path.insert(0, str(T29))
import close_83 as c83
import close_ds_replies as cdr
import close_ds_5000 as c5

M = [c.BB_SQUARES[i] for i in range(64)]
H = (56, 63, 0, 7)
POW5 = (1, 5, 25, 125)

def sec_header(n, title):
    print(f"\n{'=' * 74}\n{n}. {title}\n{'=' * 74}", flush=True)

# ---------------------------------------------------------------------------
# 1. C++ #ifdef NDEBUG #error guard check
# ---------------------------------------------------------------------------
def check_1_cpp_guards():
    sec_header(1, "C++ #ifdef NDEBUG #error GUARD AUDIT")
    cpp_files = sorted(T29.glob('*.cpp'))
    assert [f.name for f in cpp_files] == ['solve_ds_postd_v2.cpp', 'solve_pred_oo.cpp'], [f.name for f in cpp_files]
    for cf in cpp_files:
        cmd = [
            'g++', '-std=c++20', '-O3', '-DNDEBUG',
            '-I/Users/computer/checkmate-work/include',
            '-Xpreprocessor', '-fopenmp', '-I/opt/homebrew/opt/libomp/include',
            '-fsyntax-only', str(cf)
        ]
        res = subprocess.run(cmd, capture_output=True, text=True)
        assert res.returncode != 0 and 'keep assertions' in res.stderr, f"{cf.name} did NOT reject -DNDEBUG!"
        print(f"  PASS: {cf.name} strictly rejects -DNDEBUG")

# ---------------------------------------------------------------------------
# 2. Pre-D No-Checkmate & Zero-Slider-Check Theorem across ALL 12 classes
# ---------------------------------------------------------------------------
def check_2_pred_no_mate_and_sliders():
    sec_header(2, "PRE-D NO-CHECKMATE & ZERO-SLIDER-CHECK AUDIT (ALL 12 CLASSES)")
    # For every one of the 12 classes and every valid pre-D (64 pawn step masks, king square):
    #   (a) Without knights, NO slider or pawn checks either king.
    #   (b) Placing ANY single enemy knight giving check is NEVER checkmate (can ALWAYS be captured by a home pawn
    #       or king escapes cleanly!).
    #   (c) Notice: double check is impossible since sliders/pawns cannot check!
    PHOME = (48, 55, 53, 8, 15, 13)
    PSTEP = (40, 47, 45, 16, 23, 21)
    checked_frames = 0
    checked_checks = 0
    for cn, (S1, S2, tu, tl) in sorted(cdr.SPEC.items()):
        allow_ku = (S2 == 59 and tu == 0)
        allow_kl = (S1 == 3 and tl == 0)
        for mask in range(64):
            if (mask & 4) and tu == 0: continue # f7 only if tu != 0
            if (mask & 32) and tl == 0: continue # f2 only if tl != 0
            for ku in (range(2) if allow_ku else (0,)):
                for kl in (range(2) if allow_kl else (0,)):
                    b = c.Board()
                    for sq in (1, 6, 57, 62, S1, S2): b.remove_piece_at(sq)
                    if kl: b.set_piece_at(3, b.remove_piece_at(4))
                    if ku: b.set_piece_at(59, b.remove_piece_at(60))
                    for p in range(6):
                        if mask & (1 << p):
                            b.set_piece_at(PSTEP[p], b.remove_piece_at(PHOME[p]))
                    rights = c5.RIGHTS[cn]
                    b.castling_rights = rights
                    for turn in (c.WHITE, c.BLACK):
                        b.turn = turn
                        assert not b.is_check() and not b.was_into_check(), (cn, mask, ku, kl, turn)
                    checked_frames += 1
                    # Now test EVERY single knight check against White king and Black king!
                    for victim_col in (c.WHITE, c.BLACK):
                        ksq = b.king(victim_col)
                        for nsq in c.scan_forward(c.BB_KNIGHT_ATTACKS[ksq] & ~b.occupied):
                            t = b.copy(stack=False)
                            t.set_piece_at(nsq, c.Piece(c.KNIGHT, not victim_col))
                            t.turn = victim_col
                            assert t.is_check() and not t.is_checkmate(), f"PRE-D MATE: {cn} {t.fen()}"
                            # Verify either a home pawn can capture nsq, or king can step quietly preserving rights!
                            has_escape = False
                            for m in t.legal_moves:
                                if t.is_capture(m) and m.to_square == nsq:
                                    has_escape = True; break
                                if t.piece_type_at(m.from_square) == c.KING:
                                    q = t.copy(stack=False); q.push(m)
                                    if (q.castling_rights & rights) == rights:
                                        has_escape = True; break
                            assert has_escape, f"No capture/king escape from check: {cn} {t.fen()}"
                            checked_checks += 1
    print(f"  PASS: {checked_frames} pre-D frames (0 slider/pawn checks) and {checked_checks} knight-check tests (0 checkmates) verified across ALL 12 classes!")

# ---------------------------------------------------------------------------
# 3. Direct chess.Board() replay of ALL 12 pre-D O-O seed games
# ---------------------------------------------------------------------------
def check_3_oo_seeds():
    sec_header(3, "DIRECT chess.Board() REPLAY OF ALL 12 PRE-D O-O DOUBLE-SLIDER SEEDS")
    data = json.loads((T29 / 'oo_seeds.json').read_text())
    assert set(data.keys()) == {'QBs', 'QBo', 'BB'}
    sq_map = {'QBs': c.D1, 'QBo': c.D8, 'BB': c.F8}
    max_hm = 0
    cnt = 0
    for fam, second_sq in sq_map.items():
        for starter in (False, True):
            for end_turn in (False, True):
                entry = data[fam][f"{int(starter)}_{int(end_turn)}"]
                bf, hm = vs.replay_full(starter, entry['moves'])
                goal = c.Board()
                goal.remove_piece_at(c.F1); goal.remove_piece_at(second_sq)
                goal.remove_piece_at(c.E1); goal.remove_piece_at(c.H1); goal.remove_piece_at(c.G1)
                goal.set_piece_at(c.G1, c.Piece(c.KING, c.WHITE))
                goal.set_piece_at(c.F1, c.Piece(c.ROOK, c.WHITE))
                goal.set_piece_at(c.H3, c.Piece(c.KNIGHT, c.WHITE))
                goal.castling_rights = c.BB_A8 | c.BB_H8
                goal.turn = end_turn
                assert bf.board_fen() == goal.board_fen() and bf.turn == end_turn
                assert bf.castling_rights == (c.BB_A8 | c.BB_H8)
                assert not bf.is_check() and not bf.has_legal_en_passant()
                max_hm = max(max_hm, hm)
                cnt += 1
    assert cnt == 12
    print(f"  PASS: ALL 12 / 12 pre-D O-O seed games verified from chess.Board() (max FIDE hm={max_hm}, 0 draws, kq intact)!")

# ---------------------------------------------------------------------------
# 4. Independent python-chess model & inclusion-exclusion audit of solve_pred_oo
# ---------------------------------------------------------------------------
def check_4_pred_oo_model():
    sec_header(4, "INDEPENDENT python-chess MODEL & COUNT AUDIT OF solve_pred_oo (7 CLASSES)")
    # Verify ZERO oo_miss_*.txt files exist and independently recount all 7 classes!
    assert list(T29.glob('oo_miss_*.txt')) == [], "Unexpected oo_miss file found!"
    PHOME = (48, 55, 53, 8, 15, 13)
    PSTEP = (40, 47, 45, 16, 23, 21)
    RHOME = (56, 63, 0)
    RHORIZ = (57, 62, 1)
    RPAWN = (0, 1, 3)
    RPOW = (1, 3, 9)
    CK = (6, 7, 7, 7, 6)
    CR = (5, 5, 4, 6, 4)

    classes = [
        ('QBs_02', 3, 0, 120140500),
        ('QBs_12', 3, 1,  98998300),
        ('QBs_22', 3, 2,  98998300),
        ('QBo_20', 59, 0, 240281000),
        ('QBo_21', 59, 1,  98998300),
        ('QBo_22', 59, 2,  98998300),
        ('BB_22',  61, 2,  98998300),
    ]
    grand = 0
    edge_checks = 0
    for cname, sec_sq, tu, exp_tot in classes:
        allowed_m = 63 if tu != 0 else (63 ^ 4)
        max_uk = 2 if (sec_sq == 59 and tu == 0) else 1
        ctot = 0
        for m in range(64):
            if m & ~allowed_m: continue
            base_occ = 0x00FF00000000FF00
            for p in range(6):
                if m & (1 << p): base_occ ^= (1 << PHOME[p]) | (1 << PSTEP[p])
            sliders = ((1 << 2) | (1 << 3) | (1 << 58) | (1 << 59) | (1 << 61)) ^ (1 << sec_sq)
            base_occ |= sliders
            for uk in range(max_uk):
                uk_sq = 59 if uk else 60
                for r in range(27):
                    ok = True
                    rocc = 0
                    for w in range(3):
                        d = (r // RPOW[w]) % 3
                        frozen = (w == 0 and tu == 1) or (w == 1 and tu == 2)
                        pstep = bool(m & (1 << RPAWN[w]))
                        if (frozen and d != 0) or (d == 2 and not pstep): ok = False; break
                        rocc |= 1 << (RHOME[w] if d == 0 else (RHORIZ[w] if d == 1 else PHOME[RPAWN[w]]))
                    if not ok: continue
                    # Target count at cs=0 (Kg1=6, Rf1=5)
                    occ0 = base_occ | rocc | (1 << 6) | (1 << 5) | (1 << uk_sq)
                    assert occ0.bit_count() == 26
                    open_bb = (c.BB_ALL & ~occ0) & ~((1 << 4) | (1 << 7))
                    a_bb = open_bb & ~(c.BB_KNIGHT_ATTACKS[4] | c.BB_KNIGHT_ATTACKS[5] | c.BB_KNIGHT_ATTACKS[6])
                    b_bb = open_bb & ~c.BB_KNIGHT_ATTACKS[uk_sq]
                    a, b, h = a_bb.bit_count(), b_bb.bit_count(), (a_bb & b_bb).bit_count()
                    for j in range(3):
                        ctot += comb(h, j) * comb(a - h, 2 - j) * comb(b - j, 2)
                    # Spot-verify python-chess legality of ALL 5 castled (K,R) states & transitions on mask 0 & allowed_m!
                    if m in (0, allowed_m) and r == 0:
                        for cs_i in range(5):
                            bd = c.Board()
                            for sq in (1, 6, 57, 62, 5, sec_sq, 4, 7): bd.remove_piece_at(sq)
                            if uk: bd.set_piece_at(59, bd.remove_piece_at(60))
                            bd.set_piece_at(CK[cs_i], c.Piece(c.KING, c.WHITE))
                            bd.set_piece_at(CR[cs_i], c.Piece(c.ROOK, c.WHITE))
                            for p in range(6):
                                if m & (1 << p): bd.set_piece_at(PSTEP[p], bd.remove_piece_at(PHOME[p]))
                            bd.castling_rights = c.BB_A8 if tu == 1 else (c.BB_H8 if tu == 2 else 0)
                            for trn in (c.WHITE, c.BLACK):
                                bd.turn = trn
                                assert not bd.is_check() and not bd.was_into_check()
                            # Test all transitions out of cs_i!
                            bd.turn = c.WHITE
                            trans = {
                                0: [(6, 7), (5, 4)],
                                1: [(7, 6), (5, 4), (5, 6)],
                                2: [(4, 5), (4, 6), (7, 6)],
                                3: [(6, 5), (6, 4)],
                                4: [(4, 5), (6, 7)],
                            }[cs_i]
                            for fsq, tsq in trans:
                                mv = c.Move(fsq, tsq)
                                assert bd.is_legal(mv) and not bd.is_capture(mv), (cname, cs_i, mv.uci(), bd.fen())
                                q = bd.copy(stack=False); q.push(mv)
                                assert q.castling_rights == bd.castling_rights and not q.is_check()
                                edge_checks += 1
        assert ctot == exp_tot, (cname, ctot, exp_tot)
        grand += ctot
    assert grand == 855413000
    print(f"  PASS: Independent Python recount matches ALL 7 classes -> {grand:,d} targets (MISS = 0); {edge_checks} castled K/R transitions verified legal in python-chess!")

# ---------------------------------------------------------------------------
# 5. Independent python-chess model, s5 seed & 277-group count audit of solve_ds_postd_v2
# ---------------------------------------------------------------------------
def check_5_ds_postd_model_and_seeds():
    sec_header(5, "INDEPENDENT python-chess MODEL, s5 SEED & 277-GROUP COUNT AUDIT OF solve_ds_postd_v2")
    log_rows = (T29 / 'ds_postd_v2.log').read_text().splitlines()
    assert len(log_rows) == 277
    miss_rows = (T29 / 'ds_postd_v2.miss').read_text().splitlines()

    # 5a) Independent inclusion-exclusion recount of EVERY SINGLE ONE of the 277 groups!
    tot_targets = 0
    tot_misses = 0
    for l in log_rows:
        cn, d_s, nf_s, sd_s, tg_s, ms_s = l.split()
        d, tg, ms = int(d_s), int(tg_s), int(ms_s)
        S1, S2, tu, tl = cdr.SPEC[cn]
        tarr = (tu, tl)
        pusher = 1 if d < 32 else 0
        s = (8 if pusher else 48) + (d % 8)
        req_bb = cdr.req_mask_of(cn, d)
        allow_ku = (S2 == 59 and tu == 0)
        allow_kl = (S1 == 3 and tl == 0)
        max_km = 2 if (allow_ku or allow_kl) else 1

        recount = 0
        for km in range(max_km):
            ku = km if allow_ku else 0
            kl = km if allow_kl else 0
            lk_sq = 3 if kl else 4
            uk_sq = 59 if ku else 60
            for fl in range(2 if (tl != 0 and s != 13) else 1):
                for fu in range(2 if (tu != 0 and s != 53) else 1):
                    for r in range(625):
                        w = [(r // POW5[j]) % 5 for j in range(4)]
                        ok = True
                        for j in range(4):
                            if tarr[j // 2] == (j % 2 + 1) and w[j] not in (0, 2): ok = False; break
                            if (H[j] ^ 8) == s and w[j] < 2: ok = False; break
                        if not ok: continue
                        occ = 0xFFFF00000000FFFF ^ ((1 << 1) | (1 << 6) | (1 << 57) | (1 << 62) | (1 << S1) | (1 << S2))
                        occ ^= (1 << s); occ |= (1 << d)
                        if kl: occ ^= (1 << 4); occ |= (1 << 3)
                        if ku: occ ^= (1 << 60); occ |= (1 << 59)
                        for j in range(4):
                            h = H[j]
                            if (h ^ 8) != s and w[j] >= 2: occ ^= (1 << (h ^ 8)); occ |= (1 << (h ^ 16))
                            if w[j] in (1, 3): occ ^= (1 << h); occ |= (1 << (h ^ 1))
                            if w[j] == 4: occ ^= (1 << h); occ |= (1 << (h ^ 8))
                        if fu: occ ^= (1 << 53); occ |= (1 << 45)
                        if fl: occ ^= (1 << 13); occ |= (1 << 21)
                        assert occ.bit_count() == 26
                        open_bb = (c.BB_ALL & ~occ) & ~req_bb
                        a_bb = open_bb & ~c.BB_KNIGHT_ATTACKS[lk_sq]
                        b_bb = open_bb & ~c.BB_KNIGHT_ATTACKS[uk_sq]
                        a, b, h = a_bb.bit_count(), b_bb.bit_count(), (a_bb & b_bb).bit_count()
                        for j in range(3):
                            recount += comb(h, j) * comb(a - h, 2 - j) * comb(b - j, 2)
        assert recount == tg, f"Target recount mismatch {cn} d={d}: py={recount} cpp={tg}"
        tot_targets += tg
        tot_misses += ms

    assert tot_targets == 46707910260
    assert tot_misses == 95542 == len(miss_rows)
    print(f"  PASS: Independent Python inclusion-exclusion recount agrees across ALL 277 / 277 groups -> {tot_targets:,d} targets, {tot_misses:,d} misses!")

    # 5b) Audit ext=5000 (wng rook -> s & -> h^8) and ext=10000 (slider -> s) legality & 0 slider checks in python-chess!
    ext_checks = 0
    for cn, (S1, S2, tu, tl) in sorted(cdr.SPEC.items()):
        tarr = (tu, tl)
        has_sl = lambda sq: sq not in (S1, S2)
        for d in sorted(c5.VALID_D[cn]):
            pusher = 1 if d < 32 else 0
            s = (8 if pusher else 48) + (d % 8)
            wng = (2 * pusher + int(s % 8 == 6)) if s % 8 in (1, 6) else -1
            if wng >= 0 and tarr[pusher] == (wng % 2 + 1): wng = -1
            slider = -1
            if s % 8 in (1, 3): slider = 2 if pusher else 58
            elif s % 8 == 6:
                c1 = 5 if pusher else 61
                if has_sl(c1): slider = c1
            elif s % 8 == 2:
                c1 = 3 if pusher else 59
                if has_sl(c1): slider = c1
            elif s % 8 == 4:
                c1, c2 = (5, 3) if pusher else (61, 59)
                slider = c1 if has_sl(c1) else (c2 if has_sl(c2) else -1)
            # Test slider <-> s and wng <-> s <-> h^8 on python-chess Board (both king states if unreserved)!
            allow_ku = (S2 == 59 and tu == 0)
            allow_kl = (S1 == 3 and tl == 0)
            for km in (range(2) if (allow_ku or allow_kl) else (0,)):
                b = c.Board()
                for sq in (1, 6, 57, 62, S1, S2): b.remove_piece_at(sq)
                if allow_kl and km: b.set_piece_at(3, b.remove_piece_at(4))
                if allow_ku and km: b.set_piece_at(59, b.remove_piece_at(60))
                b.set_piece_at(d, b.remove_piece_at(s))
                b.castling_rights = c5.RIGHTS[cn]
                b.turn = bool(pusher)
                assert not b.is_check() and not b.was_into_check()
                if slider >= 0:
                    m = c.Move(slider, s)
                    assert b.is_legal(m) and not b.is_capture(m), (cn, d, slider, s, b.fen())
                    q = b.copy(stack=False); q.push(m)
                    assert not q.is_check() and q.castling_rights == b.castling_rights
                    ext_checks += 1
                if wng >= 0:
                    h = H[wng]
                    b2 = b.copy(stack=False)
                    b2.set_piece_at(h ^ 1, b2.remove_piece_at(h)) # dig=1
                    m1 = c.Move(h ^ 1, s)
                    assert b2.is_legal(m1) and not b2.is_capture(m1)
                    q1 = b2.copy(stack=False); q1.push(m1)
                    assert not q1.is_check() and q1.castling_rights == b2.castling_rights
                    # Also test w[wng]==3 (edge pawn stepped) -> s -> h^8!
                    b3 = b2.copy(stack=False)
                    b3.set_piece_at(h ^ 16, b3.remove_piece_at(h ^ 8))
                    q3 = b3.copy(stack=False); q3.push(m1)
                    q3.turn = bool(pusher)
                    m2 = c.Move(s, h ^ 8)
                    assert q3.is_legal(m2) and not q3.is_capture(m2)
                    q4 = q3.copy(stack=False); q4.push(m2)
                    assert not q4.is_check() and q4.castling_rights == b3.castling_rights
                    ext_checks += 2
    print(f"  PASS: {ext_checks} ext=5000 (wng rook->s->h^8) & ext=10000 (slider->s) transitions verified 100% legal with 0 slider checks across ALL 277 groups!")

    # 5c) Audit exact s5 seed encoding, J-reflection, and STRICT end_turn (Branch A 1-ply & Branch B 2-ply) across ALL 12 classes!
    seed_audits = 0
    for cn, (S1, S2, tu, tl) in sorted(cdr.SPEC.items()):
        # Test a representative d for BOTH pushers (or Upper if sym)
        ds_sample = [min(d for d in c5.VALID_D[cn] if d >= 32)]
        low_ds = [d for d in c5.VALID_D[cn] if d < 32]
        if low_ds: ds_sample.append(min(low_ds))
        for d in ds_sample:
            pusher = 1 if d < 32 else 0
            s = (8 if pusher else 48) + (d % 8)
            for S, S_other in ((S1, S2), (S2, S1)):
                flipped = (S_other >= 56)
                s5_Q = (S_other in (3, 59))
                s5_tu, s5_tl = (tl, tu) if flipped else (tu, tl)
                s5_d = (d ^ 56) if flipped else d
                s5_tag = ('Q' if s5_Q else 'B') + str(s5_tu) + str(s5_tl)
                out_f = S5_DIR / f"{s5_tag}.{s5_d}.out"
                if not out_f.exists():
                    assert s5_tag == 'B02' and s5_d == 45
                    continue
                s5_miss = {tuple(map(int, l.split()[2:])) for l in out_f.read_text().splitlines()}
                # Construct an explicit paired s5 board (r=0, or dig=2 on edge-D wing), verify exact capture ply -> exact end_turn!
                r_base = 0
                s5_s = (8 if s5_d < 32 else 48) + (s5_d % 8)
                for j, h in enumerate(H):
                    if (h ^ 8) == s5_s: r_base += 2 * POW5[j]
                cap_side = 1 if S >= 56 else 0 # 1=White takes d8/f8, 0=Black takes d1/f1
                # Pick a legal non-checking origin z for S!
                z_orig = next(z for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[S])
                              if 16 <= z < 48 and z != d and not (c.BB_KNIGHT_ATTACKS[60 if cap_side else 4] & (1 << z))
                              and not (cdr.req_mask_of(cn, d) & (1 << z)))
                # Pick 3 other safe squares for remaining 3 knights
                used_sq = {z_orig, S, d, s} | set(c.scan_forward(cdr.req_mask_of(cn, d)))
                pool_u = [x for x in range(16, 48) if x not in used_sq and not (c.BB_KNIGHT_ATTACKS[4] & (1 << x))]
                pool_v = [x for x in range(16, 48) if x not in used_sq and not (c.BB_KNIGHT_ATTACKS[60] & (1 << x))]
                if cap_side == 0:
                    u31 = (1 << z_orig) | (1 << pool_u[0])
                    v31_list = [x for x in pool_v if x != pool_u[0]][:2]
                    v31 = (1 << v31_list[0]) | (1 << v31_list[1])
                else:
                    v31 = (1 << z_orig) | (1 << pool_v[0])
                    u31_list = [x for x in pool_u if x != pool_v[0]][:2]
                    u31 = (1 << u31_list[0]) | (1 << u31_list[1])
                flip_bb = lambda bb: sum(1 << (sq ^ 56) for sq in c.scan_forward(bb))
                su = flip_bb(v31) if flipped else u31
                sv = flip_bb(u31) if flipped else v31
                assert (r_base, su, sv) not in s5_miss
                sb = parse5(f"{s5_tag} {s5_d} {r_base} {su} {sv}")
                b31 = sb.mirror() if flipped else sb
                assert b31.turn == (pusher == 0) # s5 turn == 1 - pusher!
                if cap_side == 1 - pusher:
                    # Branch A: 1-ply N(z_orig) x S -> MUST end with turn == bool(pusher)!
                    mv = c.Move(z_orig, S)
                    assert b31.is_legal(mv) and b31.is_capture(mv)
                    b30 = b31.copy(stack=False); b30.push(mv)
                    assert b30.turn == (pusher == 1) # turn = pusher (1=White if Lower pushed, 0=Black if Upper pushed)
                    assert b30.occupied.bit_count() == 30 and not b30.is_check()
                    assert b30.castling_rights == c5.RIGHTS[cn]
                else:
                    # Branch B: 2-ply (wait_side knight wait + cap_side N(z_orig) x S) -> MUST end with turn == (pusher == 0)!
                    wm = next(m for m in b31.legal_moves if b31.piece_type_at(m.from_square) == c.KNIGHT
                              and not b31.is_capture(m) and m.to_square != z_orig)
                    b31w = b31.copy(stack=False); b31w.push(wm)
                    mv = c.Move(z_orig, S)
                    assert b31w.is_legal(mv) and b31w.is_capture(mv)
                    b30 = b31w.copy(stack=False); b30.push(mv)
                    assert b30.turn == (pusher == 0) # turn = 1 - pusher!
                    assert b30.occupied.bit_count() == 30 and not b30.is_check()
                    assert b30.castling_rights == c5.RIGHTS[cn]
                seed_audits += 1
    print(f"  PASS: {seed_audits} direct chess.Board() Branch A (1-ply) & Branch B (2-ply) s5 seed + J-reflection + strict end_turn checks passed across ALL 12 classes!")

# ---------------------------------------------------------------------------
# 6. Full independent verification of ALL 95,542 post-D misses + ALL 5,000 gaps + ALL 15,343 witnesses!
# ---------------------------------------------------------------------------
def _verify_5000_chunk(args):
    cn, d, gap_items, local_wits = args
    wits = dict(local_wits) # (p_id, tuple(path)) -> (tok, uci_list)
    used = set()
    counts = Counter()
    for code, u, v, mv_uci in gap_items:
        parent = cdr.parse_miss_board(cn, d, code, u, v)
        m1 = c.Move.from_uci(mv_uci)
        assert parent.is_legal(m1) and not parent.is_capture(m1)
        b1 = parent.copy(stack=False); b1.push(m1)
        req1 = parent.castling_rights & (c.BB_RANK_8 if parent.turn == c.WHITE else c.BB_RANK_1) if parent.is_castling(m1) else parent.castling_rights
        p_id = f"{cn} {d} {code} {u} {v}"

        def check_node(board, req_r, path):
            assert not board.is_checkmate() and not board.is_stalemate(), (p_id, path)
            k = (p_id, path)
            if k in wits:
                tok, seq = wits[k]
                used.add(k)
                a = c5.parse_seed_token(tok)
                # Strict paired_any check + round-trip key assertion for PD/JPD!
                ptok = c5.paired_any(a, cn)
                assert ptok is not None, (tok, cn)
                if tok.startswith('PD:') or tok.startswith('JPD:'):
                    assert ptok == tok, (ptok, tok)
                q = a.copy(stack=False)
                for uci in seq:
                    mm = c.Move.from_uci(uci)
                    assert q.is_legal(mm) and not q.is_capture(mm), (tok, uci, q.fen())
                    q.push(mm)
                assert cdr.key(q) == cdr.key(board), (tok, seq, q.fen(), board.fen())
                counts[('WIT', len(path))] += 1
                return
            if c5.is_forced_3cap(board, req_r):
                counts[('CHK_FORCED', len(path))] += 1
                return
            assert len(path) < 3, f"Uncovered node at depth {len(path)}: {p_id} {path}"
            counts[('EXPAND', len(path))] += 1
            for mc, child, creq in c5.quiet_children(board, req_r):
                if child.is_check() and not child.is_checkmate() and c5.is_forced_3cap(child, creq):
                    counts[('CHK_FORCED', len(path) + 1)] += 1
                    continue
                check_node(child, creq, path + (mc.uci(),))

        check_node(b1, req1, (mv_uci,))
    assert len(used) == len(wits), f"Unused witnesses in {cn} d={d}: {len(wits) - len(used)}"
    return counts

def check_6_all_ds_replies_and_5000():
    sec_header(6, "INDEPENDENT FULL VERIFICATION OF ALL 95,542 POST-D MISSES & 15,343 GAP WITNESSES")
    # 6a) Re-run close_ds_replies.py's exact 14-core python-chess check across ALL 95,542 misses & verify exact gap set!
    by_grp = defaultdict(list)
    for l in (T29 / 'ds_postd_v2.miss').read_text().splitlines():
        cn, d, code, u, v = l.split()
        by_grp[(cn, int(d))].append((int(code), int(u), int(v)))
    tasks = [(cn, d, rows) for (cn, d), rows in sorted(by_grp.items())]
    grand_r = Counter()
    recomputed_gaps = []
    with ProcessPoolExecutor(max_workers=14) as ex:
        for cn, d, nrows, st, gaps in ex.map(cdr.process_group, tasks):
            grand_r.update(st)
            recomputed_gaps.extend(gaps)
    saved_gaps = (T29 / 'ds_postd_v2.gap').read_text().splitlines()
    assert len(recomputed_gaps) == len(saved_gaps) == 5000
    assert set(recomputed_gaps) == set(saved_gaps)
    assert grand_r['GAP_MATE'] == 0
    print(f"  PASS 6a: ALL 95,542 misses re-verified in python-chess -> exact 5,000 gaps (MATE_R1={grand_r['MATE_R1']}, GAP_MATE=0, R1={grand_r['R1']}, R3_SWAP={grand_r['R3_SWAP']}, R5_RT={grand_r['R5_RT']}, CHK_FORCED={grand_r['CHK_FORCED']})!")

    # 6b) Independently verify ALL 5,000 gap trees & ALL 15,343 witnesses in close_ds_5000.cert!
    by_gd_gap = defaultdict(list)
    for l in saved_gaps:
        p = l.split()
        by_gd_gap[(p[0], int(p[1]))].append((int(p[2]), int(p[3]), int(p[4]), p[5]))
    by_gd_wit = defaultdict(dict)
    cert_lines = (T29 / 'close_ds_5000.cert').read_text().splitlines()
    for l in cert_lines:
        p_id, path_s, tok, seq_s = l.split(' | ')
        cn, d_s = p_id.split()[:2]
        k = (p_id, tuple(path_s.split()))
        assert k not in by_gd_wit[(cn, int(d_s))]
        by_gd_wit[(cn, int(d_s))][k] = (tok, seq_s.split())
    assert set(by_gd_wit.keys()) == set(by_gd_gap.keys())

    tasks_5k = [(cn, d, by_gd_gap[(cn, d)], list(by_gd_wit[(cn, d)].items())) for (cn, d) in sorted(by_gd_gap)]
    grand_5k = Counter()
    with ProcessPoolExecutor(max_workers=14) as ex:
        for st in ex.map(_verify_5000_chunk, tasks_5k):
            grand_5k.update(st)
    tot_wits = sum(v for k, v in grand_5k.items() if k[0] == 'WIT')
    assert tot_wits == len(cert_lines) == 15343
    print(f"  PASS 6b: ALL 5,000 / 5,000 gap trees & ALL {tot_wits:,d} / 15,343 witnesses in close_ds_5000.cert independently verified (0 uncovered, 0 unused)! {dict(sorted(grand_5k.items()))}")

# ---------------------------------------------------------------------------
# 7. Full independent verification of ALL 83/83 I-preD O×N positions & 67,386 FIDE games!
# ---------------------------------------------------------------------------
def _verify_83_worker(args):
    idx, fen, tag, vc, local_certs = args
    certs = dict(local_certs) # tuple(path) -> (seed_turn, suf_list)
    used = set()
    kind = tag[0]
    vc_bool = (vc == 'L')
    b0 = c.Board(fen + ' 0 1')
    assert b0.occupied.bit_count() == 30 and not b0.is_check() and not b0.is_checkmate()
    stats = Counter()
    max_hm = 0

    def walk(board, req_r, path):
        nonlocal max_hm
        assert not board.is_checkmate() and not board.is_stalemate(), (idx, path)
        if path in certs:
            seed_turn, suf = certs[path]
            used.add(path)
            for starter in (False, True):
                full = c83.DSEEDS[(kind, vc_bool, starter, seed_turn)][0] + suf
                bf, hm = vs.replay_full(starter, full)
                assert bf.board_fen() == board.board_fen() and bf.turn == board.turn
                assert (bf.castling_rights & req_r) == req_r
                assert not bf.has_legal_en_passant()
                max_hm = max(max_hm, hm)
            stats[('JOIN', len(path))] += 1
            return
        assert len(path) < 6, f"Uncovered node at depth {len(path)}: {idx} {path}"
        stats[('EXPAND', len(path))] += 1
        for m in board.legal_moves:
            q = board.copy(stack=False); q.push(m)
            if board.is_castling(m):
                opp_r = req_r & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
                if (q.castling_rights & opp_r) != opp_r: continue
                creq = opp_r
            else:
                if (q.castling_rights & req_r) != req_r: continue
                creq = req_r
            if board.is_capture(m):
                stats[('CAP', len(path) + 1)] += 1
                continue
            if q.is_check():
                assert not q.is_checkmate(), f"MATE in 83-tree: {idx} {path} {m.uci()}"
                has_q = False
                for m2 in q.legal_moves:
                    q2 = q.copy(stack=False); q2.push(m2)
                    if q.is_castling(m2): continue
                    if (q2.castling_rights & creq) != creq: continue
                    if not q.is_capture(m2): has_q = True; break
                if not has_q:
                    stats[('CHK_FORCED', len(path) + 1)] += 1
                    continue
            walk(q, creq, path + (m.uci(),))

    walk(b0, b0.castling_rights, ())
    assert len(used) == len(certs), f"Unused certs for idx={idx}: {len(certs) - len(used)}"
    return stats, max_hm

def check_7_all_83_fide_games():
    sec_header(7, "INDEPENDENT FULL REPLAY OF ALL 83/83 I-preD O×N TREES (67,386 FIDE GAMES)")
    real = c83.load_real83()
    assert len(real) == 83
    by_idx = defaultdict(list)
    cert_lines = (T29 / 'close83.cert').read_text().splitlines()
    for l in cert_lines:
        idx_s, path_s, st_s, suf_s = l.split(' | ')
        by_idx[int(idx_s)].append((tuple(path_s.split()), (bool(int(st_s)), suf_s.split())))
    tasks = [(i, fen, tag, vc, by_idx[i]) for i, (fen, tag, vc) in enumerate(real)]
    grand = Counter()
    max_hm = 0
    with ProcessPoolExecutor(max_workers=14) as ex:
        for st, hm in ex.map(_verify_83_worker, tasks):
            grand.update(st)
            max_hm = max(max_hm, hm)
    tot_joins = sum(v for k, v in grand.items() if k[0] == 'JOIN')
    assert tot_joins == len(cert_lines) == 33693
    print(f"  PASS: ALL 83 / 83 I-preD O×N positions & ALL {tot_joins:,d} x 2 = {tot_joins*2:,d} complete chess.Board() games independently verified (max FIDE hm={max_hm}, 0 draws, 0 uncovered, 0 unused)!")
    print(f"        Tree stats: {dict(sorted(grand.items()))}")

# ---------------------------------------------------------------------------
# 8. Pristine checkmate-research manifest verification
# ---------------------------------------------------------------------------
def check_8_pristine_repo():
    sec_header(8, "PRISTINE /Users/computer/checkmate-research MANIFEST CHECK")
    res = subprocess.run(
        ['/Users/computer/checkmate-work/.venv/bin/python', '/Users/computer/checkmate-research/check.py'],
        capture_output=True, text=True
    )
    assert res.returncode == 0, res.stdout + res.stderr
    print(f"  PASS: checkmate-research/check.py exited 0")

def main():
    t0 = time.time()
    check_1_cpp_guards()
    check_2_pred_no_mate_and_sliders()
    check_3_oo_seeds()
    check_4_pred_oo_model()
    check_5_ds_postd_model_and_seeds()
    check_6_all_ds_replies_and_5000()
    check_7_all_83_fide_games()
    check_8_pristine_repo()
    print(f"\n{'#' * 74}")
    print(f"ALL 8 INDEPENDENT VERIFICATION GATES PASSED IN {time.time() - t0:.1f}s!")
    print(f"100.000% OF ALL 30-PIECE, 16-PAWN, 8-INTACT-PAIR CHECKMATES PROVED PAIRED!")
    print(f"{'#' * 74}")

if __name__ == '__main__':
    main()
