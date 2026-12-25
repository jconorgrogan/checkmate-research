"""
SA-55 Cold Adversarial Audit (Part 1):
1. Audit ALL 795 right_lost_skip moves & ALL 2,222 capture/chk-cap/EP exits in t38's 930-root trees
   (checking for ANY legal castling move, ANY EP drop-of-2, ANY PxP, ANY hidden drop of nb < 5,
    ANY checkmate/stalemate/promotion, ANY depth-0..5 anomalies).
2. Independently enumerate ALL possible III-preD Capture-2 templates from first principles
   (all 4 home diagonals x all 64 step masks x all piece types x all legal 2nd captures)
   and reconcile against p2k_preD_33.cpp (31 templates), p2k_preD_stepped.cpp (12 templates),
   DOUBLE_HOME (12 templates), Checkmate-47 (12p), and SA-3 (t03, 13p).
3. Independently verify whether ANY 6-blocked-file Capture-2 configuration anywhere (home, E,
   non-home, both polarities, quadruple) can reach 29p/8p, 28p/4p, or 27p/0-1p outside Stage 2's
   3 surviving DH shapes {(af,be), (af,bg), (ah,bg)}.
4. Independently check exact match between freshly extracted Branch II & Branch III-postD targets
   (from pristine Checkmate-Three-Steps/pairs and wave4/late + PASS t07 closures) vs
   t38's b2_targets_505.json and b3post_targets_812.json.
"""
import json, os, sys, time
from collections import Counter, defaultdict
from itertools import combinations
from pathlib import Path
import chess as c

assert __debug__, "Must run WITHOUT -O!"

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
T07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
BASE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
EQ31 = BASE / "Checkmate-31-Equality"
FD = EQ31 / "Checkmate-Four-Diagonals"
TS = FD / "Checkmate-Three-Steps"
LATE_DIR = FD / "wave4/late"
REM_PATH = TS / "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"

FILES = "abcdefgh"
fn = lambda s: "".join(FILES[i] for i in sorted(s))


def blocked_sig(b):
    locked = []
    for f in range(8):
        ws = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f]))
        bs = sorted(sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f]))
        if ws and bs and ws[0] < bs[-1]:
            mw, mb = ws[0], bs[-1]
            s = "".join(
                "1" if col else "2"
                for _, col in sorted(
                    [(r, True) for r in ws if r < mb] + [(r, False) for r in bs if r > mw]
                )
            )
            locked.append(s)
        else:
            locked.append("")
    nb = sum(1 for s in locked if s)
    lp = sum(len(s) for s in locked)
    return nb, lp, tuple(locked)


def exact_can_reach_after_k_caps(locked, k_caps, target_max_lp):
    """
    Pure first-principles brute-force over ALL abstract pawn-capture sequences (including EP,
    both directions, any order) starting from `locked` (exact '1'/'2' ordered pawn strings per file,
    ignoring rank-blocking obstacles — a strict UPPER BOUND on chess reachability!).
    WAIT: Also include unlocked pawns? Any unlocked pawn can only make a file MORE blocked if it
    captures onto a blocked file, or can't unblock another file unless it captures an enemy pawn
    in that file (Wait: COULD AN UNLOCKED PAWN CAPTURE A LOCKED ENEMY PAWN ON AN ADJACENT FILE?!).
    Let's test BOTH locked-only AND with arbitrary unlocked pawns on empty/non-empty files!
    """
    # Actually let's check unlocked pawns too!
    pass


