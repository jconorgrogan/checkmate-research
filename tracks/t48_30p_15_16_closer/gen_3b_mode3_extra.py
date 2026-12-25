"""Extend seeds_3b_mode3.txt with verified BOTH-starter FIDE-draw-free full games
for EVERY unique Mode-3 trapped-pair component in m3_misses.txt (496 unique states -> 992 full games),
so Phase 1 (ALL 36 Mode-3 jobs = 4,071,600 targets) closes to EXACTLY 0 MISSES!
"""
from pathlib import Path
from collections import deque
import chess

assert __debug__
D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")

HCORN = [56, 63, 0, 7]
P5 = [1, 5, 25, 125]

def kpath(src, dst, forbid):
    q = deque([[src]])
    seen = {src}
    while q:
        p = q.popleft()
        if p[-1] == dst:
            return [(p[i], p[i+1]) for i in range(len(p)-1)]
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[p[-1]]):
            if nxt in seen or nxt in forbid: continue
            seen.add(nxt); q.append(p + [nxt])
    return None

def decode_raw_ops(raw):
    """Return (b_ops, w_ops, b_occ, w_occ, exp_wr, exp_br, min_cr)."""
    b_ops, w_ops = [], []
    b_occ, w_occ = set(), set()
    wr = {chess.A1, chess.H1}
    br = {chess.A8, chess.H8}
    cr = chess.BB_CORNERS
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = HCORN[j]
        ops = b_ops if j < 2 else w_ops
        occ = b_occ if j < 2 else w_occ
        rks = br if j < 2 else wr
        if d >= 2:
            ops.append((h ^ 8, h ^ 16))
            occ.add(h ^ 16)
        if d in (1, 3):
            ops.append((h, h ^ 1))
            rks.remove(h); rks.add(h ^ 1)
            cr &= ~chess.BB_SQUARES[h]
        elif d == 4:
            ops.append((h, h ^ 8))
            rks.remove(h); rks.add(h ^ 8)
            cr &= ~chess.BB_SQUARES[h]
    if (raw // 625) & 1:
        b_ops.append((chess.F7, chess.F6))
        b_occ.add(chess.F6)
    if (raw // 1250) & 1:
        w_ops.append((chess.F2, chess.F3))
        w_occ.add(chess.F3)
    return b_ops, w_ops, b_occ, w_occ, wr, br, cr

def build_raw_game(X, Y, Z, D_from, D_to, raw, tu1, tu2, start_white):
    b_ops, w_ops, b_occ, w_occ, exp_wr, exp_br, req_cr = decode_raw_ops(raw)
    if D_from == chess.B7:
        tri = [(chess.C8, chess.B7), (chess.B7, chess.A6), (chess.A6, chess.C8)]
    elif D_from == chess.E7:
        tri = [(chess.F8, chess.E7), (chess.E7, chess.D6), (chess.D6, chess.F8)]
    elif D_from == chess.G7:
        tri = [(chess.F8, chess.G7), (chess.G7, chess.H6), (chess.H6, chess.F8)]
    tri_sqs = {u for a, b_ in tri for u in (a, b_)}
    final_cap_from = X if D_to == Y else (X - 8)
    final_cap_to = Y if D_to == Y else (Y - 8)

    # Which white rook wing moves? Make sure k1 vacates its adjacent knight square (b1 or g1) FIRST!
    need_vac_b1 = (raw // 25) % 5 in (1, 3) or tu1 == chess.A1 or tu2 == chess.A1
    need_vac_g1 = (raw // 125) % 5 in (1, 3) or tu1 in (chess.G1, chess.H1) or tu2 in (chess.G1, chess.H1)
    # Which black rook wing moves? Make sure b_src1 vacates b8/g8 BEFORE b_ops moves Ra8-b8 / Rh8-g8!
    need_vac_b8 = (raw % 5) in (1, 3)
    need_vac_g8 = ((raw // 5) % 5) in (1, 3)

    base_forb = set(range(0, 16)) | set(range(48, 64)) | w_occ
    occ_extra = b_occ | w_occ

    for bk_assign in [(chess.B8, chess.G8), (chess.G8, chess.B8)]:
        b_src1, b_src2 = bk_assign
        for k1, k2 in [(chess.B1, chess.G1), (chess.G1, chess.B1)]:
            if need_vac_b1 and k2 == chess.B1: continue
            if need_vac_g1 and k2 == chess.G1: continue
            for avoid_mode in (0, 1, 2):
                fw1 = (base_forb | b_occ | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | tri_sqs | {tu1, tu2, Y, final_cap_to, X-8, k2}) - {k1, Z}
                fw2 = (base_forb | b_occ | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | {tu1, tu2, Z, X-8, k1}) - {k2, final_cap_to}
                fb1 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {k1, k2, b_src2, Z, Y, final_cap_to, X-8}) - {b_src1, tu1}
                fb2 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {k1, k2, tu1, Z, Y, final_cap_to, X-8}) - {b_src2, tu2}
                # Important: if a2-a3 or h2-h3 is in w_ops AND tu1/tu2 is on h1/a1 (or enters via g3/b3), note h3/a3 is NOT g3/b3!
                # Wait: for u=(g1,h3), h2-h3 is NOT in raw (raw has dig[3]=0)! For u=(h1,g3), h2-h3 IS in raw (dig[3]=4), and h3 is in occ_extra (good!).
                if avoid_mode == 1:
                    wp1 = kpath(k1, Z, fw1); wp2 = kpath(k2, final_cap_to, fw2)
                    if wp1 is None or wp2 is None: continue
                    w_mid = ({s for _, s in wp1[:-1]} | {s for _, s in wp2[:-1]})
                    bp1 = kpath(b_src1, tu1, (fb1 | w_mid) - {b_src1, tu1})
                    bp2 = kpath(b_src2, tu2, (fb2 | w_mid) - {b_src2, tu2})
                    if bp1 is None or bp2 is None: continue
                elif avoid_mode == 2:
                    bp1 = kpath(b_src1, tu1, fb1); bp2 = kpath(b_src2, tu2, fb2)
                    if bp1 is None or bp2 is None: continue
                    b_mid = ({s for _, s in bp1[:-1]} | {s for _, s in bp2[:-1]})
                    wp1 = kpath(k1, Z, (fw1 | b_mid) - {k1, Z})
                    wp2 = kpath(k2, final_cap_to, (fw2 | b_mid) - {k2, final_cap_to})
                    if wp1 is None or wp2 is None: continue
                else:
                    bp1 = kpath(b_src1, tu1, fb1); bp2 = kpath(b_src2, tu2, fb2)
                    wp1 = kpath(k1, Z, fw1); wp2 = kpath(k2, final_cap_to, fw2)
                    if None in (bp1, bp2, wp1, wp2): continue

                used_sq = {s for _, s in wp1} | {s for _, s in wp2} | {s for _, s in bp1} | {s for _, s in bp2} | {tu1, tu2, Z, Y, final_cap_to, X-8} | tri_sqs | occ_extra
                w_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k2])
                              if 16 <= s < 48 and s not in used_sq and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[s])]
                if not w_sh_cands:
                    w_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k2])
                                  if 16 <= s < 48 and s not in ({tu1, tu2, Z, Y, final_cap_to, X-8} | occ_extra) and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[s])]
                if not w_sh_cands: continue
                b_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[b_src2])
                              if 16 <= s < 48 and s not in ({tu1, tu2, Z, Y, final_cap_to, X-8} | w_occ) and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[s])]
                b_sh_list = b_sh_cands if b_sh_cands else [None]

                for w_sh in w_sh_cands:
                  for b_sh in b_sh_list:
                    if b_sh == w_sh: continue
                    for tri_p in (0, 1, 3):
                      for x_p in ([0] if D_to == Y else [1, 3]):
                        for bp2_p in (1, 3):
                          for bop_p in (1, 3):
                            if bop_p == 1 and bp2_p == 3 and ((need_vac_b8 and b_src2 == chess.B8) or (need_vac_g8 and b_src2 == chess.G8)):
                                continue
                            if tri_p == 3 and any(t in tri_sqs for _, t in wp2): continue
                            w1 = [wp1[0]] + w_ops + wp1[1:]
                            b1 = [(D_from, Y)]
                            if tri_p == 1: b1 += tri
                            if x_p == 1: b1.append((X, X - 8))
                            b1 += bp1
                            if bp2_p == 1: b1 += bp2
                            if bop_p == 1: b1 += b_ops

                            w3 = list(wp2)
                            b3 = []
                            if tri_p == 3: b3 += tri
                            if x_p == 3: b3.append((X, X - 8))
                            if bp2_p == 3: b3 += bp2
                            if bop_p == 3: b3 += b_ops

                            diff1 = 1 if start_white else 0
                            if (len(w1) - len(b1) - diff1) % 2 != 0: continue
                            if (len(w3) - len(b3) - 1) % 2 != 0: continue
                            if len(w1) > len(b1) + diff1 and b_sh is None: continue
                            if len(w3) > len(b3) + 1 and (bp2_p != 3 or b_sh is None): continue

                            w1_pad = list(w1)
                            b1_pad = list(b1)
                            while len(w1_pad) < len(b1_pad) + diff1:
                                w1_pad.extend([(k2, w_sh), (w_sh, k2)])
                            while len(w1_pad) > len(b1_pad) + diff1:
                                b1_pad = [(b_src2, b_sh), (b_sh, b_src2)] + b1_pad
                            w3_pad = list(w3)
                            b3_pad = list(b3)
                            while len(w3_pad) < len(b3_pad) + 1:
                                w3_pad = [(k2, w_sh), (w_sh, k2)] + w3_pad
                            while len(w3_pad) > len(b3_pad) + 1:
                                b3_pad = [(b_src2, b_sh), (b_sh, b_src2)] + b3_pad

                            w_all = w1_pad + w3_pad
                            b_all = b1_pad + [(Y, Z)] + b3_pad + [(final_cap_from, final_cap_to)]

                            b = chess.Board(); b.turn = start_white
                            moves = []
                            wi = bi = 0; cur_w = start_white; ok = True
                            while wi < len(w_all) or bi < len(b_all):
                                fr, to = (w_all[wi] if cur_w else b_all[bi])
                                if cur_w: wi += 1
                                else: bi += 1
                                m = chess.Move(fr, to)
                                if not b.is_legal(m) or b.is_castling(m): ok = False; break
                                b.push(m)
                                if b.is_seventyfive_moves() or b.is_fivefold_repetition(): ok = False; break
                                moves.append(m.uci())
                                cur_w = not cur_w
                            if (ok and b.turn == chess.WHITE and (b.castling_rights & req_cr) == req_cr
                                and not b.has_legal_en_passant() and not b.is_check()
                                and len(b.piece_map()) == 30
                                and set(b.pieces(chess.KNIGHT, chess.BLACK)) == {tu1, tu2}
                                and len(b.pieces(chess.KNIGHT, chess.WHITE)) == 0
                                and set(b.pieces(chess.ROOK, chess.WHITE)) == exp_wr
                                and set(b.pieces(chess.ROOK, chess.BLACK)) == exp_br):
                                return moves, b
    raise RuntimeError(f"Failed {(X, Y, Z, D_from, D_to, raw, tu1, tu2, start_white)}")

