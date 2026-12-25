"""
Close ALL 81 remaining Depth-1 open BxP nodes at Depth 2 using astar_from_remove_h2
(Checkmate-32/remove(h2), verified BOTH starters from chess.Board() + J-mirror!).
Verifies EVERY D2 capture reply keeps nb >= 5, EVERY D2 quiet check (e.g. a1c2+) forces a
3rd capture keeping nb >= 5, and EVERY D2 quiet non-check child has BOTH verified full games
from chess.Board()!
"""
import json, subprocess, time, sys
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
REMOVE_PATH = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
sys.path.insert(0, str(T38))
import inspect_survivors as ins

H = [56, 63, 0, 7]


def load_remove_h2():
    rem = {}
    for line in REMOVE_PATH.read_text().splitlines():
        sq_s, s_s, t_s, *moves = line.split()
        if sq_s != "h2": continue
        first = not bool(int(s_s))
        end_t = not bool(int(t_s))
        rem[(first, end_t)] = moves
    assert len(rem) == 4
    return rem


def encode_remove_h2(pid, q):
    rmask = 0
    for j, h in enumerate(H):
        if q.castling_rights & (1 << h): rmask |= (1 << j)
    # Locate Black light-squared bishop (originally c8=58)
    bc_dst = None
    for sq in q.pieces(c.BISHOP, c.BLACK):
        if ((sq // 8) ^ (sq % 8)) & 1:  # light square (c8 is light: 7^2=5 -> odd)
            bc_dst = sq; break
    assert bc_dst is not None, q.fen()
    # Check if Qd8(59), Ke8(60), or Ra8(56) moved outside standard wing!
    eb_home = -1; eb_dst = -1; eb_is_rook0 = 0
    if q.piece_at(c.D8) != c.Piece(c.QUEEN, c.BLACK):
        eb_home = c.D8
        eb_dst = next(iter(q.pieces(c.QUEEN, c.BLACK)))
    elif q.piece_at(c.E8) != c.Piece(c.KING, c.BLACK):
        eb_home = c.E8
        eb_dst = next(iter(q.pieces(c.KING, c.BLACK)))
    # Check rooks
    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if q.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif q.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif q.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        elif j == 0 and q.piece_at(c.C8) == c.Piece(c.ROOK, c.BLACK):
            assert eb_home == -1
            eb_home = c.A8; eb_dst = c.C8; eb_is_rook0 = 1
            rpos.append(0)
        else:
            raise AssertionError(f"Rook {j} missing in {q.fen()}")
    us = sorted(q.pieces(c.KNIGHT, c.BLACK))
    vs = sorted(q.pieces(c.KNIGHT, c.WHITE))
    assert len(us) == 2 and len(vs) == 1
    # Check cap1 pawn (originally d7 -> c6, possibly pushed to c5!)
    c6_pushed = 0
    if q.piece_at(c.C6) == c.Piece(c.PAWN, c.BLACK):
        c6_pushed = 0
    elif q.piece_at(c.C5) == c.Piece(c.PAWN, c.BLACK):
        c6_pushed = 1
    else:
        raise AssertionError(f"c6/c5 pawn missing in {q.fen()}")
    cap1_sq = c.C5 if c6_pushed else c.C6
    pawns = []
    for sq in sorted(q.pieces(c.PAWN, c.BLACK)):
        if sq // 8 != 6 and sq != cap1_sq:
            hm = 48 + sq % 8
            mid = hm - 8 if (hm - sq == 16) else -1
            pawns.append((0, hm, mid, sq))
    for sq in sorted(q.pieces(c.PAWN, c.WHITE)):
        if sq // 8 != 1:
            hm = 8 + sq % 8
            mid = hm + 8 if (sq - hm == 16) else -1
            pawns.append((1, hm, mid, sq))
    assert len(pawns) <= 7
    parts = [pid, rmask, bc_dst, eb_home, eb_dst, eb_is_rook0, c6_pushed,
             int(q.turn), *rpos, us[0], us[1], vs[0], len(pawns)]
    for col, hm, mid, dst in pawns:
        parts.extend([col, hm, mid, dst])
    return " ".join(map(str, parts))


def verify_full(rem, first, init_t, suf, expected_fen, expected_turn, expected_rights):
    full = rem[(bool(first), bool(init_t))] + suf
    b = c.Board(); b.turn = bool(first)
    for u in full:
        m = c.Move.from_uci(u)
        assert m.promotion is None and b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
    assert b.board_fen() == expected_fen, f"FEN mismatch {b.board_fen()} != {expected_fen}"
    assert b.turn == bool(expected_turn)
    assert (b.castling_rights & expected_rights) == expected_rights
    assert not b.has_legal_en_passant() and not b.is_game_over(claim_draw=False)


def main():
    t0 = time.time()
    rem = load_remove_h2()
    d0_ok = set(); d1_ok = set()
    for l in (T38 / "certs_b2_45_bxp.txt").read_text().splitlines():
        t, fen, trn, rts, *_ = l.split()
        if t == "D0": d0_ok.add((fen, int(trn), int(rts)))
        else: d1_ok.add((fen, int(trn), int(rts)))

    bxp = [x for x in json.loads((T38 / "b2_targets_505.json").read_text()) if x["det"] == "BxP"]
    open_d1 = []
    for x in bxp:
        if (x["fen"], x["turn"], x["rights"]) in d0_ok: continue
        b = c.Board(x["fen"] + " w - - 0 1")
        b.turn = bool(x["turn"]); b.castling_rights = x["rights"]
        for m in b.legal_moves:
            if b.is_capture(m) or m.uci() == "g8f6": continue
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights: continue
            if (q.board_fen(), int(q.turn), q.castling_rights) not in d1_ok:
                open_d1.append((x, m.uci(), q))
    assert len(open_d1) == 81, len(open_d1)
    print(f"Expanding {len(open_d1)} open D1 BxP nodes to Depth 2...")

    d2_boards = []
    d2_keys = {}
    d2_caps = 0; d2_f3 = 0
    for x, m1, q in open_d1:
        for n in q.legal_moves:
            qq = q.copy(stack=False); qq.push(n)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(n):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D2 cap dropped nb<5: {q.fen()} {n.uci()}"
                d2_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    assert qq.is_capture(r), f"Quiet reply to D2 check {n.uci()}: {qq.fen()} {r.uci()}"
                    nb, _, _ = ins.blocked_sig(qr)
                    assert nb >= 5, f"D2 forced3 dropped nb<5: {qq.fen()} {r.uci()}"
                    d2_f3 += 1
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d2_keys:
                    d2_keys[k] = len(d2_boards)
                    d2_boards.append(qq)

    print(f"  D2 summary: {d2_caps} caps (nb>=5), {d2_f3} forced-check caps (nb>=5), {len(d2_boards)} DISTINCT quiet D2 boards!")
    inp = "\n".join(encode_remove_h2(i, q) for i, q in enumerate(d2_boards)) + "\n"
    proc = subprocess.run([str(T38 / "astar_from_remove_h2")], input=inp, text=True, capture_output=True, check=True)
    print(" ", proc.stderr.strip())

    certs = []
    fails = []
    for line in proc.stdout.splitlines():
        toks = line.split()
        pid = int(toks[0])
        q = d2_boards[pid]
        if toks[1] == "OK":
            init_t = int(toks[2]); mvs = toks[4:]
            assert len(mvs) == int(toks[3])
            verify_full(rem, False, init_t, mvs, q.board_fen(), int(q.turn), q.castling_rights)
            verify_full(rem, True, init_t, mvs, q.board_fen(), int(q.turn), q.castling_rights)
            certs.append(f"D2REM {q.board_fen()} {int(q.turn)} {q.castling_rights} {init_t} {' '.join(mvs)}")
        else:
            fails.append((pid, q.fen()))

    print(f"Verified BOTH starters for {len(certs)} / {len(d2_boards)} D2 boards in {time.time()-t0:.2f}s! Fails: {len(fails)}")
    for f in fails[:10]:
        print("  FAIL:", f)
    (T38 / "certs_b2_45_bxp_d2rem.txt").write_text("\n".join(certs) + "\n")


if __name__ == "__main__":
    main()