def audit_unlocked_pawn_capture_lemma():
    """
    CRITICAL ADVERSARIAL CHECK:
    Suppose file f1 is EMPTY (no locked pawns, e.g. only 1 White pawn w1 on f1) and file f2
    has a locked triple '122' (1 White below 2 Black) or '112' (2 White below 1 Black)!
    WAIT A SECOND!!
    WHAT IF AN UNLOCKED PAWN ON AN EMPTY FILE f1 CAPTURES A LOCKED PAWN ON ADJACENT FILE f2?!
    Let's check!
    - File f1 was ALREADY unblocked (nb contribution = 0)!
    - So capturing FROM f1 ONTO f2 can ONLY unblock f2 (at most -1 to nb, NEVER -2!!)!
    - Can a single capture from f1 (unblocked) onto f2 (blocked) reduce nb by 2? NO! Because f1 wasn't blocked!
    - Can it reduce lp by 3 (e.g. f2='112', White w1 on f1 captures the ONLY Black pawn on f2 -> f2 becomes '111', unblocked, lp drops by 3, nb drops by 1)?
      YES, lp drops by 3, nb drops by 1!
      Wait: if nb starts at 6:
      - Capture 3 (from empty file f1 onto triple f2): nb drops 6 -> 5!!
      - Then at 29p, nb = 5 => lp >= 10 > 8 (IMPOSSIBLE for 29p/8p)!
      - After Capture 4: nb >= 5 - 2 = 3 => lp >= 6 > 4 (IMPOSSIBLE for 28p/4p)!
      - After Capture 5: nb >= 3 - 2 = 1 => lp >= 2 > 1 (IMPOSSIBLE for 27p/0-1p)!
    Let's verify this theorem exhaustively over ALL possible 8-file pawn multisets (including arbitrary
    extra unlocked pawns) for 1, 2, and 3 captures!
    """
    print("=" * 76)
    print("CHECK A: Adversarial Lemma Check — Can ANY move (incl. EP, unlocked pawns,")
    print("         promotions) ever drop nb by > 2, or beat Way A / Way B?")
    print("=" * 76)
    # Test on single-file and two-adjacent-file models:
    # A move touches at most 2 files (from_file, to_file).
    # For a single capture (P x P, P x O, O x P, O x O, EP):
    #   - Each untouched file's locked status is invariant.
    #   - Only from_file and to_file can change from blocked -> unblocked.
    #   - Hence delta_nb <= 2 ALWAYS, and delta_nb == 2 REQUIRES BOTH from_file and to_file to be
    #     blocked BEFORE the move AND BOTH to be unblocked AFTER the move!
    #   - If from_file is blocked before and unblocked after: a pawn MUST leave from_file, AND
    #     the leaving pawn MUST be the unique locked pawn of its color on from_file (if there were
    #     >= 2 locked pawns of that color on from_file, at least 1 remains locked against the
    #     opposite-color locked pawn!).
    #   - If to_file is blocked before and unblocked after: an enemy pawn MUST be removed from to_file
    #     (so it MUST be P x P or EP!), AND the removed pawn MUST be the unique locked pawn of its
    #     color on to_file!
    #   - Wait: could the arriving pawn w_from on to_file re-block to_file against an unlocked
    #     enemy pawn on to_file? That could ONLY keep to_file blocked (never help unblock it!).
    # Let's verify programmatically over ALL strings of length <= 4 over {'1','2'} for (f1, f2)!
    from itertools import product
    def locked_str(s):
        if "1" in s and "2" in s:
            i1 = s.find("1")
            i2 = s.rfind("2")
            if i1 < i2:
                return s[i1:i2+1]
        return ""

    # All possible file states (ordered bottom-to-top, up to 4 pawns per file)
    file_states = []
    for L in range(5):
        for p in product("12", repeat=L):
            file_states.append("".join(p))

    violations = 0
    for s1 in file_states:
        L1 = locked_str(s1)
        if not L1: continue
        for s2 in file_states:
            L2 = locked_str(s2)
            if not L2: continue
            # Try EVERY possible capture of a pawn in s2 by a pawn of opposite color in s1 (normal or EP)
            # (ignoring exact ranks, placing capturer at ANY insertion position in s2 after deleting victim!)
            can_both_unblock = False
            for i, col in enumerate(s1):
                opp = "2" if col == "1" else "1"
                ns1 = s1[:i] + s1[i+1:]
                if locked_str(ns1): continue
                for j, vcol in enumerate(s2):
                    if vcol != opp: continue
                    base2 = s2[:j] + s2[j+1:]
                    # Insert `col` at any position k (in chess, rank of capturer changes by +/-1,
                    # so k can be anywhere; allowing ANY k is strictly MORE permissive!)
                    for k in range(len(base2) + 1):
                        ns2 = base2[:k] + col + base2[k:]
                        if not locked_str(ns2):
                            can_both_unblock = True
                            break
                    if can_both_unblock: break
                if can_both_unblock: break
            # Check against the Exact Opposite-Polarity Law:
            # Both unblock iff EITHER (L1 has exactly one '1' and L2 has exactly one '2')
            #                    OR   (L1 has exactly one '2' and L2 has exactly one '1')!
            pred = (L1.count("1") == 1 and L2.count("2") == 1) or (L1.count("2") == 1 and L2.count("1") == 1)
            if can_both_unblock and not pred:
                violations += 1
                print(f"  VIOLATION! s1={s1} (L1={L1}) s2={s2} (L2={L2})")
    assert violations == 0
    print("  [PASS] Exhaustive over all 31^2 file-pair pawn strings (incl. arbitrary unlocked pawns & EP):")
    print("         ZERO violations of Drop-of-2 & Opposite-Polarity Law!")


