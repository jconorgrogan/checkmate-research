"""
Drive astar_2cap_591 on ALL 591 (1,1) PxN targets:
  - 460 B2_ply1 PxN targets (incl. all 52 r29 PxN targets)
  - 100 B3_fc PxN targets (incl. all 30 r29 targets)
  - 31 III-preD h7xg6 + c2xb3 misses from p2k_preD_33!
Then independently verify EVERY SINGLE OUTPUT GAME from chess.Board() (plus J-mirror)!
"""
import json, subprocess, time
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T38 = Path("/Users/computer/checkmate-work/tracks/t38_domino_29_27")
H = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]


def decode_p2k_miss(tag, X, Y, Z, W, r, u, v):
    b = c.Board()
    for k in (1, 6, 57, 62): b.remove_piece_at(k)
    b.set_piece_at(Y, b.remove_piece_at(X))
    b.set_piece_at(W, b.remove_piece_at(Z))
    for j, h in enumerate(H):
        d = (r // P5[j]) % 5
        if d >= 2: b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if d % 2: b.set_piece_at(h ^ 1, b.remove_piece_at(h))
        if d == 4: b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for j, f_h in enumerate((53, 13)):
        if (r // 625 >> j) & 1:
            b.set_piece_at(f_h ^ 24, b.remove_piece_at(f_h))
    b.set_piece_at(u, c.Piece(c.KNIGHT, c.BLACK))
    b.set_piece_at(v, c.Piece(c.KNIGHT, c.WHITE))
    b.turn = c.BLACK  # turn = 0!
    b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(tag[j // 2]) == 1 + j % 2)
    assert b.occupied.bit_count() == 30 and b.is_valid() and not b.is_check()
    return b


def build_p2k_31_misses():
    # Re-read directly from p2k_preD_33 output!
    out = subprocess.check_output(
        [str(T38 / "p2k_preD_33"), "/Users/computer/checkmate-work/tracks/t03_home_preD/holes_exact.txt"],
        text=True
    )
    items = []
    for line in out.splitlines():
        line = line.strip()
        if not line.startswith("h7xg6_L_c2xb3_"):
            continue
        toks = line.split()
        tag = toks[0].split("_")[-1]
        r = int(toks[1].split("=")[1])
        u = int(toks[2].split("=")[1])
        v = int(toks[3].split("=")[1])
        b = decode_p2k_miss(tag, 55, 46, 10, 17, r, u, v)
        items.append({
            "src": "III_preD_miss31", "tag": tag, "x": 55, "y": 46,
            "cap": "c2b3", "r29": False, "r28": True, "r27": True,
            "fen": b.board_fen(), "turn": 0, "rights": b.castling_rights,
        })
    assert len(items) == 31, len(items)
    return items


def encode_problem(pid, it):
    b = c.Board(it["fen"] + " w - - 0 1")
    b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
    x_src = it["x"]; y = it["y"]
    x_home = 48 + (x_src % 8)
    cap2_uci = it["cap"].split("+")[-1]
    m2 = c.Move.from_uci(cap2_uci)
    B, Z = m2.from_square, m2.to_square
    rmask = 0
    for j, h in enumerate(H):
        if it["rights"] & (1 << h): rmask |= (1 << j)
    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if b.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif b.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif b.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        else: raise AssertionError(f"Rook missing {j} in {it['fen']}")
    u1 = next(iter(b.pieces(c.KNIGHT, c.BLACK)))
    v1 = next(iter(b.pieces(c.KNIGHT, c.WHITE)))
    pawns = []
    for sq in sorted(b.pieces(c.PAWN, c.BLACK)):
        if sq // 8 != 6 and sq != y:
            pawns.append((0, 48 + sq % 8, sq))
    for sq in sorted(b.pieces(c.PAWN, c.WHITE)):
        if sq // 8 != 1 and sq != Z:
            pawns.append((1, 8 + sq % 8, sq))
    assert len(pawns) <= 6
    parts = [pid, x_home, x_src, y, B, Z, rmask, it["turn"], *rpos, u1, v1, len(pawns)]
    for col, hm, dst in pawns:
        parts.extend([col, hm, dst])
    return " ".join(map(str, parts))


def verify_game(wt, moves, expected_fen, expected_turn, expected_rights):
    b = c.Board()
    b.turn = bool(wt)
    for u in moves:
        m = c.Move.from_uci(u)
        assert m.promotion is None and b.is_legal(m) and not b.is_castling(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
    assert b.board_fen() == expected_fen, f"FEN mismatch {b.board_fen()} != {expected_fen}"
    assert b.turn == bool(expected_turn)
    assert (b.castling_rights & expected_rights) == expected_rights
    assert not b.has_legal_en_passant()
    assert not b.is_game_over(claim_draw=False)
    return b.halfmove_clock


def main():
    t0 = time.time()
    b2 = [x for x in json.loads((T38 / "b2_targets_505.json").read_text()) if x["det"] == "PxN"]
    b3 = [x for x in json.loads((T38 / "b3post_targets_812.json").read_text()) if x["src"] == "B3_fc"]
    m31 = build_p2k_31_misses()
    items = b2 + b3 + m31
    assert len(items) == 591, len(items)

    inp = "\n".join(encode_problem(i, it) for i, it in enumerate(items)) + "\n"
    proc = subprocess.run(
        [str(T38 / "astar_2cap_591")], input=inp, text=True, capture_output=True, check=True
    )
    print(proc.stderr.strip())

    res = {}
    for line in proc.stdout.splitlines():
        toks = line.split()
        pid, wt, status = int(toks[0]), int(toks[1]), toks[2]
        if status == "OK":
            n = int(toks[3])
            mvs = toks[4:]
            assert len(mvs) == n
            res[(pid, wt)] = mvs
        else:
            res[(pid, wt)] = None

    solved_both = 0
    fails = []
    cert_lines = []
    for i, it in enumerate(items):
        m0 = res[(i, 0)]
        m1 = res[(i, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, it["fen"], it["turn"], it["rights"])
            verify_game(1, m1, it["fen"], it["turn"], it["rights"])
            solved_both += 1
            cert_lines.append(f"{it['fen']} {it['turn']} {it['rights']} 0 {' '.join(m0)}")
            cert_lines.append(f"{it['fen']} {it['turn']} {it['rights']} 1 {' '.join(m1)}")
        else:
            fails.append((i, it, m0 is not None, m1 is not None))

    print(f"Verified BOTH starters for {solved_both} / {len(items)} targets in {time.time()-t0:.2f}s!")
    print(f"Failures: {len(fails)}")
    fail_r29 = [f for f in fails if f[1]["r29"]]
    print(f"  r29 failures: {len(fail_r29)}")
    by_cat = Counter((f[1]["src"], f[1]["tag"], f"{c.square_name(f[1]['x'])}x{c.square_name(f[1]['y'])}", f[1]["cap"], f[1]["r29"], f[2], f[3]) for f in fails)
    for k, v in sorted(by_cat.items()):
        print(f"    {k}: {v}")
    (T38 / "certs_591_pxn.txt").write_text("\n".join(cert_lines) + "\n")
    if fails:
        (T38 / "fails_591.json").write_text(json.dumps([{"id": f[0], "ok0": f[2], "ok1": f[3], **f[1]} for f in fails], indent=1))


if __name__ == "__main__":
    main()
