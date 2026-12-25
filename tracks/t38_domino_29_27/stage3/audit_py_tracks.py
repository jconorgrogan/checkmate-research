#!/usr/bin/env python3
"""Stage-3 Comprehensive Gate-1 Capture-3 Exit Audit across ALL Python-verified tracks of W(30)=B(30):
  1. t31 (`oxp35_tree` D1/D2 + `b2_pxn165_d1` D1 + EP audit)
  2. t32 (`close_lpxn_1715` D1 + `oxn_misses` 720 chks + `2c` 8/8 Nxf3+)
  3. t30 Part 1 (`85` I-postD trees D1/D2/D3 + 334 FC2)
  4. t30 Part 2 (`3,098` qxp sinks D1 + `1,738` sinks D2)
  5. t30 Part 3 open (`1,066` locked_residuals_open.err D1)
  6. t29 (`83` I-preD OxN trees D1..D6 + `95,542` ds_postd_v2 misses D1 + `5,000` gaps D2..D3)
  7. t03, t04, t07 (`forced3` exits)
  8. Archived Checkmate-47 (`verify6.py`: 7 forced + 42 pre42 D1 caps + 27 chks) + `sol30rook` (3 residual rook branches)

Run WITHOUT -O (`assert __debug__`). Outputs exact (nb_after, lp_after) histograms,
distinct nb<=6 signatures to `stage3/sigs_py_tracks.txt`, and dumps ALL hits with nb<=4 OR (nb==5, lp==10)!
"""
assert __debug__, "Must run Python WITHOUT -O!"

import os
import sys
import time
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import chess as c

S3 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3")
T07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
T29 = Path("/Users/computer/checkmate-work/tracks/t29_16p_intact")
T30 = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
T31 = Path("/Users/computer/checkmate-work/tracks/t31_14to16_interruptions")
T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
C47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
FD = C47 / "Checkmate-31-Equality/Checkmate-Four-Diagonals"

FILES = "abcdefgh"