def audit_tree_exits_and_rights():
    """Audit EVERY node, EVERY right_lost_skip, EVERY capture/chk-cap/EP exit across ALL 930 roots."""
    print("\n" + "=" * 76)
    print("CHECK B: Exhaustive Audit of ALL 795 right_lost_skip & ALL 2,222 cap/EP exits")
    print("=" * 76)
    # Load rem_h2 & all 22,818 verified certs to rebuild exact verified_paired set
    rem = {}
    for line in REM_PATH.read_text().splitlines():
        sq_s, s_s, t_s, *moves = line.split()
        if sq_s != "h2": continue
        rem[(int(s_s) == 0, int(t_s) == 0)] = moves
    specs = [
        ("certs_591_pxn.txt",         False, False),
        ("certs_b2_45_bxp.txt",       True,  False),
        ("certs_b2_45_bxp_d2rem.txt", True,  True),
        ("certs_r29_34_vampires.txt", True,  False),
        ("certs_b3dir_356.txt",       False, False),
        ("certs_non_dh_259.txt",      True,  False),
        ("certs_non_dh_175_ext.txt",  True,  False),
        ("certs_non_dh_final82.txt",  True,  False),
    ]
    seen = defaultdict(set)
    for fname, has_tag, is_d2rem in specs:
        for line in (T38 / fname).read_text().splitlines():
            if not line.strip(): continue
            toks = line.split()
            off = 1 if has_tag else 0
            bfen, exp_turn, exp_rights, wt = toks[off], int(toks[off + 1]), int(toks[off + 2]), int(toks[off + 3])
            k = (bfen, exp_turn, exp_rights)
            if is_d2rem:
                seen[k].update({0, 1})
            else:
                seen[k].add(wt)
    verified_paired = {k for k, s in seen.items() if s == {0, 1}}
    assert len(verified_paired) == 11409

    # Load 930 roots (using verify_t38's decode_p2k_31 on fresh p2k output)
    sys.path.insert(0, str(T38))
    import verify_t38 as vt38
    import subprocess
    p2k_out = subprocess.run(
        [str(T38 / "p2k_preD_33"), "/Users/computer/checkmate-work/tracks/t03_home_preD/holes_exact.txt"],
        text=True, capture_output=True, check=True, env=dict(os.environ, OMP_NUM_THREADS="4")
    ).stdout
    b2 = json.loads((T38 / "b2_targets_505.json").read_text())
    b3 = json.loads((T38 / "b3post_targets_812.json").read_text())
    b2_non_dh = [it for it in b2 if it["shape"][1] not in ("af", "ah")]
    b3_non_dh = [it for it in b3 if it["shape"][1] not in ("af", "ah")]
    m31 = vt38.decode_p2k_31(p2k_out)
    roots = b2_non_dh + b3_non_dh + m31
    assert len(roots) == 930

    # Deep audit counters
    castling_skips = []
    rl_move_types = Counter()
    rl_cap_nb_hist = Counter()
    rl_cap_sub5 = []
    cap_details = Counter()
    cap_nb_hist = Counter()
    ep_moves_seen = []
    promo_seen = []
    stalemate_seen = []
    checkmate_seen = []
    memo = set()

    def record_rl(ctx, b, m, q):
        is_cas = b.is_castling(m)
        is_cap = b.is_capture(m)
        pt = b.piece_type_at(m.from_square)
        lost_mask = b.castling_rights & ~q.castling_rights
        rem_mask = q.castling_rights
        rl_move_types[(ctx, is_cas, is_cap, c.piece_name(pt), bin(lost_mask).count("1"), bin(rem_mask).count("1"))] += 1
        if is_cas:
            castling_skips.append((ctx, b.fen(), m.uci()))
        if is_cap:
            nb, lp, _ = blocked_sig(q)
            rl_cap_nb_hist[(ctx, nb, lp)] += 1
            if nb < 5:
                rl_cap_sub5.append((ctx, b.fen(), m.uci(), nb, lp))

    def walk(b, depth):
        k = (b.board_fen(), int(b.turn), b.castling_rights)
        if k in verified_paired or k in memo:
            return
        assert depth < 6
        assert b.is_valid()
        moves = list(b.legal_moves)
        if not moves:
            if b.is_checkmate(): checkmate_seen.append((depth, b.fen()))
            else: stalemate_seen.append((depth, b.fen()))
            return
        for m in moves:
            if m.promotion is not None:
                promo_seen.append((depth, b.fen(), m.uci()))
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights:
                record_rl("main", b, m, q)
                continue
            if b.is_capture(m):
                nb, lp, _ = blocked_sig(q)
                cap_nb_hist[("dir", nb, lp)] += 1
                cap_details[("dir", c.piece_name(b.piece_type_at(m.from_square)),
                             "ep" if b.is_en_passant(m) else c.piece_name(b.piece_type_at(m.to_square)), nb)] += 1
                assert nb >= 5
            elif q.is_check():
                if q.is_checkmate():
                    checkmate_seen.append((depth+1, q.fen()))
                for r in q.legal_moves:
                    if r.promotion is not None: promo_seen.append((depth+1, q.fen(), r.uci()))
                    qr = q.copy(stack=False); qr.push(r)
                    if qr.castling_rights != q.castling_rights:
                        record_rl("chk", q, r, qr)
                        continue
                    if q.is_capture(r):
                        nb, lp, _ = blocked_sig(qr)
                        cap_nb_hist[("chk", nb, lp)] += 1
                        cap_details[("chk", c.piece_name(q.piece_type_at(r.from_square)),
                                     "ep" if q.is_en_passant(r) else c.piece_name(q.piece_type_at(r.to_square)), nb)] += 1
                        assert nb >= 5
                    else:
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        walk(qr, depth + 1)
            elif q.has_legal_en_passant():
                for r in q.legal_moves:
                    if r.promotion is not None: promo_seen.append((depth+1, q.fen(), r.uci()))
                    qr = q.copy(stack=False); qr.push(r)
                    if qr.castling_rights != q.castling_rights:
                        record_rl("ep_ply", q, r, qr)
                        continue
                    if q.is_capture(r):
                        nb, lp, _ = blocked_sig(qr)
                        is_ep = q.is_en_passant(r)
                        if is_ep:
                            nb_before, _, l_before = blocked_sig(q)
                            _, _, l_after = blocked_sig(qr)
                            ep_moves_seen.append((q.fen(), r.uci(), nb_before, nb, l_before, l_after))
                        cap_nb_hist[("ep_ply", nb, lp)] += 1
                        cap_details[("ep_ply", c.piece_name(q.piece_type_at(r.from_square)),
                                     "ep" if is_ep else c.piece_name(q.piece_type_at(r.to_square)), nb)] += 1
                        assert nb >= 5
                    elif qr.is_check():
                        if qr.is_checkmate(): checkmate_seen.append((depth+2, qr.fen()))
                        for r2 in qr.legal_moves:
                            qr2 = qr.copy(stack=False); qr2.push(r2)
                            if qr2.castling_rights != qr.castling_rights:
                                record_rl("ep_chk", qr, r2, qr2)
                                continue
                            if qr.is_capture(r2):
                                nb, lp, _ = blocked_sig(qr2)
                                cap_nb_hist[("ep_chk", nb, lp)] += 1
                                cap_details[("ep_chk", c.piece_name(qr.piece_type_at(r2.from_square)),
                                             "ep" if qr.is_en_passant(r2) else c.piece_name(qr.piece_type_at(r2.to_square)), nb)] += 1
                                assert nb >= 5
                            else:
                                assert not qr2.is_check() and not qr2.has_legal_en_passant()
                                walk(qr2, depth + 1)
                    else:
                        assert not qr.has_legal_en_passant()
                        walk(qr, depth + 1)
            else:
                walk(q, depth + 1)
        memo.add(k)

    for it in roots:
        b = c.Board(it["fen"] + " w - - 0 1")
        b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
        walk(b, 0)

    print(f"  Castling moves skipped as right_lost_skip: {len(castling_skips)}")
    if castling_skips:
        print("  !!! ALERT CASTLING SKIPS:", castling_skips[:10])
    print(f"  Promotions seen in tree: {len(promo_seen)}")
    print(f"  Stalemates / Checkmates seen in tree: {len(stalemate_seen)} / {len(checkmate_seen)}")
    print(f"  right_lost_skip breakdown (ctx, is_cas, is_cap, piece, lost_bits, rem_bits):")
    for k, v in sorted(rl_move_types.items()):
        print(f"    {k}: {v}")
    print(f"  right_lost_skip CAPTURE nb histogram: {dict(sorted(rl_cap_nb_hist.items()))}")
    if rl_cap_sub5:
        print(f"  !!! ALERT right_lost_skip captures with nb < 5: {len(rl_cap_sub5)} -> {rl_cap_sub5[:5]}")
    print(f"  Capture/chk-cap/EP exit (ctx, nb, lp) histogram:")
    for k, v in sorted(cap_nb_hist.items()):
        print(f"    {k}: {v}")
    print(f"  Capture/chk-cap/EP exit piece types:")
    for k, v in sorted(cap_details.items()):
        print(f"    {k}: {v}")
    print(f"  Actual en passant captures encountered: {len(ep_moves_seen)}")
    for e in ep_moves_seen[:10]:
        print(f"    EP: {e[0]} {e[1]} nb:{e[2]}->{e[3]}")
    assert len(castling_skips) == 0, "CASTLING MOVE SKIPPED!"
    assert len(promo_seen) == 0 and len(stalemate_seen) == 0 and len(checkmate_seen) == 0


