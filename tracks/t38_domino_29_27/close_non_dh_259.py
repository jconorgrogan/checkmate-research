"""
Close ALL 259 remaining non-double-home targets (232 non-DH non-r29 B2_ply1 + 27 III_preD_miss31 h7xg6+c2xb3)
using astar_2cap_vampire at Depth 0 -> Depth 1 (with explicit chess.Board() dual-starter + J-mirror verification
and strict Gate 1 nb >= 5 check on every capture exit!).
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


def main():
    t0 = time.time()
    fails = json.loads((T38 / "fails_591.json").read_text())
    targets = [it for it in fails if not it["r29"] and (it["src"] == "III_preD_miss31" or it["shape"][1] not in ("af", "ah"))]
    assert len(targets) == 259, len(targets)

    # Step 0: Try Depth 0 directly with upgraded astar_2cap_vampire (Qd1/Qd8/Rh8/Ra8 gadgets!)
    d0_entries = []
    for it in targets:
        b = c.Board(it["fen"] + " w - - 0 1")
        b.turn = bool(it["turn"]); b.castling_rights = it["rights"]
        m2 = c.Move.from_uci(it["cap"])
        d0_entries.append((it["x"], it["y"], m2.from_square, m2.to_square, b, it))

    res0 = cr.run_batch([(x, y, B, Z, b) for x, y, B, Z, b, _ in d0_entries])
    certs_d0 = []
    open_d0 = []
    for i, (x, y, B, Z, b, it) in enumerate(d0_entries):
        m0, m1 = res0[(i, 0)], res0[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, b.board_fen(), int(b.turn), b.castling_rights)
            cr.verify_game(1, m1, b.board_fen(), int(b.turn), b.castling_rights)
            certs_d0.append(f"D0 {b.board_fen()} {int(b.turn)} {b.castling_rights} 0 {' '.join(m0)}")
            certs_d0.append(f"D0 {b.board_fen()} {int(b.turn)} {b.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d0.append((x, y, B, Z, b, it))
    print(f"Step 0 (D0): solved {len(d0_entries) - len(open_d0)} / {len(d0_entries)} | Open for D1: {len(open_d0)}")
    print("  Open D0 by (src, cap, x, y):", Counter((it["src"], it["cap"], x, y) for x, y, B, Z, b, it in open_d0))

    # Step 1: Expand remaining open_d0 to Depth 1!
    d1_entries = []
    d1_map = {}
    d1_caps = 0; d1_f3_chk = 0; d1_q_chk = 0
    for x, y, B, Z, b, it in open_d0:
        for m in b.legal_moves:
            q = b.copy(stack=False); q.push(m)
            if q.castling_rights != b.castling_rights: continue
            if b.is_capture(m):
                nb, _, _ = ins.blocked_sig(q)
                assert nb >= 5, f"D1 cap dropped nb<5: {b.fen()} {m.uci()}"
                d1_caps += 1
            elif q.is_check():
                assert not q.is_checkmate()
                # Check replies (e.g., if Black knight checked e1!)
                has_q = False
                for r in q.legal_moves:
                    qr = q.copy(stack=False); qr.push(r)
                    if qr.castling_rights != q.castling_rights: continue
                    if q.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5, f"D1 chk-cap dropped nb<5: {q.fen()} {r.uci()}"
                        d1_f3_chk += 1
                    else:
                        has_q = True
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d1_map:
                            d1_map[k] = len(d1_entries)
                            d1_entries.append((x, y, B, Z, qr))
                            d1_q_chk += 1
            else:
                assert not q.has_legal_en_passant()
                k = (q.board_fen(), int(q.turn), q.castling_rights)
                if k not in d1_map:
                    d1_map[k] = len(d1_entries)
                    d1_entries.append((x, y, B, Z, q))

    print(f"Step 1 (D1): {len(open_d0)} open D0 -> {d1_caps} D1 caps (nb>=5), {d1_f3_chk} chk-caps (nb>=5), {d1_q_chk} chk-quiet, {len(d1_entries)} DISTINCT quiet D1 boards!")
    res1 = cr.run_batch(d1_entries) if d1_entries else {}
    certs_d1 = []
    d1_fails = []
    for i, (x, y, B, Z, q) in enumerate(d1_entries):
        m0, m1 = res1[(i, 0)], res1[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, q.board_fen(), int(q.turn), q.castling_rights)
            cr.verify_game(1, m1, q.board_fen(), int(q.turn), q.castling_rights)
            certs_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 0 {' '.join(m0)}")
            certs_d1.append(f"D1 {q.board_fen()} {int(q.turn)} {q.castling_rights} 1 {' '.join(m1)}")
        else:
            d1_fails.append((i, x, y, B, Z, m0 is not None, m1 is not None, q.fen()))
    print(f"  Depth 1 solved: {len(d1_entries) - len(d1_fails)} / {len(d1_entries)} | Fails: {len(d1_fails)} (elapsed {time.time()-t0:.2f}s)")
    for f in d1_fails[:15]:
        print("    FAIL:", f)
    (T38 / "certs_non_dh_259.txt").write_text("\n".join(certs_d0 + certs_d1) + "\n")


if __name__ == "__main__":
    main()
