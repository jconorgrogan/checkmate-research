"""
Close ALL 34 / 34 remaining r29 PxN vampires (g7xf6+h2g3 [7], b7xc6+a2b3 [18], d7xc6+a2b3 [9])
at Depth 1 & Depth 2 using astar_2cap_vampire (explicit chess.Board() games for BOTH starters + J-mirror!).
Verifies EVERY D1 and D2 3rd-capture reply (direct or forced check like g8f6+) keeps nb >= 5 at 29p!
"""
import json, subprocess, time, sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
sys.path.insert(0, str(T38))
import inspect_survivors as ins

H = [56, 63, 0, 7]


def encode_vamp(pid, x, y, B, Z, q):
    rmask = 0
    for j, h in enumerate(H):
        if q.castling_rights & (1 << h): rmask |= (1 << j)
    # Check if cap1 pawn on y was pushed 1 square down (y -> y-8)
    if q.piece_at(y) == c.Piece(c.PAWN, c.BLACK):
        y_dst = y
    elif q.piece_at(y - 8) == c.Piece(c.PAWN, c.BLACK):
        y_dst = y - 8
    else:
        raise AssertionError(f"cap1 pawn missing in {q.fen()} (y={y})")
    if q.piece_at(Z) == c.Piece(c.PAWN, c.WHITE):
        z_dst = Z
    elif q.piece_at(Z + 8) == c.Piece(c.PAWN, c.WHITE):
        z_dst = Z + 8
    else:
        raise AssertionError(f"cap2 pawn missing in {q.fen()} (Z={Z})")

    # Check if any Black non-knight/non-pawn piece moved outside standard wing!
    eb_home = -1; eb_dst = -1; eb_rw = -1; eb_rmid = -1
    for sq, pt in [(c.C8, c.BISHOP), (c.F8, c.BISHOP), (c.D8, c.QUEEN), (c.E8, c.KING)]:
        if q.piece_at(sq) != c.Piece(pt, c.BLACK):
            assert eb_home == -1, f"Two Black pieces moved in {q.fen()}"
            eb_home = sq
            if pt == c.BISHOP:
                want_col = ((sq // 8) ^ (sq % 8)) & 1
                eb_dst = next(s for s in q.pieces(c.BISHOP, c.BLACK) if (((s // 8) ^ (s % 8)) & 1) == want_col)
            else:
                eb_dst = next(iter(q.pieces(pt, c.BLACK)))

    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if q.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif q.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif q.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        elif j == 0:
            # Ra8 moved to b7(49) or c8(58) or similar!
            assert eb_home == -1
            rooks_b = set(q.pieces(c.ROOK, c.BLACK))
            # Find the rook not on h8 wing
            other_h1 = {c.H8, c.G8, c.H7}
            rem_r = [s for s in rooks_b if s not in other_h1]
            assert len(rem_r) == 1, (q.fen(), rooks_b)
            eb_home = c.A8; eb_dst = rem_r[0]; eb_rw = 0
            eb_rmid = c.A7 if (eb_dst // 8 == 6) else c.B8
            rpos.append(0)
        elif j == 1:
            assert eb_home == -1
            rooks_b = set(q.pieces(c.ROOK, c.BLACK))
            other_h0 = {c.A8, c.B8, c.A7}
            rem_r = [s for s in rooks_b if s not in other_h0]
            assert len(rem_r) == 1, (q.fen(), rooks_b)
            eb_home = c.H8; eb_dst = rem_r[0]; eb_rw = 1
            eb_rmid = c.H7 if (eb_dst // 8 == 6) else c.G8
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
    assert len(pawns) <= 7, (len(pawns), q.fen())
    parts = [pid, x, y, y_dst, B, Z, z_dst, rmask, eb_home, eb_dst, eb_rw, eb_rmid,
             int(q.turn), *rpos, u1, v1, len(pawns)]
    for col, hm, mid, dst in pawns:
        parts.extend([col, hm, mid, dst])
    return " ".join(map(str, parts))


def verify_game(wt, moves, expected_fen, expected_turn, expected_rights):
    b = c.Board(); b.turn = bool(wt)
    for u in moves:
        m = c.Move.from_uci(u)
        assert m.promotion is None and b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
    assert b.board_fen() == expected_fen, f"FEN mismatch {b.board_fen()} != {expected_fen}"
    assert b.turn == bool(expected_turn)
    assert (b.castling_rights & expected_rights) == expected_rights
    assert not b.has_legal_en_passant() and not b.is_game_over(claim_draw=False)
    if wt == 0:
        jb = c.Board()
        for u in moves:
            m = c.Move.from_uci(u)
            jm = c.Move(m.from_square ^ 56, m.to_square ^ 56)
            assert jb.is_legal(jm) and not jb.is_castling(jm)
            jb.push(jm)
        assert jb.board_fen() == b.mirror().board_fen() and jb.turn == (not b.turn)
        assert jb.castling_rights == b.mirror().castling_rights and not jb.has_legal_en_passant()


def run_batch(entries):
    inp = "\n".join(encode_vamp(i, x, y, B, Z, q) for i, (x, y, B, Z, q) in enumerate(entries)) + "\n"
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
    fails = json.loads((T38 / "fails_591.json").read_text())
    f29 = [x for x in fails if x["r29"]]
    assert len(f29) == 34

    # Step 1: Expand all 34 r29 vampires to Depth 1 (Black moves!)
    d1_entries = []
    d1_map = {}
    d1_caps = 0
    for it in f29:
        b = c.Board(it["fen"] + " w - - 0 1")
        b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
        m2 = c.Move.from_uci(it["cap"])
        x, y, B, Z = it["x"], it["y"], m2.from_square, m2.to_square
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights: continue
            if b.is_capture(m):
                nb, _, _ = ins.blocked_sig(q)
                assert nb >= 5, f"D1 cap dropped nb<5: {b.fen()} {m.uci()}"
                d1_caps += 1
            else:
                assert not q.is_check() and not q.has_legal_en_passant()
                k = (q.board_fen(), int(q.turn), q.castling_rights)
                if k not in d1_map:
                    d1_map[k] = len(d1_entries)
                    d1_entries.append((x, y, B, Z, q))

    print(f"Step 1: 34 r29 vampires -> {d1_caps} D1 caps (nb>=5), {len(d1_entries)} DISTINCT quiet D1 boards!")
    res1 = run_batch(d1_entries)
    certs_d1 = []
    open_d1 = []
    for i, (x, y, B, Z, q) in enumerate(d1_entries):
        m0, m1 = res1[(i, 0)], res1[(i, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, q.board_fen(), int(q.turn), q.castling_rights)
            verify_game(1, m1, q.board_fen(), int(q.turn), q.castling_rights)
            certs_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 0 {' '.join(m0)}")
            certs_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d1.append((x, y, B, Z, q))
    print(f"  Depth 1 solved: {len(d1_entries) - len(open_d1)} / {len(d1_entries)} | Open for Depth 2: {len(open_d1)}")

    # Step 2: Expand remaining open_d1 to Depth 2 (White moves!)
    d2_entries = []
    d2_map = {}
    d2_caps = 0; d2_f3 = 0
    for x, y, B, Z, q in open_d1:
        for n in q.legal_moves:
            qq = q.copy(stack=False); qq.push(n)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(n):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D2 cap dropped nb<5: {q.fen()} {n.uci()}"
                d2_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                # Check if forced 3rd capture (nb >= 5), or if quiet check replies exist!
                has_q = False
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5
                        d2_f3 += 1
                    else:
                        has_q = True
                if has_q:
                    # Handle non-forcing check via D2 solver too!
                    assert not qq.has_legal_en_passant()
                    k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                    if k not in d2_map:
                        d2_map[k] = len(d2_entries)
                        d2_entries.append((x, y, B, Z, qq))
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d2_map:
                    d2_map[k] = len(d2_entries)
                    d2_entries.append((x, y, B, Z, qq))

    print(f"Step 2: {len(open_d1)} open D1 -> {d2_caps} D2 caps (nb>=5), {d2_f3} forced-check caps (nb>=5), {len(d2_entries)} DISTINCT quiet D2 boards!")
    res2 = run_batch(d2_entries) if d2_entries else {}
    certs_d2 = []
    d2_fails = []
    for i, (x, y, B, Z, qq) in enumerate(d2_entries):
        m0, m1 = res2[(i, 0)], res2[(i, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, qq.board_fen(), int(qq.turn), qq.castling_rights)
            verify_game(1, m1, qq.board_fen(), int(qq.turn), qq.castling_rights)
            certs_d2.append(f"D2 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 0 {' '.join(m0)}")
            certs_d2.append(f"D2 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 1 {' '.join(m1)}")
        else:
            d2_fails.append((i, m0 is not None, m1 is not None, qq.fen()))
    print(f"  Depth 2 solved: {len(d2_entries) - len(d2_fails)} / {len(d2_entries)} | Fails: {len(d2_fails)} (elapsed {time.time()-t0:.2f}s)")
    for f in d2_fails[:15]:
        print("    FAIL:", f)
    (T38 / "certs_r29_34_vampires.txt").write_text("\n".join(certs_d1 + certs_d2) + "\n")


if __name__ == "__main__":
    main()
