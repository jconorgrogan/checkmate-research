#!/usr/bin/env python3
"""
Extract ALL post-D nb=5 (lp >= 11) exits from the 3 Python tracks that emit nb=5:
  - C47_PRE42 (30)
  - T31 (237)
  - T32_LPXN1715 (948)
Strictly read-only on upstream tracks!
"""
assert __debug__, "Must run Python WITHOUT -O!"
import os
import sys
from pathlib import Path
import chess as c

P5 = Path("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4")
S3 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3")
T31 = Path("/Users/computer/checkmate-work/tracks/t31_14to16_interruptions")
T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
C47 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47")
FD = C47 / "Checkmate-31-Equality/Checkmate-Four-Diagonals"

def cr_to_clean_mask(cr: int) -> int:
    m = 0
    if cr & c.BB_H1: m |= 1  # CR_WK
    if cr & c.BB_A1: m |= 2  # CR_WQ
    if cr & c.BB_H8: m |= 4  # CR_BK
    if cr & c.BB_A8: m |= 8  # CR_BQ
    return m

def pawn_sig(b: c.Board):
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
        nb += 1; lp += tot; bm |= (1 << f)
        if tot == 3: tm |= (1 << f)
        if tot >= 4: qm |= (1 << f)
        if lw == 1: ws |= (1 << f)
        if lb == 1: bs |= (1 << f)
    return (nb, lp, bm, tm, qm, ws, bs)

def emit_row(rows, label, b: c.Board, m: c.Move, req: int, ctx: str):
    q = b.copy(stack=False)
    q.push(m)
    assert q.occupied.bit_count() == 29
    sig = pawn_sig(q)
    nb, lp, bm, tm, qm, ws, bs = sig
    if nb == 5 and lp >= 11:
        rows.append(
            f"{label}|{nb}|{lp}|{bm}|{tm}|{qm}|{ws}|{bs}|"
            f"{cr_to_clean_mask(req)}|{cr_to_clean_mask(q.castling_rights)}|"
            f"{1 if q.is_check() else 0}|{1 if q.has_legal_en_passant() else 0}|"
            f"{m.uci()}|{ctx}|{b.fen()}|{q.fen()}"
        )

def emit_fc(rows, label, q: c.Board, req: int, ctx: str):
    assert q.is_check() and not q.is_checkmate()
    for mr in q.legal_moves:
        qr = q.copy(stack=False); qr.push(mr)
        if q.is_castling(mr): continue
        if (qr.castling_rights & req) != req: continue
        assert q.is_capture(mr)
        emit_row(rows, label, q, mr, req, ctx + "+chk:" + mr.uci())

def extract_t31(rows):
    CERTS = T31 / "certs"
    for idx, pfen in enumerate((CERTS / "oxp35_parents.txt").read_text().splitlines()):
        b = c.Board(pfen + " 0 1")
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                emit_row(rows, "T31_OXP35_AND_B2PXN165", b, m1, req, f"oxp35:{idx}:d1"); continue
            if b.is_castling(m1): continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                emit_fc(rows, "T31_OXP35_AND_B2PXN165", q1, req, f"oxp35:{idx}:d1:{m1.uci()}"); continue
            if m1.uci() not in ("a2a3", "f2f3", "h2h3", "a3a4", "h3h4"):
                if q1.has_legal_en_passant():
                    for em in q1.legal_moves:
                        if q1.is_en_passant(em):
                            emit_row(rows, "T31_OXP35_AND_B2PXN165", q1, em, req, f"oxp35:{idx}:d1_ep:{m1.uci()}")
            else:
                for m2 in q1.legal_moves:
                    if q1.is_capture(m2):
                        emit_row(rows, "T31_OXP35_AND_B2PXN165", q1, m2, req, f"oxp35:{idx}:d2:{m1.uci()}"); continue
                    if q1.is_castling(m2): continue
                    q2 = q1.copy(stack=False); q2.push(m2)
                    if (q2.castling_rights & req) != req: continue
                    if q2.has_legal_en_passant():
                        for em in q2.legal_moves:
                            if q2.is_en_passant(em):
                                emit_row(rows, "T31_OXP35_AND_B2PXN165", q2, em, req, f"oxp35:{idx}:d2_ep:{m1.uci()}+{m2.uci()}")

    for idx, pfen in enumerate((CERTS / "b2_pxn165_parents.txt").read_text().splitlines()):
        b = c.Board(pfen + " 0 1")
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                emit_row(rows, "T31_OXP35_AND_B2PXN165", b, m1, req, f"pxn165:{idx}:d1"); continue
            if b.is_castling(m1): continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                emit_fc(rows, "T31_OXP35_AND_B2PXN165", q1, req, f"pxn165:{idx}:d1:{m1.uci()}"); continue
            if q1.has_legal_en_passant():
                for em in q1.legal_moves:
                    if q1.is_en_passant(em):
                        emit_row(rows, "T31_OXP35_AND_B2PXN165", q1, em, req, f"pxn165:{idx}:d1_ep:{m1.uci()}")