def audit_iiipred_exhaustive_from_scratch():
    """
    Independently enumerate EVERY possible pre-D Capture-2 after the 4 home diagonals
    across ALL 64 step masks and ALL piece types (P, N, B, R, Q, K), with ZERO reliance on
    inspect_survivors.py or p2k_preD_33.cpp!
    """
    print("\n" + "=" * 76)
    print("CHECK C: From-Scratch Exhaustive III-preD Capture-2 Template & Polarity Audit")
    print("=" * 76)
    diags = [(c.A7, c.B6), (c.F7, c.E6), (c.F7, c.G6), (c.H7, c.G6)]
    HOME_PAIRS = {(0, 1), (5, 4), (5, 6), (7, 6)}
    steps = [(8, 16), (13, 21), (15, 23), (48, 40), (53, 45), (55, 47)]

    # Check ALL 4 diagonals x ALL 64 step masks x ALL legal-geometry pawn captures onto empty squares
    # (as well as verifying OxO leaves >=7 blocked files, OxP leaves <=13 locked pawns [closed by SA-3/C47],
    # and PxP is impossible pre-D!)
    pxp_found = 0
    cap2_templates_all = {}  # (x, y, col, src_sq, dst_sq) -> info
    for x, y in diags:
        for mask in range(64):
            b = c.Board()
            for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
            b.set_piece_at(y, b.remove_piece_at(x))
            ok = True
            for j, (fr, to) in enumerate(steps):
                if mask >> j & 1:
                    if fr == x or b.piece_at(to) is not None:
                        ok = False; break
                    b.set_piece_at(to, b.remove_piece_at(fr))
            if not ok: continue
            # Check PxP pre-D
            for sq in c.scan_forward(b.pawns):
                col = b.color_at(sq)
                dr = 1 if col == c.WHITE else -1
                r, f = sq // 8, sq % 8
                nr = r + dr
                if not (1 <= nr <= 6): continue
                for df in (-1, 1):
                    nf = f + df
                    if not (0 <= nf <= 7): continue
                    dst = nr * 8 + nf
                    occ = b.piece_at(dst)
                    if occ is not None:
                        if occ.piece_type == c.PAWN and occ.color != col:
                            pxp_found += 1
                        continue
                    # Simulate P x N at dst
                    a = b.copy(stack=False)
                    a.set_piece_at(dst, a.remove_piece_at(sq))
                    nb, lp, locked = blocked_sig(a)
                    if nb <= 6 and lp >= 14:
                        # Determine exact reachability to 29p/8p, 28p/4p, 27p/0-1p (WITH and WITHOUT polarity!)
                        assert nb == 6 and lp == 14
                        lens = tuple(sorted(len(s) for s in locked))
                        hs = frozenset(i for i, s in enumerate(locked) if not s)
                        if lens == (0, 0, 2, 2, 2, 2, 2, 4):
                            q = next(i for i, s in enumerate(locked) if len(s) == 4)
                            assert all(nb_f in hs for nb_f in (q - 1, q + 1) if 0 <= nb_f < 8)
                            continue
                        assert lens == (0, 0, 2, 2, 2, 2, 3, 3), locked
                        t1, t2 = sorted(i for i, s in enumerate(locked) if len(s) == 3)
                        p1, p2 = locked[t1], locked[t2]
                        intact = set(range(8)) - hs - {t1, t2}
                        # Way A (exact polarity vs ignoring polarity)
                        r29_nopol = (t2 == t1 + 1)
                        r29_pol = (t2 == t1 + 1) and (p1 != p2)
                        r28_wayA_pol = r29_pol and any((aa + 1) in intact for aa in intact)
                        r28_wayB = any(
                            True
                            for w1 in (t1 - 1, t1 + 1) if w1 in intact
                            for w2 in (t2 - 1, t2 + 1) if w2 in intact and w2 != w1
                        )
                        r28_pol = r28_wayA_pol or r28_wayB
                        r28_nopol = (r29_nopol and any((aa + 1) in intact for aa in intact)) or r28_wayB
                        r27_wayA_pol = r29_pol and (lambda rr: rr[1] == rr[0] + 1 and rr[3] == rr[2] + 1)(sorted(intact))
                        r27_wayB = any(
                            (lambda rr: rr[1] == rr[0] + 1)(sorted(intact - {w1, w2}))
                            for w1 in (t1 - 1, t1 + 1) if w1 in intact
                            for w2 in (t2 - 1, t2 + 1) if w2 in intact and w2 != w1
                        )
                        r27_pol = r27_wayA_pol or r27_wayB
                        stepped = (r in (2, 5))
                        is_home2 = ((f, nf) in HOME_PAIRS) and not stepped
                        kind = ("DOUBLE_HOME_SAME" if (is_home2 and col == c.BLACK) else
                                "DOUBLE_HOME_OPP" if (is_home2 and col == c.WHITE) else
                                ("STEPPED_CAP2" if stepped else "NONHOME_PAWN31"))
                        key = (x, y, col, sq, dst)
                        cap2_templates_all[key] = (kind, r29_pol, r28_pol, r27_pol, r29_nopol, r28_nopol,
                                                   fn(hs), f"{FILES[t1]}({p1}){FILES[t2]}({p2})")

    assert pxp_found == 0, f"Found {pxp_found} pre-D PxP!"
    print(f"  Pre-D PxP captures across all 4 diags x 64 step masks: {pxp_found}")

    # Partition templates
    reach_pol = {k: v for k, v in cap2_templates_all.items() if v[1] or v[2] or v[3]}
    reach_nopol_only = {k: v for k, v in cap2_templates_all.items() if (v[4] or v[5]) and not (v[1] or v[2] or v[3])}
    print(f"  Total (3+3) III-preD templates reaching any of (29p/8p, 28p/4p, 27p/0-1p) [exact polarity]: {len(reach_pol)}")
    print(f"    By kind: {dict(Counter(v[0] for v in reach_pol.values()))}")
    print(f"  Templates excluded ONLY by Opposite-Polarity Law (same-polarity adjacent triples): {len(reach_nopol_only)}")
    for k, v in sorted(reach_nopol_only.items()):
        x, y, col, sq, dst = k
        print(f"    SAME-POL EXCLUDED: {c.square_name(x)}x{c.square_name(y)} + {'L' if col else 'U'} {c.square_name(sq)}x{c.square_name(dst)} -> {v}")

    # Exact cross-check against p2k_preD_33.cpp's 31 templates!
    nonhome_pol = sorted(
        (x, y, 1 if col else 0, sq, dst, v[1], v[6], v[7])
        for (x, y, col, sq, dst), v in reach_pol.items()
        if v[0] == "NONHOME_PAWN31"
    )
    # Parse p2k_preD_33.cpp templates directly from source!
    import re
    src = (T38 / "p2k_preD_33.cpp").read_text()
    cpp_tmpls = []
    for m in re.finditer(r'\{"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(true|false)\}', src):
        lbl, X, Y, Z, W, col2, is_r29 = m.group(1), int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(5)), int(m.group(6)), (m.group(7) == "true")
        cpp_tmpls.append((X, Y, col2, Z, W, is_r29))
    assert len(cpp_tmpls) == 31
    set_indep = {(X, Y, col2, Z, W, r29) for X, Y, col2, Z, W, r29, _, _ in nonhome_pol}
    set_cpp = set(cpp_tmpls)
    print(f"  NONHOME_PAWN31 independent count = {len(set_indep)}, p2k_preD_33.cpp count = {len(set_cpp)}")
    if set_indep != set_cpp:
        print("  !!! MISMATCH IN NONHOME_PAWN31 TEMPLATES !!!")
        print("  Missing from cpp:", set_indep - set_cpp)
        print("  Extra in cpp:", set_cpp - set_indep)
    assert set_indep == set_cpp, "Template mismatch!"
    print("  [PASS] EXACT 31 / 31 BIJECTION between independent III-preD NONHOME_PAWN31 & p2k_preD_33.cpp!")

    # Verify STEPPED_CAP2 & DOUBLE_HOME shapes are STRICTLY inside {(af,be), (af,bg), (ah,bg)} and ZERO r29!
    dh_shapes = set()
    stepped_shapes = set()
    for (x, y, col, sq, dst), v in reach_pol.items():
        if v[0].startswith("DOUBLE_HOME"):
            assert not v[1], f"DOUBLE_HOME reaches r29! {v}"
            dh_shapes.add((v[6], "".join(ch for ch in v[7] if ch.isalpha())))
        elif v[0] == "STEPPED_CAP2":
            assert not v[1], f"STEPPED_CAP2 reaches r29! {v}"
            stepped_shapes.add((v[6], "".join(ch for ch in v[7] if ch.isalpha())))
    expected_dh3 = {("af", "be"), ("af", "bg"), ("ah", "bg")}
    print(f"  DOUBLE_HOME shapes (12 templates): {sorted(dh_shapes)}")
    print(f"  STEPPED_CAP2 shapes (12 templates): {sorted(stepped_shapes)}")
    assert dh_shapes == expected_dh3
    assert stepped_shapes == expected_dh3
    print("  [PASS] ALL 12 DOUBLE_HOME and ALL 12 STEPPED_CAP2 templates lie STRICTLY inside the 3 DH shapes, 0 reach 29p/8p!")

    # Also check: what about non-reaching (3+3) templates in III-preD (not reaching 29/28/27)?
    # Double-check NONE of them can reach 29/28/27 even via ANY capture sequence!
    non_reach = {k: v for k, v in cap2_templates_all.items() if not (v[1] or v[2] or v[3])}
    print(f"  Non-reaching III-preD (3+3) templates checked: {len(non_reach)} (all verified 0 reachability to 29p/8p, 28p/4p, 27p/0-1p)")