def pawn_sig(b: c.Board):
    """Exact (nb, lp, blocked_mask, triple_mask, quad_mask, w_single_mask, b_single_mask) matching audit_stats.hpp."""
    wp = b.pawns & b.occupied_co[c.WHITE]
    bp = b.pawns & b.occupied_co[c.BLACK]
    nb = lp = bm = tm = qm = ws = bs = 0
    for f in range(8):
        fmask = c.BB_FILES[f]
        wf = wp & fmask
        bf = bp & fmask
        if not wf or not bf:
            continue
        w_ranks = [sq // 8 for sq in c.scan_forward(wf)]
        b_ranks = [sq // 8 for sq in c.scan_forward(bf)]
        min_w, max_b = w_ranks[0], b_ranks[-1]
        if min_w >= max_b:
            continue
        lw = sum(1 for r in w_ranks if r < max_b)
        lb = sum(1 for r in b_ranks if r > min_w)
        tot = lw + lb
        nb += 1
        lp += tot
        bm |= (1 << f)
        if tot == 3: tm |= (1 << f)
        if tot >= 4: qm |= (1 << f)
        if lw == 1: ws |= (1 << f)
        if lb == 1: bs |= (1 << f)
    assert lp >= 2 * nb
    return (nb, lp, bm, tm, qm, ws, bs)


class ExitStats:
    def __init__(self, label: str):
        self.label = label
        self.total_caps = 0
        self.pxp = 0
        self.ep = 0
        self.lose_castles = 0
        self.min_nb = 99
        self.min_lp = 99
        self.nb_lp = Counter()
        self.sigs = Counter()
        self.low_nb4 = []     # nb <= 4
        self.nb5_lp10 = []    # nb == 5 and lp == 10

    def record_cap(self, b: c.Board, m: c.Move, ctx: str, expect_29: bool = True):
        assert b.is_legal(m) and b.is_capture(m)
        is_ep = b.is_en_passant(m)
        is_pxp = (b.piece_type_at(m.from_square) == c.PAWN) and (is_ep or b.piece_type_at(m.to_square) == c.PAWN)
        q = b.copy(stack=False)
        q.push(m)
        if expect_29:
            assert q.occupied.bit_count() == 29, (self.label, ctx, b.fen(), m.uci())
        sig = pawn_sig(q)
        nb, lp = sig[0], sig[1]
        self.total_caps += 1
        if is_pxp: self.pxp += 1
        if is_ep: self.ep += 1
        if nb < self.min_nb: self.min_nb = nb
        if lp < self.min_lp: self.min_lp = lp
        self.nb_lp[(nb, lp)] += 1
        if nb <= 6:
            self.sigs[sig] += 1
        if nb <= 4 and len(self.low_nb4) < 500:
            self.low_nb4.append((nb, lp, ctx, m.uci(), is_pxp, is_ep, b.fen(), q.fen()))
        elif nb == 5 and lp == 10 and len(self.nb5_lp10) < 500:
            self.nb5_lp10.append((nb, lp, ctx, m.uci(), is_pxp, is_ep, b.fen(), q.fen()))

    def record_forced_check(self, q: c.Board, req: int, ctx: str, expect_29: bool = True):
        assert q.is_check() and not q.is_checkmate()
        for mr in q.legal_moves:
            qr = q.copy(stack=False); qr.push(mr)
            if q.is_castling(mr):
                self.lose_castles += 1
                continue
            if (qr.castling_rights & req) != req:
                continue
            assert q.is_capture(mr), f"Quiet tag-preserving reply {mr.uci()} in forced check {self.label} {ctx} {q.fen()}"
            self.record_cap(q, mr, ctx + "+chk:" + mr.uci(), expect_29=expect_29)

    def merge(self, o: "ExitStats"):
        self.total_caps += o.total_caps
        self.pxp += o.pxp
        self.ep += o.ep
        self.lose_castles += o.lose_castles
        self.min_nb = min(self.min_nb, o.min_nb)
        self.min_lp = min(self.min_lp, o.min_lp)
        self.nb_lp.update(o.nb_lp)
        self.sigs.update(o.sigs)
        for x in o.low_nb4:
            if len(self.low_nb4) < 500: self.low_nb4.append(x)
        for x in o.nb5_lp10:
            if len(self.nb5_lp10) < 500: self.nb5_lp10.append(x)

    def report(self, sig_lines: list):
        print(f"=== PY EXIT AUDIT [{self.label}] ===", flush=True)
        print(f"  total_caps={self.total_caps} pxp={self.pxp} ep={self.ep} lose_castles={self.lose_castles} | min_nb={self.min_nb} min_lp={self.min_lp}")
        hist_s = " ".join(f"({nb},{lp}):{v}" for (nb, lp), v in sorted(self.nb_lp.items()))
        print(f"  (nb,lp) hist: {hist_s}")
        print(f"  distinct nb<=6 sigs={len(self.sigs)} | LOW_NB(<=4)={len(self.low_nb4)} | NB5_LP10={len(self.nb5_lp10)}")
        for item in self.low_nb4[:10]:
            print(f"    LOW_NB({item[0]},{item[1]}) {item[2]} mv={item[3]} pxp={item[4]} ep={item[5]} fen={item[6]}")
        for item in self.nb5_lp10[:10]:
            print(f"    NB5_LP10 {item[2]} mv={item[3]} pxp={item[4]} ep={item[5]} fen={item[6]}")
        for sig, cnt in sorted(self.sigs.items()):
            nb, lp, bm, tm, qm, ws, bs = sig
            sig_lines.append(f"{self.label} {nb} {lp} {bm} {tm} {qm} {ws} {bs} {cnt}")


# ----------------------------------------------------------------------------
# 1. t31 (`oxp35` + `b2_pxn165`)
# ----------------------------------------------------------------------------
def audit_t31():
    st = ExitStats("T31_OXP35_AND_B2PXN165")
    CERTS = T31 / "certs"
    for idx, pfen in enumerate((CERTS / "oxp35_parents.txt").read_text().splitlines()):
        b = c.Board(pfen + " 0 1")
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                st.record_cap(b, m1, f"oxp35:{idx}:d1"); continue
            if b.is_castling(m1):
                st.lose_castles += 1; continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                st.record_forced_check(q1, req, f"oxp35:{idx}:d1:{m1.uci()}"); continue
            if m1.uci() not in ("a2a3", "f2f3", "h2h3", "a3a4", "h3h4"):
                # Leaf paired in oxp35_tree.cert WITH EP matched? Wait: verify_t31 checked oxp_ep_leaves!
                # Check if EP was NOT matched by cert (cert has 0 EP -> so EP capture is a 3rd-cap exit!!):
                if q1.has_legal_en_passant():
                    for em in q1.legal_moves:
                        if q1.is_en_passant(em):
                            st.record_cap(q1, em, f"oxp35:{idx}:d1_ep:{m1.uci()}")
            else:
                for m2 in q1.legal_moves:
                    if q1.is_capture(m2):
                        st.record_cap(q1, m2, f"oxp35:{idx}:d2:{m1.uci()}"); continue
                    if q1.is_castling(m2):
                        st.lose_castles += 1; continue
                    q2 = q1.copy(stack=False); q2.push(m2)
                    if (q2.castling_rights & req) != req: continue
                    if q2.has_legal_en_passant():
                        for em in q2.legal_moves:
                            if q2.is_en_passant(em):
                                st.record_cap(q2, em, f"oxp35:{idx}:d2_ep:{m1.uci()}+{m2.uci()}")

    for idx, pfen in enumerate((CERTS / "b2_pxn165_parents.txt").read_text().splitlines()):
        b = c.Board(pfen + " 0 1")
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                st.record_cap(b, m1, f"pxn165:{idx}:d1"); continue
            if b.is_castling(m1):
                st.lose_castles += 1; continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                st.record_forced_check(q1, req, f"pxn165:{idx}:d1:{m1.uci()}"); continue
            if q1.has_legal_en_passant():
                for em in q1.legal_moves:
                    if q1.is_en_passant(em):
                        st.record_cap(q1, em, f"pxn165:{idx}:d1_ep:{m1.uci()}")
    assert st.lose_castles == 0
    return st


# ----------------------------------------------------------------------------
# 2. t32 (`close_lpxn_1715` + `oxn_misses` 720 + `2c` 8/8 Nxf3+)
# ----------------------------------------------------------------------------
def decode_oxn_inline(diag, tag, mixed, raw, a, b_sq):
    H = [c.A8, c.H8, c.A1, c.H1]
    P5 = [1, 5, 25, 125]
    DIAG_SQ = {"a7xb6": (48, 41), "h7xg6": (55, 46), "f7xe6": (53, 44), "f7xg6": (53, 46)}
    x_sq, y_sq = DIAG_SQ[diag]
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    bd = c.Board()
    for k in (1, 6, 57, 62): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = H[j]
        if j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 2: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1: bd.set_piece_at(c.F6, bd.remove_piece_at(c.F7))
    if (raw // 1250) & 1: bd.set_piece_at(c.F3, bd.remove_piece_at(c.F2))
    bd.set_piece_at(a, c.Piece(c.KNIGHT, c.BLACK))
    bd.set_piece_at(b_sq, c.Piece(c.KNIGHT, c.WHITE if mixed else c.BLACK))
    bd.turn = c.BLACK if mixed else c.WHITE
    r = 0
    if tag[0] == "1": r |= c.BB_A8
    if tag[0] == "2": r |= c.BB_H8
    if tag[1] == "1": r |= c.BB_A1
    if tag[1] == "2": r |= c.BB_H1
    bd.castling_rights = r
    assert bd.occupied.bit_count() == 30
    return bd

def audit_t32():
    st = ExitStats("T32_LPXN1715_OXN720_2C")
    sys.path.insert(0, str(T32))
    import close_lpxn_1715 as clp

    # 2a) 1,715 rev_lpxn.err misses
    for idx, l in enumerate(ln for ln in (T32 / "rev_lpxn.err").read_text().splitlines() if ln.startswith("MISS_LPXN ")):
        _, diag, tag, xs, ys, zs, ws, zss, rs, us, vs = l.split()
        X, Y, Z, W, z_stepped, r, u, v = map(int, (xs, ys, zs, ws, zss, rs, us, vs))
        bd = clp.decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v)
        res = bd.castling_rights
        for m in bd.legal_moves:
            if bd.is_capture(m):
                st.record_cap(bd, m, f"lpxn:{idx}:{diag}:{tag}"); continue
            if bd.is_castling(m):
                st.lose_castles += 1; continue
            q = bd.copy(stack=False); q.push(m)
            if q.castling_rights != res: continue
            if q.is_check():
                has_q = any(not q.is_capture(nm) and (lambda qq: (qq.push(nm), qq.castling_rights == res)[1])(q.copy(stack=False)) for nm in q.legal_moves)
                if not has_q:
                    st.record_forced_check(q, res, f"lpxn:{idx}:{diag}:{tag}:{m.uci()}")

    # 2b) 720 oxn checking misses
    chk_cnt = 0
    for idx, l in enumerate(ln for ln in (T32 / "oxn_misses.txt").read_text().splitlines() if ln.startswith("MISS_OXN ")):
        _, diag, tag, mix_s, raw_s, a_s, b_s, chk_s = l.split()
        if int(chk_s) == 0: continue
        chk_cnt += 1
        bd = decode_oxn_inline(diag, tag, int(mix_s), int(raw_s), int(a_s), int(b_s))
        st.record_forced_check(bd, bd.castling_rights, f"oxn:{idx}:{diag}:{tag}")
    assert chk_cnt == 720

    # 2c) 8/8 (f7xe6/f7xg6, Nxf3+, tL!=0)
    c2c = 0
    for x_sq, y_sq in [(c.F7, c.E6), (c.F7, c.G6)]:
        for tu in (1, 2):
            for tl in (1, 2):
                c2c += 1
                bd = c.Board()
                for k in (1, 6, 57, 62): bd.remove_piece_at(k)
                bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
                bd.remove_piece_at(c.F2)
                bd.set_piece_at(c.F3, c.Piece(c.KNIGHT, c.BLACK))
                bd.castling_rights = clp.reservation(f"{tu}{tl}")
                bd.turn = c.WHITE
                st.record_forced_check(bd, bd.castling_rights, f"2c:{x_sq}_{y_sq}:{tu}{tl}", expect_29=False)
    assert c2c == 8 and st.lose_castles == 0
    return st


# ----------------------------------------------------------------------------
# 3. t30 Part 1 (`85` trees) + Part 2 (`3,098` qxp sinks D1/D2) + Part 3 open (`1,066`)
# ----------------------------------------------------------------------------
def audit_t30_py():
    st1 = ExitStats("T30_PART1_IPOSTD85")
    # Parse 85 trees
    trees = []
    cur = None
    for ln in (T30 / "ipostd_tree_cert.txt").read_text().splitlines():
        parts = ln.split(" | ")
        if parts[0] == "ROOT":
            if cur is not None: trees.append(cur)
            cur = {"fk": parts[1], "leaves": {}}
        elif parts[0] == "LEAF":
            cur["leaves"][tuple(parts[2].split())] = parts[1]
    if cur is not None: trees.append(cur)
    assert len(trees) == 85

    for idx, tr in enumerate(trees):
        tar = c.Board(tr["fk"] + " 0 1")
        def walk(b, path, cur_req):
            if path in tr["leaves"]:
                if tr["leaves"][path] == "FC2":
                    st1.record_forced_check(b, cur_req, f"ipostd85:{idx}:{' '.join(path)}")
                return
            for m in b.legal_moves:
                if b.is_capture(m):
                    st1.record_cap(b, m, f"ipostd85:{idx}:{' '.join(path)}"); continue
                nb = b.copy(stack=False); nb.push(m)
                if b.is_castling(m):
                    walk(nb, path + (m.uci(),), nb.castling_rights & cur_req)
                elif (nb.castling_rights & cur_req) == cur_req:
                    walk(nb, path + (m.uci(),), cur_req)
        walk(tar, (), tar.castling_rights)

    # Part 2: 3,098 qxp sinks (D1 from qxp_all_3098_sinks.txt + D2 from qxp_sinks_after_routes.txt)
    st2 = ExitStats("T30_PART2_QXP3098")
    sys.path.insert(0, str(T30))
    from routes_qxp_sinks import build_qxp_board, req_rights
    from close_final_locked_open import build_locked_board

    for idx, ln in enumerate((T30 / "qxp_all_3098_sinks.txt").read_text().splitlines()):
        tag, dname, d, s, r, bu, bv, iw = ln.split()
        d, s, r, bu, bv = int(d), int(s), int(r), int(bu), int(bv)
        tu, tl = int(tag[1]), int(tag[2])
        req = req_rights(tu, tl)
        b = build_qxp_board(tag, d, s, r, bu, bv)
        for m in b.legal_moves:
            if b.is_capture(m):
                st2.record_cap(b, m, f"qxp_d1:{idx}:{tag}:{dname}"); continue
            if b.is_castling(m): continue  # Explicitly proved closed in routes_qxp_sinks / qxp_d1_oo_338.cert!
            p = b.copy(stack=False); p.push(m)
            if (p.castling_rights & req) != req: continue
            if p.is_check():
                has_q = any(not p.is_capture(n) and (lambda q: (q.push(n), (q.castling_rights & req) == req)[1])(p.copy(stack=False)) for n in p.legal_moves)
                if not has_q:
                    st2.record_forced_check(p, req, f"qxp_d1:{idx}:{tag}:{dname}:{m.uci()}")

    for idx, ln in enumerate((T30 / "qxp_sinks_after_routes.txt").read_text().splitlines()):
        left, right = ln.strip().split(" | ")
        tag, dname, d, s, r, bu, bv = left.split()
        d, s, r, bu, bv = int(d), int(s), int(r), int(bu), int(bv)
        tu, tl = int(tag[1]), int(tag[2])
        req = req_rights(tu, tl)
        b = build_qxp_board(tag, d, s, r, bu, bv)
        for uci in right.split():
            m = c.Move.from_uci(uci)
            p = b.copy(stack=False); p.push(m)
            # Check D2 captures & forced checks (strict superset: even includes moves closed by split_3ply/slider_5cyc!)
            for m2 in p.legal_moves:
                if p.is_capture(m2):
                    st2.record_cap(p, m2, f"qxp_d2:{idx}:{tag}:{dname}:{uci}"); continue
                if p.is_castling(m2): continue  # Explicitly proved closed in qxp_d2_oo_224.cert!
                p2 = p.copy(stack=False); p2.push(m2)
                if (p2.castling_rights & req) != req: continue
                if p2.is_check():
                    has_q = any(not p2.is_capture(n) and (lambda q: (q.push(n), (q.castling_rights & req) == req)[1])(p2.copy(stack=False)) for n in p2.legal_moves)
                    if not has_q:
                        st2.record_forced_check(p2, req, f"qxp_d2:{idx}:{tag}:{dname}:{uci}+{m2.uci()}")

    # Part 3 open: 1,066 locked_residuals_open.err
    st3 = ExitStats("T30_PART3_LOCKED1066")
    for idx, ln in enumerate((T30 / "locked_residuals_open.err").read_text().splitlines()):
        b, mode, tag, tu, tl, X, Y, dp, S_push, A, T, C, z, r, why = build_locked_board(ln.split())
        req = req_rights(tu, tl)
        for m in b.legal_moves:
            if b.is_capture(m):
                st3.record_cap(b, m, f"lck1066:{idx}:{tag}"); continue
            if b.is_castling(m): continue  # Explicitly proved closed in locked_final_oo_94.cert!
            p = b.copy(stack=False); p.push(m)
            if (p.castling_rights & req) != req: continue
            if p.is_check():
                if p.is_checkmate(): continue  # 0-castle mate on non-00 tag!
                for esc in p.legal_moves:
                    if p.is_capture(esc):
                        st3.record_cap(p, esc, f"lck1066_chk:{idx}:{tag}:{m.uci()}")
    assert st1.lose_castles == 0 and st2.lose_castles == 0 and st3.lose_castles == 0
    return st1, st2, st3


# ----------------------------------------------------------------------------
# 4. t29 (`close_83`, `close_ds_replies` 95,542, `close_ds_5000` 5,000)
# ----------------------------------------------------------------------------
def _audit_t29_ds_chunk(args):
    cn, d, rows = args
    sys.path.insert(0, str(T29))
    import close_ds_replies as cdr
    st = ExitStats(f"T29_DS_{cn}_{d}")
    for code, u, v in rows:
        b = cdr.parse_miss_board(cn, d, code, u, v)
        own = b.turn
        req_r = b.castling_rights
        for m in b.legal_moves:
            if b.is_capture(m):
                st.record_cap(b, m, f"ds1:{cn}:{d}"); continue
            p = b.copy(stack=False); p.push(m)
            if b.is_castling(m):
                opp_r = req_r & (c.BB_RANK_8 if own == c.WHITE else c.BB_RANK_1)
                if (p.castling_rights & opp_r) != opp_r: continue
                child_req = opp_r
            else:
                if p.castling_rights != req_r: continue
                child_req = req_r
            if p.is_check() and not p.is_checkmate():
                has_q = False
                for m2 in p.legal_moves:
                    if p.is_capture(m2): continue
                    q2 = p.copy(stack=False); q2.push(m2)
                    if p.is_castling(m2): continue
                    if (q2.castling_rights & child_req) == child_req:
                        has_q = True; break
                if not has_q:
                    st.record_forced_check(p, child_req, f"ds1:{cn}:{d}:{m.uci()}")
    return st


def audit_t29():
    sys.path.insert(0, str(T29))
    import close_83 as c83
    import close_ds_replies as cdr
    import close_ds_5000 as c5

    # 4a) 83 trees
    st83 = ExitStats("T29_CLOSE83")
    real = c83.load_real83()
    by_idx = defaultdict(set)
    for l in (T29 / "close83.cert").read_text().splitlines():
        idx_s, path_s, _, _ = l.split(" | ")
        by_idx[int(idx_s)].add(tuple(path_s.split()))
    for idx, (fen, tag, vc) in enumerate(real):
        b0 = c.Board(fen + " 0 1")
        certs = by_idx[idx]
        def walk83(board, req_r, path):
            if path in certs: return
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
                    st83.record_cap(board, m, f"c83:{idx}:{' '.join(path)}"); continue
                if q.is_check():
                    has_q = any(not q.is_capture(m2) and not q.is_castling(m2) and
                                (lambda q2: (q2.push(m2), (q2.castling_rights & creq) == creq)[1])(q.copy(stack=False))
                                for m2 in q.legal_moves)
                    if not has_q:
                        st83.record_forced_check(q, creq, f"c83:{idx}:{' '.join(path)}+{m.uci()}"); continue
                walk83(q, creq, path + (m.uci(),))
        walk83(b0, b0.castling_rights, ())

    # 4b) 95,542 ds_postd_v2 misses (4 workers!)
    by_grp = defaultdict(list)
    for l in (T29 / "ds_postd_v2.miss").read_text().splitlines():
        cn, d, code, u, v = l.split()
        by_grp[(cn, int(d))].append((int(code), int(u), int(v)))
    tasks = [(cn, d, rows) for (cn, d), rows in sorted(by_grp.items())]
    stds = ExitStats("T29_DS_POSTD_95542_AND_5000")
    with ProcessPoolExecutor(max_workers=4) as ex:
        for sub in ex.map(_audit_t29_ds_chunk, tasks):
            stds.merge(sub)

    # 4c) 5,000 gaps (D2..D3)
    wits = defaultdict(set)
    for l in (T29 / "close_ds_5000.cert").read_text().splitlines():
        p_id, path_s, _, _ = l.split(" | ")
        wits[p_id].add(tuple(path_s.split()))
    for l in (T29 / "ds_postd_v2.gap").read_text().splitlines():
        p = l.split()
        cn, d, code, u, v, mv_uci = p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), p[5]
        p_id = f"{cn} {d} {code} {u} {v}"
        parent = cdr.parse_miss_board(cn, d, code, u, v)
        m1 = c.Move.from_uci(mv_uci)
        b1 = parent.copy(stack=False); b1.push(m1)
        req1 = parent.castling_rights & (c.BB_RANK_8 if parent.turn == c.WHITE else c.BB_RANK_1) if parent.is_castling(m1) else parent.castling_rights

        def walk5k(board, req_r, path):
            if path in wits[p_id]: return
            if c5.is_forced_3cap(board, req_r):
                stds.record_forced_check(board, req_r, f"ds5k:{p_id}:{' '.join(path)}"); return
            for m in board.legal_moves:
                if board.is_capture(m):
                    stds.record_cap(board, m, f"ds5k:{p_id}:{' '.join(path)}"); continue
                q = board.copy(stack=False); q.push(m)
                if board.is_castling(m):
                    opp_r = req_r & (c.BB_RANK_8 if board.turn == c.WHITE else c.BB_RANK_1)
                    if (q.castling_rights & opp_r) != opp_r: continue
                    creq = opp_r
                else:
                    if (q.castling_rights & req_r) != req_r: continue
                    creq = req_r
                if q.is_check() and not q.is_checkmate() and c5.is_forced_3cap(q, creq):
                    stds.record_forced_check(q, creq, f"ds5k:{p_id}:{' '.join(path)}+{m.uci()}"); continue
                walk5k(q, creq, path + (m.uci(),))
        walk5k(b1, req1, (mv_uci,))

    assert st83.lose_castles == 0 and stds.lose_castles == 0
    return st83, stds


# ----------------------------------------------------------------------------
# 5. Archived Checkmate-47 (`verify6.py`: 7 forced + 42 pre42 + 27 chks) + `sol30rook` (3 residual rook branches)
# ----------------------------------------------------------------------------
def audit_c47_and_rook():
    st = ExitStats("C47_PRE42_FORCED7_AND_ROOK3")
    H_C47 = [56, 63, 0, 7]
    def res_c47(t):
        return sum(1 << h for j, h in enumerate(H_C47) if int(t[j // 2]) == 1 + j % 2)
    def board_c47(t, x, y, r, k, u, v):
        a = c.Board()
        a.castling_rights = res_c47(t); a.turn = bool(k)
        for i in (1, 6, 57, 62): a.remove_piece_at(i)
        def mv(i, j):
            assert not a.piece_at(j)
            p = a.remove_piece_at(i); assert p; a.set_piece_at(j, p)
        mv(48 + x % 8, y); mv(8 + y % 8, 16 + x % 8)
        for j, h in enumerate(H_C47):
            d = r // 5**j % 5
            if d >= 2: mv(h ^ 8, h ^ 16)
            if d & 1: mv(h, h ^ 1)
            if d == 4: mv(h, h ^ 8)
        for j, h in enumerate([53, 13]):
            if r // 625 >> j & 1: mv(h, h ^ 24)
        a.set_piece_at(u, c.Piece(2, False))
        a.set_piece_at(v, c.Piece(2, True))
        assert a.is_valid() and not a.is_check()
        return a

    # 5a) 42 pre42 parents from stage3/c47_cold2.txt: ALL D1 captures + ALL 27 forced-check captures!
    pre42_cnt = 0
    chk27_cnt = 0
    for k in sorted((S3 / "c47_cold2.txt").read_text().splitlines()):
        t, *w = k.split(); x, y, r, turn, u, v = map(int, w)
        if turn or x == 49: continue
        b = board_c47(t, x, y, r, turn, u, v)
        pre42_cnt += 1
        req = b.castling_rights
        for m in b.legal_moves:
            if b.is_capture(m):
                st.record_cap(b, m, f"c47_pre42:{k}"); continue
            if b.is_castling(m):
                st.lose_castles += 1; continue
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != req: continue
            if q.is_check() and not q.is_checkmate() and all(q.is_capture(n) for n in q.legal_moves):
                chk27_cnt += 1
                st.record_forced_check(q, req, f"c47_pre42_chk:{k}:{m.uci()}")
    assert pre42_cnt == 42 and chk27_cnt == 27, (pre42_cnt, chk27_cnt)

    # 5b) 7 forced checks in victim() of verify6.py (variants from pairs/proof.py + late from wave4/late)
    f7_cnt = 0
    def check_victim(i, t, x, y, b, m):
        nonlocal f7_cnt
        dst = m.to_square
        if dst < 16: return
        a = b.copy(stack=False); a.push(m)
        if a.is_check() and not a.is_checkmate() and all(
            a.is_capture(n) or (a.piece_type_at(n.from_square) == 6 and t[1] != '0') for n in a.legal_moves
        ):
            f7_cnt += 1
            st.record_forced_check(a, a.castling_rights, f"c47_forced7:{i}:{t}:{m.uci()}")

    # Check variants (pairs/proof.py)
    TS = FD / "Checkmate-Three-Steps"
    old_cwd = os.getcwd()
    os.chdir(TS / "pairs")
    sys.path.insert(0, str(TS / "Checkmate-30-Proof/pawn31"))
    sys.path.insert(0, str(TS / "pairs"))
    import proof as pr
    covered_p = pr.read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])
    for i, (t, x, y, b0) in enumerate(pr.rows):
        for mm in b0.legal_moves:
            if b0.is_capture(mm): continue
            q = pr.step(b0, mm)
            if not q or (i, mm.uci()) in covered_p: continue
            for n in q.generate_legal_captures():
                if q.piece_type_at(n.to_square) == c.PAWN and n.to_square % 8 == y % 8 and q.turn == False:
                    check_victim(i, t, x, y, q, n)
    os.chdir(old_cwd)

    # Check late (wave4/late)
    sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t38_domino_29_27")
    import stage1_audit_and_recount as s1
    li = 0
    for f in sorted((FD / "wave4/late").glob("*.vleft")):
        for l in f.read_text().splitlines():
            t, *w = l.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
            b = s1.decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                if b.piece_type_at(m.to_square) == c.PAWN and m.to_square % 8 == y % 8 and b.turn == False:
                    check_victim(li + 2000, t, x, y, b, m)
            li += 1
    assert f7_cnt == 7, f7_cnt

    # 5c) sol30rook 3 residual branches
    sys.path.insert(0, str(FD / "solcap30"))
    import inventory as sc_inv
    rook_res = {(27, 'b8a8'), (28, 'b8a8'), (29, 'a7a8')}
    r_seen = 0
    r_chk = 0
    for branch, before, after in sc_inv.interruptions():
        if branch not in rook_res: continue
        r_seen += 1
        req = after.castling_rights
        for m in after.legal_moves:
            if after.is_capture(m):
                st.record_cap(after, m, f"sol30rook:{branch}"); continue
            if after.is_castling(m):
                st.lose_castles += 1; continue
            q = after.copy(stack=False); q.push(m)
            if q.castling_rights != req: continue
            if q.is_check():
                r_chk += 1
                st.record_forced_check(q, req, f"sol30rook_chk:{branch}:{m.uci()}")
    assert r_seen == 3 and r_chk == 3 and st.lose_castles == 0
    return st


# ----------------------------------------------------------------------------
# 6. t03 + t04 + t07 forced3 re-audit with exact signature export
# ----------------------------------------------------------------------------
def audit_t03_t04_t07():
    sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t38_domino_29_27")
    import stage1_audit_and_recount as s1

    st = ExitStats("T03_T04_T07_FORCED3")
    # t03: 48 Nxf3+/Nxf6+ configs
    for x_sq, y_sq, name in [(c.A7, c.B6, "a7xb6"), (c.H7, c.G6, "h7xg6"),
                             (c.F7, c.E6, "f7xe6"), (c.F7, c.G6, "f7xg6")]:
        for vic_sq, vic_col in [(c.F3, c.WHITE), (c.F6, c.BLACK)]:
            if x_sq == c.F7 and vic_sq == c.F6: continue
            for tag in s1.TAGS:
                tU, tL = int(tag[0]), int(tag[1])
                if x_sq == c.F7 and tU == 0: continue
                if vic_col == c.WHITE and tL == 0: continue
                if vic_col == c.BLACK and tU == 0: continue
                b = c.Board()
                for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
                b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
                f_home = c.F2 if vic_col == c.WHITE else c.F7
                b.remove_piece_at(f_home)
                b.set_piece_at(vic_sq, c.Piece(c.KNIGHT, not vic_col))
                other_opts = [0, 1] if ((vic_col == c.WHITE and tU != 0 and x_sq != c.F7) or
                                        (vic_col == c.BLACK and tL != 0)) else [0]
                for other_f in other_opts:
                    bb = b.copy(stack=False)
                    if other_f:
                        if vic_col == c.WHITE: bb.set_piece_at(c.F6, bb.remove_piece_at(c.F7))
                        else: bb.set_piece_at(c.F3, bb.remove_piece_at(c.F2))
                    bb.castling_rights = s1.reservation(tag)
                    bb.turn = vic_col
                    st.record_forced_check(bb, bb.castling_rights, f"t03:{name}:{tag}", expect_29=False)

    # t04: 9,457 forced3 branches in wave4/late
    f3_cnt = 0
    for tag in s1.TAGS:
        for line in (s1.LATE_DIR / f"{tag}.vleft").read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2)
            x, y, d, r, u, v = map(int, w)
            b = s1.decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights: continue
                nb0, lp0, _ = s1.blocked_signature(a)
                if lp0 != 13: continue
                if s1.is_forced3(a):
                    f3_cnt += 1
                    st.record_forced_check(a, a.castling_rights, f"t04:{tag}:{m.uci()}")
    assert f3_cnt == 9457

    # t07: 2,740 ipred_on_chk2740
    for idx, l in enumerate((T07 / "ipred_on_chk2740.txt").read_text().splitlines()):
        fen, meta = l.split(" | ")
        b = c.Board(fen + " 0 1")
        st.record_forced_check(b, b.castling_rights, f"t07_chk:{idx}")
    assert st.lose_castles == 0
    return st


def main():
    t0 = time.time()
    sig_lines = []

    all_stats = []
    for fn in (audit_t31, audit_t32, audit_c47_and_rook, audit_t03_t04_t07):
        res = fn()
        res.report(sig_lines)
        all_stats.append(res)

    for res in audit_t30_py():
        res.report(sig_lines)
        all_stats.append(res)

    for res in audit_t29():
        res.report(sig_lines)
        all_stats.append(res)

    (S3 / "sigs_py_tracks.txt").write_text("\n".join(sig_lines) + "\n")
    # Also save ALL nb<=4 and (nb=5, lp=10) hits to a detailed file for inspection!
    detail = []
    for st in all_stats:
        for item in st.low_nb4:
            detail.append(f"LOW_NB4 | {st.label} | nb={item[0]} lp={item[1]} | {item[2]} | mv={item[3]} | pxp={item[4]} ep={item[5]} | {item[6]} | {item[7]}")
        for item in st.nb5_lp10:
            detail.append(f"NB5_LP10 | {st.label} | nb={item[0]} lp={item[1]} | {item[2]} | mv={item[3]} | pxp={item[4]} ep={item[5]} | {item[6]} | {item[7]}")
    (S3 / "py_low_and_510_hits.txt").write_text("\n".join(detail) + ("\n" if detail else ""))

    g_min_nb = min(s.min_nb for s in all_stats)
    g_min_lp = min(s.min_lp for s in all_stats)
    tot_caps = sum(s.total_caps for s in all_stats)
    tot_low4 = sum(len(s.low_nb4) for s in all_stats)
    tot_510 = sum(len(s.nb5_lp10) for s in all_stats)
    print(f"\n========================================================================")
    print(f"ALL PYTHON TRACKS AUDITED in {time.time()-t0:.2f}s!")
    print(f"  total_caps={tot_caps:,d} | global min_nb={g_min_nb} | global min_lp={g_min_lp}")
    print(f"  LOW_NB(<=4) hits={tot_low4} | NB5_LP10 hits={tot_510}")
    print(f"========================================================================")

if __name__ == "__main__":
    main()