def extract_t32(rows):
    sys.path.insert(0, str(T32))
    import close_lpxn_1715 as clp
    for idx, l in enumerate(ln for ln in (T32 / "rev_lpxn.err").read_text().splitlines() if ln.startswith("MISS_LPXN ")):
        _, diag, tag, xs, ys, zs, ws, zss, rs, us, vs = l.split()
        X, Y, Z, W, z_stepped, r, u, v = map(int, (xs, ys, zs, ws, zss, rs, us, vs))
        bd = clp.decode_lpxn(tag, X, Y, Z, W, z_stepped, r, u, v)
        res = bd.castling_rights
        for m in bd.legal_moves:
            if bd.is_capture(m):
                emit_row(rows, "T32_LPXN1715_OXN720_2C", bd, m, res, f"lpxn:{idx}:{diag}:{tag}"); continue
            if bd.is_castling(m): continue
            q = bd.copy(stack=False); q.push(m)
            if q.castling_rights != res: continue
            if q.is_check():
                has_q = any(not q.is_capture(nm) and (lambda qq: (qq.push(nm), qq.castling_rights == res)[1])(q.copy(stack=False)) for nm in q.legal_moves)
                if not has_q:
                    emit_fc(rows, "T32_LPXN1715_OXN720_2C", q, res, f"lpxn:{idx}:{diag}:{tag}:{m.uci()}")

def extract_c47(rows):
    H_C47 = [56, 63, 0, 7]
    def res_c47(t):
        return sum(1 << h for j, h in enumerate(H_C47) if int(t[j // 2]) == 1 + j % 2)
    def board_c47(t, x, y, r, k, u, v):
        a = c.Board()
        a.castling_rights = res_c47(t); a.turn = bool(k)
        for i in (1, 6, 57, 62): a.remove_piece_at(i)
        def mv(i, j):
            p = a.remove_piece_at(i); a.set_piece_at(j, p)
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
        return a

    for k in sorted((S3 / "c47_cold2.txt").read_text().splitlines()):
        t, *w = k.split(); x, y, r, turn, u, v = map(int, w)
        if turn or x == 49: continue
        b = board_c47(t, x, y, r, turn, u, v)
        req = b.castling_rights
        for m in b.legal_moves:
            if b.is_capture(m):
                emit_row(rows, "C47_PRE42_FORCED7_AND_ROOK3", b, m, req, f"c47_pre42:{k}"); continue
            if b.is_castling(m): continue
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != req: continue
            if q.is_check() and not q.is_checkmate() and all(q.is_capture(n) for n in q.legal_moves):
                emit_fc(rows, "C47_PRE42_FORCED7_AND_ROOK3", q, req, f"c47_pre42_chk:{k}:{m.uci()}")

def main():
    rows = []
    extract_c47(rows)
    n_c47 = len(rows)
    extract_t31(rows)
    n_t31 = len(rows) - n_c47
    extract_t32(rows)
    n_t32 = len(rows) - n_c47 - n_t31
    assert n_c47 == 30, n_c47
    assert n_t31 == 237, n_t31
    assert n_t32 == 948, n_t32
    (P5 / "exits_py.txt").write_text("\n".join(rows) + "\n")
    print(f"DUMPED PY nb5 rows: C47={n_c47}, T31={n_t31}, T32={n_t32}, total={len(rows)}")

if __name__ == "__main__":
    main()