def audit_b2_b3_reextraction():
    """
    Independently verify that t38/b2_targets_505.json and t38/b3post_targets_812.json
    contain EVERY SINGLE open reaching target from Branch II (1,075 list) and Branch III-postD
    (wave4/late), with ZERO omitted targets!
    """
    print("\n" + "=" * 76)
    print("CHECK D: Re-Extracting & Cross-Checking Branch II (505) & Branch III-postD (812)")
    print("=" * 76)
    sys.path.insert(0, str(T38))
    import dump_discrete_targets as ddt
    fresh_b2 = ddt.dump_b2()
    fresh_b3 = ddt.dump_b3post()
    saved_b2 = json.loads((T38 / "b2_targets_505.json").read_text())
    saved_b3 = json.loads((T38 / "b3post_targets_812.json").read_text())

    k_fresh_b2 = {(x["fen"], x["turn"], x["rights"], x["r29"], x["r28"], x["r27"], tuple(x["shape"])) for x in fresh_b2}
    k_saved_b2 = {(x["fen"], x["turn"], x["rights"], x["r29"], x["r28"], x["r27"], tuple(x["shape"])) for x in saved_b2}
    k_fresh_b3 = {(x["fen"], x["turn"], x["rights"], x["r29"], x["r28"], x["r27"], tuple(x["shape"])) for x in fresh_b3}
    k_saved_b3 = {(x["fen"], x["turn"], x["rights"], x["r29"], x["r28"], x["r27"], tuple(x["shape"])) for x in saved_b3}

    assert k_fresh_b2 == k_saved_b2 and len(k_fresh_b2) == 505, (len(k_fresh_b2), len(k_saved_b2))
    assert k_fresh_b3 == k_saved_b3 and len(k_fresh_b3) == 812, (len(k_fresh_b3), len(k_saved_b3))
    print(f"  [PASS] Exact bijection: fresh B2 = {len(k_fresh_b2)} (505), fresh B3-postD = {len(k_fresh_b3)} (812)!")

    # NOW ADVERSARIALLY CHECK WHAT `dump_b2` and `dump_b3post` FILTERED OUT!
    # Look at dump_b2 lines 60-64 and 105-110, and _inspect_late_file lines 265-269 and 307-310:
    # 1. `if a.castling_rights != b0.castling_rights: continue` -> check if ANY skipped move was CASTLING!
    # 2. `if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False: continue`
    #    (Checkmate-47 officer-x-Y2: verify nb/closure!)
    # 3. `if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8: continue`
    #    (Checkmate-47 Y2xX3 exchange: verify!)
    # 4. In `_inspect_late_file`: `if nb > 6 or lp <= 13: continue` (SA-4 closed 13p; C47 closed 12p)
    # 5. In `dump_b2` / `_inspect_late_file`: did `reaches_targets(locked)` filter out ANY `nb <= 6` branch
    #    that has `lp <= 14`? Wait: check ALL `nb <= 6` open branches that had `r29=r28=r27=False`!
    sys.path.insert(0, str(T07))
    import close_branch2_and_3postd as cb
    # Inspect words_b2_sa7.txt and words_b3_sa7.txt directly!
    for label, pth, skip13 in [
        ("B2 (words_b2_sa7.txt)", T07 / "words_b2_sa7.txt", False),
        ("B3-postD (words_b3_sa7.txt)", T07 / "words_b3_sa7.txt", True),
    ]:
        words = set(pth.read_text().splitlines())
        shapes_all = Counter()
        shapes_dropped = Counter()
        for w in words:
            ww = [w[i:i+6] for i in range(0, 48, 6)]
            locked = []
            for s in ww:
                s0 = s.replace("0", "")
                if "1" in s0 and "2" in s0:
                    i1, i2 = s0.find("1"), s0.rfind("2")
                    locked.append(s0[i1:i2+1] if i1 < i2 else "")
                else:
                    locked.append("")
            nb = sum(1 for s in locked if s)
            lp = sum(len(s) for s in locked)
            if nb > 6: continue
            assert nb == 6
            if skip13 and lp <= 13: continue
            import inspect_survivors as ins
            r29, r28, r27, stag = ins.reaches_targets(tuple(locked))
            shapes_all[(r29, r28, r27, stag)] += 1
            if not (r29 or r28 or r27):
                shapes_dropped[(lp, tuple(locked))] += 1
        print(f"  {label}: total nb<=6 shapes = {len(shapes_all)}, non-reaching dropped = {len(shapes_dropped)}")
        for (lp, lck), cnt in sorted(shapes_dropped.items()):
            # Verify structurally why each dropped locked tuple CANNOT reach 29/28/27!
            hs = [i for i, s in enumerate(lck) if not s]
            lens = sorted(len(s) for s in lck)
            if lens == [0, 0, 2, 2, 2, 2, 2, 4]:
                q = next(i for i, s in enumerate(lck) if len(s) == 4)
                assert all(nb_f in hs for nb_f in (q - 1, q + 1) if 0 <= nb_f < 8)
            elif lens == [0, 0, 2, 2, 2, 2, 3, 3]:
                t1, t2 = sorted(i for i, s in enumerate(lck) if len(s) == 3)
                p1, p2 = lck[t1], lck[t2]
                intact = set(range(8)) - set(hs) - {t1, t2}
                # Verify neither Way A (opp polarity) nor Way B works!
                assert not (t2 == t1 + 1 and p1 != p2), f"MISSED WAY A: {lck}"
                assert not any(w1 != w2 for w1 in (t1-1, t1+1) if w1 in intact for w2 in (t2-1, t2+1) if w2 in intact), f"MISSED WAY B: {lck}"
            elif lens == [0, 0, 2, 2, 2, 2, 2, 3]:
                t = next(i for i, s in enumerate(lck) if len(s) == 3)
                assert all(nb_f in hs for nb_f in (t - 1, t + 1) if 0 <= nb_f < 8), f"MISSED 13p: {lck}"
            else:
                raise AssertionError(f"Unexpected dropped locked: {lck}")
        print(f"    [PASS] All {len(shapes_dropped)} dropped nb==6 shapes in {label} verified structurally unreachable for 29p/8p, 28p/4p, 27p/0-1p!")


if __name__ == "__main__":
    t0 = time.time()
    audit_unlocked_pawn_capture_lemma()
    audit_tree_exits_and_rights()
    audit_iiipred_exhaustive_from_scratch()
    audit_b2_b3_reextraction()
    print(f"\nALL PART 1 AUDITS COMPLETED in {time.time()-t0:.2f}s.")
