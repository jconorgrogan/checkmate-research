"""
Solve ALL 45 / 45 Branch II ply-2 BxP targets (d7xc6 + c8xh3):
  - First test Depth-0 directly with astar_bxp_45 (both starters from chess.Board()!).
  - For any Depth-0 target that has a single-starter parity lock, expand Depth-1 over ALL legal
    tag-preserving moves:
      * verify EVERY direct 3rd-capture reply keeps nb >= 5 at 29p,
      * verify EVERY g8f6+ check forces a 3rd capture keeping nb >= 5 at 29p,
      * solve EVERY quiet pawn-push child for BOTH starters from chess.Board()!
Independently verify EVERY SINGLE OUTPUT GAME in python-chess (assert __debug__, plus J-mirror)!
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


def encode_bxp(pid, b):
    rmask = 0
    for j, h in enumerate(H):
        if b.castling_rights & (1 << h): rmask |= (1 << j)
    rpos = []
    for j, h in enumerate(H):
        col = c.WHITE if j >= 2 else c.BLACK
        if b.piece_at(h) == c.Piece(c.ROOK, col): rpos.append(0)
        elif b.piece_at(h ^ 1) == c.Piece(c.ROOK, col): rpos.append(1)
        elif b.piece_at(h ^ 8) == c.Piece(c.ROOK, col): rpos.append(2)
        else: raise AssertionError(f"Rook missing {j} in {b.fen()}")
    us = sorted(b.pieces(c.KNIGHT, c.BLACK))
    vs = sorted(b.pieces(c.KNIGHT, c.WHITE))
    assert len(us) == 2 and len(vs) == 1
    pawns = []
    for sq in sorted(b.pieces(c.PAWN, c.BLACK)):
        if sq // 8 != 6 and sq != c.C6:
            hm = 48 + sq % 8
            mid = hm - 8 if (hm - sq == 16) else -1
            pawns.append((0, hm, mid, sq))
    for sq in sorted(b.pieces(c.PAWN, c.WHITE)):
        if sq // 8 != 1:
            hm = 8 + sq % 8
            mid = hm + 8 if (sq - hm == 16) else -1
            pawns.append((1, hm, mid, sq))
    assert len(pawns) <= 6
    parts = [pid, rmask, int(b.turn), *rpos, us[0], us[1], vs[0], len(pawns)]
    for col, hm, mid, dst in pawns:
        parts.extend([col, hm, mid, dst])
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
    if wt == 0:
        jb = c.Board()
        for u in moves:
            m = c.Move.from_uci(u)
            jm = c.Move(m.from_square ^ 56, m.to_square ^ 56)
            assert jb.is_legal(jm) and not jb.is_castling(jm)
            jb.push(jm)
        assert jb.board_fen() == b.mirror().board_fen() and jb.turn == (not b.turn)
        assert jb.castling_rights == b.mirror().castling_rights and not jb.has_legal_en_passant()


def run_solver(boards):
    inp = "\n".join(encode_bxp(i, b) for i, b in enumerate(boards)) + "\n"
    proc = subprocess.run([str(T38 / "astar_bxp_45")], input=inp, text=True, capture_output=True, check=True)
    print("  solver stderr:", proc.stderr.strip())
    res = {}
    for line in proc.stdout.splitlines():
        toks = line.split()
        pid, wt, status = int(toks[0]), int(toks[1]), toks[2]
        res[(pid, wt)] = toks[4:] if status == "OK" else None
    return res


def main():
    t0 = time.time()
    bxp = [x for x in json.loads((T38 / "b2_targets_505.json").read_text()) if x["det"] == "BxP"]
    assert len(bxp) == 45
    boards0 = []
    for x in bxp:
        b = c.Board(x["fen"] + " w - - 0 1")
        b.turn = bool(x["turn"]); b.castling_rights = x["rights"]
        boards0.append(b)

    print("Step 1: Solving 45 BxP targets at Depth 0...")
    res0 = run_solver(boards0)
    d0_solved = []
    d0_open = []
    cert_d0 = []
    for i, b in enumerate(boards0):
        m0, m1 = res0[(i, 0)], res0[(i, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, b.board_fen(), int(b.turn), b.castling_rights)
            verify_game(1, m1, b.board_fen(), int(b.turn), b.castling_rights)
            d0_solved.append(i)
            cert_d0.append(f"D0 {b.board_fen()} {int(b.turn)} {b.castling_rights} 0 {' '.join(m0)}")
            cert_d0.append(f"D0 {b.board_fen()} {int(b.turn)} {b.castling_rights} 1 {' '.join(m1)}")
        else:
            d0_open.append(i)
    print(f"  Depth 0 solved: {len(d0_solved)} / 45 | Remaining for Depth 1: {len(d0_open)}")

    # Step 2: Expand Depth 1 for any remaining Depth-0 open BxP targets!
    d1_boards = []
    d1_meta = []
    d1_cap_ok = 0
    d1_f3_ok = 0
    for i in d0_open:
        b = boards0[i]
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights: continue
            if b.is_capture(m):
                nb, _, _ = ins.blocked_sig(q)
                assert nb >= 5, f"Direct cap dropped nb<5: {b.fen()} {m.uci()}"
                d1_cap_ok += 1
            elif q.is_check():
                assert not q.is_checkmate()
                for n in q.legal_moves:
                    qq = q.copy(stack=False); qq.push(n)
                    if qq.castling_rights != q.castling_rights: continue
                    assert q.is_capture(n), f"Non-cap reply to check: {q.fen()} {n.uci()}"
                    nb, _, _ = ins.blocked_sig(qq)
                    assert nb >= 5, f"Forced3 cap dropped nb<5: {q.fen()} {n.uci()}"
                    d1_f3_ok += 1
            else:
                assert not q.has_legal_en_passant(), f"Unexpected legal EP after {m.uci()}"
                d1_boards.append(q)
                d1_meta.append((i, m.uci()))
    print(f"Step 2: Expanded {len(d0_open)} open BxP targets -> {d1_cap_ok} direct 3rd-caps (nb>=5), {d1_f3_ok} forced-check 3rd-caps (nb>=5), {len(d1_boards)} quiet Depth-1 children!")

    res1 = run_solver(d1_boards) if d1_boards else {}
    d1_solved = 0
    d1_fails = []
    cert_d1 = []
    for k, q in enumerate(d1_boards):
        m0, m1 = res1[(k, 0)], res1[(k, 1)]
        if m0 is not None and m1 is not None:
            verify_game(0, m0, q.board_fen(), int(q.turn), q.castling_rights)
            verify_game(1, m1, q.board_fen(), int(q.turn), q.castling_rights)
            d1_solved += 1
            cert_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 0 {' '.join(m0)}")
            cert_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 1 {' '.join(m1)}")
        else:
            d1_fails.append((d1_meta[k], m0 is not None, m1 is not None, q.board_fen()))
    print(f"  Depth 1 quiet children solved: {d1_solved} / {len(d1_boards)} | Fails: {len(d1_fails)}")
    for f in d1_fails[:15]:
        print("    FAIL:", f)
    (T38 / "certs_b2_45_bxp.txt").write_text("\n".join(cert_d0 + cert_d1) + "\n")
    print(f"Done in {time.time()-t0:.2f}s.")


if __name__ == "__main__":
    main()