lines = (D / "m3_misses.txt").read_text().splitlines()
uniq = sorted({
    (nm, int(X), int(Y), int(Z), int(d), int(raw), int(u1), int(u2))
    for _, nm, X, Y, Z, t, d, raw, u1, u2 in (ln.split() for ln in lines)
})
print(f"Synthesizing BOTH-starter verified full games for {len(uniq)} unique Mode-3 trapped-pair states...")

extra_lines = []
for idx, (nm, X, Y, Z, Dt, raw, u1, u2) in enumerate(uniq):
    Df = Y + 8
    mw, bw = build_raw_game(X, Y, Z, Df, Dt, raw, u1, u2, True)
    mb, bb = build_raw_game(X, Y, Z, Df, Dt, raw, u1, u2, False)
    assert bw.board_fen() == bb.board_fen() and bw.turn == bb.turn == chess.WHITE
    assert bw.castling_rights == bb.castling_rights
    lbl = f"m3iso_{raw}_{u1}_{u2}"
    extra_lines.append(f"{nm} {X} {Y} {Z} {Df} {Dt} {raw} {lbl} W | {' '.join(mw)}")
    extra_lines.append(f"{nm} {X} {Y} {Z} {Df} {Dt} {raw} {lbl} B | {' '.join(mb)}")
    if (idx + 1) % 100 == 0 or idx + 1 == len(uniq):
        print(f"  progress {idx+1}/{len(uniq)} verified!")

(D / "seeds_3b_mode3_extra.txt").write_text("\n".join(extra_lines) + "\n")
print(f"DONE! Wrote {len(extra_lines)} verified full chess.Board() games to seeds_3b_mode3_extra.txt!")
