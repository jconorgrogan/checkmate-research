"""
Close the remaining 175 open D1 boards from the 259 non-double-home targets:
  - Step 1: Re-run D1 with Fix A (pawn-unlocked Bf8/Bc8/Qd1 gadgets) -> closes e7e6/d7d6/g7g6 immediately!
  - Step 2: Expand remaining open D1 boards to D2 (White moves, verifying nb >= 5 on all captures & checks)
            and solve with Fix A (White double pushes + Bc1/Bf1/Qd1 gadgets + Nh8-g6 escape!).
"""
import json, subprocess, time, sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
sys.path.insert(0, str(T38))
import inspect_survivors as ins
import close_r29_34_vampires as cr

H = [56, 63, 0, 7]


def encode_vamp_ext(pid, x, y, B, Z, q):
    rmask = 0
    for j, h in enumerate(H):
        if q.castling_rights & (1 << h): rmask |= (1 << j)
    if q.piece_at(y) == c.Piece(c.PAWN, c.BLACK): y_dst = y
    elif q.piece_at(y - 8) == c.Piece(c.PAWN, c.BLACK): y_dst = y - 8
    else: raise AssertionError(f"cap1 missing {q.fen()}")
    if q.piece_at(Z) == c.Piece(c.PAWN, c.WHITE): z_dst = Z
    elif q.piece_at(Z + 8) == c.Piece(c.PAWN, c.WHITE): z_dst = Z + 8
    elif q.piece_at(Z + 16) == c.Piece(c.PAWN, c.WHITE): z_dst = Z + 16
    elif q.piece_at(Z + 24) == c.Piece(c.PAWN, c.WHITE): z_dst = Z + 24
    else: raise AssertionError(f"cap2 missing {q.fen()}")

    eb_home = -1; eb_dst = -1; eb_rw = -1; eb_rmid = -1
    if x == 50 and q.piece_at(c.E8) != c.Piece(c.KING, c.BLACK) and q.piece_at(c.D8) != c.Piece(c.QUEEN, c.BLACK):
        # Special dual displacement: Qd8->q_sq (encoded via eb_rmid=q_sq) + Ke8->k_sq (eb)
        eb_home = c.E8; eb_dst = next(iter(q.pieces(c.KING, c.BLACK))); eb_rmid = next(iter(q.pieces(c.QUEEN, c.BLACK)))
    else:
        for sq, pt, col in [(c.C8, c.BISHOP, c.BLACK), (c.F8, c.BISHOP, c.BLACK), (c.D8, c.QUEEN, c.BLACK),
                            (c.E8, c.KING, c.BLACK), (c.D1, c.QUEEN, c.WHITE)]:
            if q.piece_at(sq) != c.Piece(pt, col):
                assert eb_home == -1, f"Two pieces moved in {q.fen()}"
                eb_home = sq
                if pt == c.BISHOP:
                    want_col = ((sq // 8) ^ (sq % 8)) & 1
                    eb_dst = next(s for s in q.pieces(c.BISHOP, col) if (((s // 8) ^ (s % 8)) & 1) == want_col)
                else:
                    eb_dst = next(iter(q.pieces(pt, col)))

    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if q.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif q.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif q.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        elif j == 0:
            assert eb_home == -1
            rem_r = [s for s in q.pieces(c.ROOK, c.BLACK) if s not in {c.H8, c.G8, c.H7}]
            assert len(rem_r) == 1
            eb_home = c.A8; eb_dst = rem_r[0]; eb_rw = 0; eb_rmid = c.B8
            rpos.append(0)
        elif j == 1:
            assert eb_home == -1
            rem_r = [s for s in q.pieces(c.ROOK, c.BLACK) if s not in {c.A8, c.B8, c.A7}]
            assert len(rem_r) == 1
            eb_home = c.H8; eb_dst = rem_r[0]; eb_rw = 1; eb_rmid = c.G8
            rpos.append(0)
        else:
            raise AssertionError(f"White rook {j} missing in {q.fen()}")

    u1 = next(iter(q.pieces(c.KNIGHT, c.BLACK)))
    v1 = next(iter(q.pieces(c.KNIGHT, c.WHITE)))
    pawns = []
    for sq in sorted(q.pieces(c.PAWN, c.BLACK)):
        if sq // 8 != 6 and sq != y_dst:
            hm = 48 + sq % 8
            mid = hm - 8 if (hm - sq == 16) else -1
            pawns.append((0, hm, mid, sq))
    for sq in sorted(q.pieces(c.PAWN, c.WHITE)):
        if sq // 8 != 1 and sq != z_dst:
            hm = 8 + sq % 8
            mid = hm + 8 if (sq - hm == 16) else -1
            pawns.append((1, hm, mid, sq))
    assert len(pawns) <= 7
    parts = [pid, x, y, y_dst, B, Z, z_dst, rmask, eb_home, eb_dst, eb_rw, eb_rmid,
             int(q.turn), *rpos, u1, v1, len(pawns)]
    for col, hm, mid, dst in pawns:
        parts.extend([col, hm, mid, dst])
    return " ".join(map(str, parts))


def run_batch_ext(entries):
    inp = "\n".join(encode_vamp_ext(i, x, y, B, Z, q) for i, (x, y, B, Z, q) in enumerate(entries)) + "\n"
    proc = subprocess.run([str(T38 / "astar_2cap_vampire")], input=inp, text=True, capture_output=True, check=True)
    print("  solver stderr:", proc.stderr.strip())
    res = {}
    for line in proc.stdout.splitlines():
        toks = line.split()
        pid, wt, status = int(toks[0]), int(toks[1]), toks[2]
        res[(pid, wt)] = toks[4:] if status == "OK" else None
    return res


def main():
    t0 = time.time()
    certs_prev = (T38 / "certs_non_dh_259.txt").read_text().splitlines()
    d1_prev_ok = set((t[1], int(t[2]), int(t[3])) for l in certs_prev for t in [l.split()] if t[0] == "D1")
    fails = json.loads((T38 / "fails_591.json").read_text())
    targets = [it for it in fails if not it["r29"] and (it["src"] == "III_preD_miss31" or it["shape"][1] not in ("af", "ah"))]

    rem_d1 = []
    seen = set()
    for it in targets:
        b = c.Board(it["fen"] + " w - - 0 1")
        b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
        m2 = c.Move.from_uci(it["cap"])
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights or b.is_capture(m) or q.is_check(): continue
            k = (q.board_fen(), int(q.turn), q.castling_rights)
            if k not in seen:
                seen.add(k)
                if k not in d1_prev_ok:
                    rem_d1.append((it["x"], it["y"], m2.from_square, m2.to_square, q))
    assert len(rem_d1) == 175, len(rem_d1)

    print(f"Step 1: Re-running {len(rem_d1)} open D1 boards with Fix A...")
    res1 = run_batch_ext(rem_d1)
    certs_out = []
    open_d1 = []
    for i, (x, y, B, Z, q) in enumerate(rem_d1):
        m0, m1 = res1[(i, 0)], res1[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, q.board_fen(), int(q.turn), q.castling_rights)
            cr.verify_game(1, m1, q.board_fen(), int(q.turn), q.castling_rights)
            certs_out.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d1.append((x, y, B, Z, q))
    print(f"  Step 1 closed: {len(rem_d1) - len(open_d1)} / {len(rem_d1)} | Still open D1: {len(open_d1)}")
    print("  Open D1 by (x, y, B, Z):", Counter((x, y, B, Z) for x, y, B, Z, q in open_d1))

    # Step 2: Expand remaining open_d1 to Depth 2!
    d2_entries = []
    d2_map = {}
    d2_caps = 0; d2_f3 = 0
    for x, y, B, Z, q in open_d1:
        for n in q.legal_moves:
            qq = q.copy(stack=False); qq.push(n)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(n):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D2 cap nb<5: {q.fen()} {n.uci()}"
                d2_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5
                        d2_f3 += 1
                    else:
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d2_map:
                            d2_map[k] = len(d2_entries)
                            d2_entries.append((x, y, B, Z, qr))
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d2_map:
                    d2_map[k] = len(d2_entries)
                    d2_entries.append((x, y, B, Z, qq))

    print(f"Step 2: {len(open_d1)} open D1 -> {d2_caps} D2 caps (nb>=5), {d2_f3} chk-caps (nb>=5), {len(d2_entries)} DISTINCT quiet D2 boards!")
    res2 = run_batch_ext(d2_entries) if d2_entries else {}
    d2_fails = []
    for i, (x, y, B, Z, qq) in enumerate(d2_entries):
        m0, m1 = res2[(i, 0)], res2[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, qq.board_fen(), int(qq.turn), qq.castling_rights)
            cr.verify_game(1, m1, qq.board_fen(), int(qq.turn), qq.castling_rights)
            certs_out.append(f"D2 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D2 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 1 {' '.join(m1)}")
        else:
            d2_fails.append((i, x, y, B, Z, m0 is not None, m1 is not None, qq.fen()))
    print(f"  Step 2 closed: {len(d2_entries) - len(d2_fails)} / {len(d2_entries)} | Fails: {len(d2_fails)} (elapsed {time.time()-t0:.2f}s)")
    print("  D2 fails by (x, y, B, Z):", Counter((x, y, B, Z) for _, x, y, B, Z, _, _, _ in d2_fails))
    for f in d2_fails[:20]:
        print("    FAIL:", f)
    (T38 / "certs_non_dh_175_ext.txt").write_text("\n".join(certs_out) + "\n")
    (T38 / "fails_non_dh_d2.json").write_text(json.dumps(d2_fails, indent=1))


if __name__ == "__main__":
    main()
