"""
Solve ALL 356 non-double-home B3_dir targets (a7xb6+d7e6, h7xg6+b7c6, h7xg6+c7b6, h7xg6+d7c6)
directly from chess.Board() for BOTH starters (+ J-mirror)!
"""
import json, subprocess, time
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
H = [56, 63, 0, 7]
EXCL = {("af", "be"), ("af", "bg"), ("ah", "bg")}


def norm_shape(x):
    sh = x["shape"]
    return (sh[1], sh[2][0] + sh[2][6])


def encode(pid, it):
    b = c.Board(it["fen"] + " w - - 0 1")
    b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
    m2 = c.Move.from_uci(it["cap"])
    X, Y, Z, W = it["x"], it["y"], m2.from_square, m2.to_square
    rmask = 0
    for j, h in enumerate(H):
        if it["rights"] & (1 << h): rmask |= (1 << j)
    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if b.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif b.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif b.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        else: raise AssertionError(f"Rook {j} missing in {it['fen']}")
    us = sorted(b.pieces(c.KNIGHT, c.BLACK))
    assert len(us) == 2 and len(b.pieces(c.KNIGHT, c.WHITE)) == 0
    pawns = []
    for sq in sorted(b.pieces(c.PAWN, c.BLACK)):
        if sq // 8 != 6 and sq != Y and sq != W:
            hm = 48 + sq % 8
            mid = hm - 8 if (hm - sq == 16) else -1
            pawns.append((0, hm, mid, sq))
    for sq in sorted(b.pieces(c.PAWN, c.WHITE)):
        if sq // 8 != 1:
            hm = 8 + sq % 8
            mid = hm + 8 if (sq - hm == 16) else -1
            pawns.append((1, hm, mid, sq))
    assert len(pawns) <= 7
    parts = [pid, X, Y, Z, W, rmask, it["turn"], *rpos, us[0], us[1], len(pawns)]
    for col, hm, mid, dst in pawns:
        parts.extend([col, hm, mid, dst])
    return " ".join(map(str, parts))


def verify_game(wt, moves, expected_fen, expected_turn, expected_rights):
    b = c.Board(); b.turn = bool(wt)
    for u in moves:
        m = c.Move.from_uci(u)
        assert m.promotion is None and b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
    assert b.board_fen() == expected_fen and b.turn == bool(expected_turn)
    assert (b.castling_rights & expected_rights) == expected_rights
    assert not b.has_legal_en_passant() and not b.is_game_over(claim_draw=False)


def main():
    t0 = time.time()
    b3 = [x for x in json.loads((T38 / "b3post_targets_812.json").read_text()) if x["src"] == "B3_dir"]
    items = [x for x in b3 if norm_shape(x) not in EXCL]
    assert len(items) == 356

    inp = "\n".join(encode(i, it) for i, it in enumerate(items)) + "\n"
    proc = subprocess.run([str(T38 / "astar_b3dir_356")], input=inp, text=True, capture_output=True, check=True)
    print(proc.stderr.strip())
    res = {}
    for line in proc.stdout.splitlines():
        toks = line.split()
        res[(int(toks[0]), int(toks[1]))] = toks[4:] if toks[2] == "OK" else None
    certs = []; fails = []
    for i, it in enumerate(items):
        m0, m1 = res[(i, 0)], res[(i, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, it["fen"], it["turn"], it["rights"])
            verify_game(1, m1, it["fen"], it["turn"], it["rights"])
            certs.append(f"{it['fen']} {it['turn']} {it['rights']} 0 {' '.join(m0)}")
            certs.append(f"{it['fen']} {it['turn']} {it['rights']} 1 {' '.join(m1)}")
        else:
            fails.append((i, it["tag"], it["cap"], c.square_name(it["d"]), m0 is not None, m1 is not None, it["fen"]))
    print(f"Verified BOTH starters for {len(certs)//2} / {len(items)} B3_dir non-DH targets in {time.time()-t0:.2f}s! Fails: {len(fails)}")
    for f in fails[:15]:
        print("  FAIL:", f)
    (T38 / "certs_b3dir_356.txt").write_text("\n".join(certs) + "\n")


if __name__ == "__main__":
    main()
