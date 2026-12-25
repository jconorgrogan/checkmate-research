"""
Close the final 82 remaining D2 boards from the 259 non-DH targets:
  - 15 Na8-c7+ Ke8-f7 boards directly at D2 (fixed Ke8 check undo!)
  - 67 g3-g4 boards at D3 (Black moves -> u1 escapes h1->g3 + Rh1 h1-h2-h3 3-cycle!)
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
import close_remaining_175 as c175


def main():
    t0 = time.time()
    d2_fails = json.loads((T38 / "fails_non_dh_d2.json").read_text())
    assert len(d2_fails) == 82

    entries_d2 = []
    for _, x, y, B, Z, _, _, fen in d2_fails:
        q = c.Board(fen)
        entries_d2.append((x, y, B, Z, q))

    print(f"Step 1: Re-running {len(entries_d2)} D2 boards with Ke8-check + Rh1-h3 fix...")
    res2 = c175.run_batch_ext(entries_d2)
    certs_out = []
    open_d2 = []
    for i, (x, y, B, Z, q) in enumerate(entries_d2):
        m0, m1 = res2[(i, 0)], res2[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, q.board_fen(), int(q.turn), q.castling_rights)
            cr.verify_game(1, m1, q.board_fen(), int(q.turn), q.castling_rights)
            certs_out.append(f"D2 {q.board_fen()} {int(q.turn)} {q.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D2 {q.board_fen()} {int(q.turn)} {q.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d2.append((x, y, B, Z, q))
    print(f"  Step 1 closed: {len(entries_d2) - len(open_d2)} / {len(entries_d2)} | Open for D3: {len(open_d2)}")

    # Step 2: Expand remaining open_d2 (67 g3-g4 boards!) to Depth 3 (Black moves!)
    d3_entries = []
    d3_map = {}
    d3_caps = 0; d3_f3 = 0
    for x, y, B, Z, q in open_d2:
        for m in q.legal_moves:
            qq = q.copy(stack=False); qq.push(m)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(m):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D3 cap nb<5: {q.fen()} {m.uci()}"
                d3_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5
                        d3_f3 += 1
                    else:
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d3_map:
                            d3_map[k] = len(d3_entries)
                            d3_entries.append((x, y, B, Z, qr))
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d3_map:
                    d3_map[k] = len(d3_entries)
                    d3_entries.append((x, y, B, Z, qq))

    print(f"Step 2: {len(open_d2)} open D2 -> {d3_caps} D3 caps (nb>=5), {d3_f3} chk-caps (nb>=5), {len(d3_entries)} DISTINCT quiet D3 boards!")
    res3 = c175.run_batch_ext(d3_entries) if d3_entries else {}
    open_d3 = []
    for i, (x, y, B, Z, qq) in enumerate(d3_entries):
        m0, m1 = res3[(i, 0)], res3[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, qq.board_fen(), int(qq.turn), qq.castling_rights)
            cr.verify_game(1, m1, qq.board_fen(), int(qq.turn), qq.castling_rights)
            certs_out.append(f"D3 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D3 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d3.append((x, y, B, Z, qq))
    print(f"  Step 2 closed: {len(d3_entries) - len(open_d3)} / {len(d3_entries)} | Open for D4: {len(open_d3)} (elapsed {time.time()-t0:.2f}s)")
    for x, y, B, Z, qq in open_d3[:10]:
        print("    OPEN D3:", qq.fen())

    # Step 3: Expand any remaining open_d3 (Qg3 boards!) to Depth 4 (White moves!)
    d4_entries = []
    d4_map = {}
    d4_caps = 0; d4_f3 = 0
    for x, y, B, Z, q in open_d3:
        for m in q.legal_moves:
            qq = q.copy(stack=False); qq.push(m)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(m):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D4 cap nb<5: {q.fen()} {m.uci()}"
                d4_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5
                        d4_f3 += 1
                    else:
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d4_map:
                            d4_map[k] = len(d4_entries)
                            d4_entries.append((x, y, B, Z, qr))
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d4_map:
                    d4_map[k] = len(d4_entries)
                    d4_entries.append((x, y, B, Z, qq))

    print(f"Step 3: {len(open_d3)} open D3 -> {d4_caps} D4 caps (nb>=5), {d4_f3} chk-caps (nb>=5), {len(d4_entries)} DISTINCT quiet D4 boards!")
    res4 = c175.run_batch_ext(d4_entries) if d4_entries else {}
    open_d4 = []
    for i, (x, y, B, Z, qq) in enumerate(d4_entries):
        m0, m1 = res4[(i, 0)], res4[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, qq.board_fen(), int(qq.turn), qq.castling_rights)
            cr.verify_game(1, m1, qq.board_fen(), int(qq.turn), qq.castling_rights)
            certs_out.append(f"D4 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D4 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 1 {' '.join(m1)}")
        else:
            open_d4.append((x, y, B, Z, qq))
    print(f"  Step 3 closed: {len(d4_entries) - len(open_d4)} / {len(d4_entries)} | Open for D5: {len(open_d4)} (elapsed {time.time()-t0:.2f}s)")

    # Step 4: Expand remaining open_d4 (54 a2-a3 / g4-g5 boards!) to Depth 5 (Black moves -> w to move!)
    d5_entries = []
    d5_map = {}
    d5_caps = 0; d5_f3 = 0
    for x, y, B, Z, q in open_d4:
        for m in q.legal_moves:
            qq = q.copy(stack=False); qq.push(m)
            if qq.castling_rights != q.castling_rights: continue
            if q.is_capture(m):
                nb, _, _ = ins.blocked_sig(qq)
                assert nb >= 5, f"D5 cap nb<5: {q.fen()} {m.uci()}"
                d5_caps += 1
            elif qq.is_check():
                assert not qq.is_checkmate()
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5
                        d5_f3 += 1
                    else:
                        assert not qr.is_check() and not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d5_map:
                            d5_map[k] = len(d5_entries)
                            d5_entries.append((x, y, B, Z, qr))
            elif qq.has_legal_en_passant():
                # Expand White's replies from legal-EP board (verify EP & all caps keep nb >= 5!)
                for r in qq.legal_moves:
                    qr = qq.copy(stack=False); qr.push(r)
                    if qr.castling_rights != qq.castling_rights: continue
                    if qq.is_capture(r):
                        nb, _, _ = ins.blocked_sig(qr)
                        assert nb >= 5, f"D5-EP cap nb<5: {qq.fen()} {r.uci()}"
                        d5_caps += 1
                    elif qr.is_check():
                        assert not qr.is_checkmate()
                        for r2 in qr.legal_moves:
                            qr2 = qr.copy(stack=False); qr2.push(r2)
                            if qr2.castling_rights != qr.castling_rights: continue
                            if qr.is_capture(r2):
                                nb, _, _ = ins.blocked_sig(qr2)
                                assert nb >= 5
                                d5_f3 += 1
                            else:
                                assert not qr2.is_check() and not qr2.has_legal_en_passant()
                                k = (qr2.board_fen(), int(qr2.turn), qr2.castling_rights)
                                if k not in d5_map:
                                    d5_map[k] = len(d5_entries)
                                    d5_entries.append((x, y, B, Z, qr2))
                    else:
                        assert not qr.has_legal_en_passant()
                        k = (qr.board_fen(), int(qr.turn), qr.castling_rights)
                        if k not in d5_map:
                            d5_map[k] = len(d5_entries)
                            d5_entries.append((x, y, B, Z, qr))
            else:
                assert not qq.has_legal_en_passant()
                k = (qq.board_fen(), int(qq.turn), qq.castling_rights)
                if k not in d5_map:
                    d5_map[k] = len(d5_entries)
                    d5_entries.append((x, y, B, Z, qq))

    print(f"Step 4: {len(open_d4)} open D4 -> {d5_caps} D5 caps (nb>=5), {d5_f3} chk-caps (nb>=5), {len(d5_entries)} DISTINCT quiet D5 boards!")
    res5 = c175.run_batch_ext(d5_entries) if d5_entries else {}
    d5_fails = []
    for i, (x, y, B, Z, qq) in enumerate(d5_entries):
        m0, m1 = res5[(i, 0)], res5[(i, 1)]
        if m0 is not None and m1 is not None:
            cr.verify_game(0, m0, qq.board_fen(), int(qq.turn), qq.castling_rights)
            cr.verify_game(1, m1, qq.board_fen(), int(qq.turn), qq.castling_rights)
            certs_out.append(f"D5 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 0 {' '.join(m0)}")
            certs_out.append(f"D5 {qq.board_fen()} {int(qq.turn)} {qq.castling_rights} 1 {' '.join(m1)}")
        else:
            d5_fails.append((i, x, y, B, Z, m0 is not None, m1 is not None, qq.fen()))
    print(f"  Step 4 closed: {len(d5_entries) - len(d5_fails)} / {len(d5_entries)} | Fails: {len(d5_fails)} (elapsed {time.time()-t0:.2f}s)")
    for f in d5_fails[:15]:
        print("    FAIL D5:", f)
    (T38 / "certs_non_dh_final82.txt").write_text("\n".join(certs_out) + "\n")


if __name__ == "__main__":
    main()
