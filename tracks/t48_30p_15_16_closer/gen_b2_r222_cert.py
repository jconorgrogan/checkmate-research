"""Synthesize and verify explicit BOTH-starter FIDE-draw-free full chess.Board() games
for the 14 remaining leaves of Branch II Root #222 (orig=222, tag=02, a7xb6+a2xb3):
  - m1 = a8a3 (D1): 1 pair (2 full games)
  - m1 = a8a2, m2 in {c2c3,c2c4,d2d3,d2d4,e2e3,e2e4,f2f4,g2g3,g2g4,h2h4} (D2): 10 pairs (20 full games)
  - m1 = a8a2, m2 in {f2f3, h2h3, b3b4} (parity-locked at D2 -> all legal quiet D3 children m3): 55 pairs (110 full games)
Writes b2_r222_games.cert (replayed directly in clean_chess.hpp inside close_b2_286.cpp!).
"""
from pathlib import Path
from collections import deque
import chess

assert __debug__
D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")

def kpath(src, dst, forbid):
    q = deque([[src]]); seen = {src}
    while q:
        p = q.popleft()
        if p[-1] == dst: return [(p[i], p[i+1]) for i in range(len(p)-1)]
        for nxt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[p[-1]]):
            if nxt in seen or nxt in forbid: continue
            seen.add(nxt); q.append(p + [nxt])
    return None

def solve_r222_leaf(ra_dst, m2_uci, m3_uci, start_white, target_turn):
    base_forb = set(range(0, 16)) | set(range(48, 64))
    tb = chess.Board("r1bqkbN1/1ppppppr/1p5p/8/8/1P6/1PPPPPPP/nRBQKB1R b K - 0 1")
    tb.push(chess.Move(chess.A8, ra_dst))
    m2_mv = chess.Move.from_uci(m2_uci) if m2_uci else None
    m3_mv = chess.Move.from_uci(m3_uci) if m3_uci else None
    if m2_mv: tb.push(m2_mv)
    if m3_mv: tb.push(m3_mv)
    exp_fen = tb.board_fen()
    exp_ep = tb.ep_square if tb.has_legal_en_passant() else None

    cap_modes = [(chess.A2, chess.B3, [(chess.A2, chess.B3)] + ([(chess.B3, chess.B4)] if m2_uci == "b3b4" else []))]
    if m2_uci == "b3b4":
        cap_modes.append((chess.A3, chess.B4, [(chess.A2, chess.A3), (chess.A3, chess.B4)]))

    for cap_fr, cap_to, w_a2 in cap_modes:
        extra_f = set()
        if m2_mv: extra_f.add(m2_mv.to_square)
        if m3_mv: extra_f.add(m3_mv.to_square)
        if cap_fr == chess.A3: extra_f.add(chess.A3)
        for wp_avoid_m2 in (True, False):
            ef = extra_f if wp_avoid_m2 else set()
            wp_b6 = kpath(chess.B1, chess.B6, (base_forb | ef | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | {cap_to, chess.B3, chess.H6, chess.A5}) - {chess.B1, chess.B6})
            if wp_b6 is None: continue
            wp_g8 = kpath(chess.G1, chess.H6, (base_forb | ef | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | {cap_to, chess.B3, chess.B6, chess.A5} | {t for _, t in wp_b6}) - {chess.G1, chess.H6})
            if wp_g8 is None: continue
            wp_g8 = wp_g8 + [(chess.H6, chess.G8)]
            bp_a1 = kpath(chess.B8, chess.A1, (base_forb | ef | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {chess.B6, chess.H6, chess.A5} | {t for _, t in wp_b6} | {t for _, t in wp_g8}) - {chess.B8, chess.A1})
            bp_cap = kpath(chess.G8, cap_to, (base_forb | ef | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {chess.B6, chess.H6, chess.A5, chess.A1} | {t for _, t in wp_b6} | {t for _, t in wp_g8}) - {chess.G8, cap_to})
            if None in (bp_a1, bp_cap): continue

            m2_opts = [[]] if (not m2_mv or m2_uci == "b3b4") else [[(m2_mv.from_square, m2_mv.to_square)]]
            if m2_mv and m2_uci != "b3b4":
                if abs(m2_mv.to_square - m2_mv.from_square) == 16:
                    mid = (m2_mv.from_square + m2_mv.to_square) // 2
                    m2_opts.append([(m2_mv.from_square, mid), (mid, m2_mv.to_square)])
                if m2_mv.from_square == chess.C2: m2_opts.append([(m2_mv.from_square, m2_mv.to_square), (chess.D1, chess.C2), (chess.C2, chess.D1)])
                elif m2_mv.from_square == chess.D2: m2_opts.append([(m2_mv.from_square, m2_mv.to_square), (chess.D1, chess.D2), (chess.D2, chess.D1)])
                elif m2_mv.from_square == chess.E2: m2_opts.append([(m2_mv.from_square, m2_mv.to_square), (chess.D1, chess.E2), (chess.E2, chess.D1)])
                elif m2_mv.from_square == chess.G2: m2_opts.append([(m2_mv.from_square, m2_mv.to_square), (chess.F1, chess.G2), (chess.G2, chess.F1)])

            wp_b6_long = wp_b6[:2] + [(wp_b6[1][1], wp_b6[0][1]), (wp_b6[0][1], wp_b6[1][1])] + wp_b6[2:]
            w_opts = [
                (wp_b6, [(chess.A1, chess.B1)], wp_g8),
                (wp_b6_long, [(chess.A1, chess.B1)], wp_g8),
                (wp_b6, [(chess.A1, chess.B1), (chess.B1, chess.A1), (chess.A1, chess.B1)], wp_g8),
                (wp_b6, [(chess.A1, chess.B1)], [(chess.G1, chess.F3), (chess.F3, chess.G1)] + wp_g8),
            ]
            ra_final = ra_dst
            b_h_seq = [(chess.H7, chess.H6), (chess.H8, chess.H7)]
            b_m3_opts = [[]]
            if m3_mv:
                if m3_mv.from_square == ra_dst:
                    ra_final = m3_mv.to_square
                elif m3_mv == chess.Move(chess.H7, chess.H8):
                    b_h_seq = [(chess.H7, chess.H6)]
                elif m3_mv == chess.Move(chess.H6, chess.H5):
                    b_h_seq = [(chess.H7, chess.H6), (chess.H8, chess.H7), (chess.H6, chess.H5)]
                elif m3_mv == chess.Move(chess.B6, chess.B5):
                    b_m3_opts = [[(chess.B6, chess.B5)]]
                else:
                    b_m3_opts = [[(m3_mv.from_square, m3_mv.to_square)]]
                    if abs(m3_mv.to_square - m3_mv.from_square) == 16:
                        mid = (m3_mv.from_square + m3_mv.to_square) // 2
                        b_m3_opts.append([(m3_mv.from_square, mid), (mid, m3_mv.to_square)])

            if ra_final == chess.A8:
                ra_opts = [[], [(chess.A8, chess.A5), (chess.A5, chess.A8)], [(chess.A8, chess.A5), (chess.A5, chess.A4), (chess.A4, chess.A8)]]
            else:
                mid_ra = chess.A5 if ra_final != chess.A5 else chess.A4
                ra_opts = [[(chess.A8, ra_final)], [(chess.A8, mid_ra), (mid_ra, ra_final)]]

            for w0, w1, w2 in w_opts:
              for wm2 in m2_opts:
                for ra_seq in ra_opts:
                  for bm3 in b_m3_opts:
                    w_streams = [w0, w1, w2, w_a2] + ([wm2] if wm2 else [])
                    if m3_uci == "b6b5":
                        b_streams = [bp_a1, bp_cap, [(chess.A7, chess.B6), (chess.B6, chess.B5)] + ra_seq, b_h_seq]
                    else:
                        b_streams = [bp_a1, bp_cap, [(chess.A7, chess.B6)] + ra_seq, b_h_seq] + ([bm3] if bm3 else [])
                    nw = sum(len(s) for s in w_streams); nb = sum(len(s) for s in b_streams)
                    if start_white and target_turn == chess.WHITE and nw != nb: continue
                    if (not start_white) and target_turn == chess.WHITE and nb != nw + 1: continue
                    if start_white and target_turn == chess.BLACK and nw != nb + 1: continue
                    if (not start_white) and target_turn == chess.BLACK and nw != nb: continue
                    cap_w_idx = 0 if cap_fr == chess.A2 else 1
                    seen = set()
                    def dfs(b, wi, bi, cw, hist):
                        if sum(wi) == nw and sum(bi) == nb:
                            ep = b.ep_square if b.has_legal_en_passant() else None
                            if b.board_fen() == exp_fen and b.turn == target_turn and (b.castling_rights & chess.BB_H1) and ep == exp_ep:
                                return hist, b
                            return None
                        key = (wi, bi, cw)
                        if key in seen: return None
                        seen.add(key)
                        streams, idx = (w_streams, wi) if cw else (b_streams, bi)
                        for si in range(len(streams)):
                            if idx[si] >= len(streams[si]): continue
                            fr, to = streams[si][idx[si]]
                            m = chess.Move(fr, to)
                            if not b.is_legal(m) or b.is_castling(m): continue
                            expect_cap = (cw and si == 3 and idx[si] == cap_w_idx) or ((not cw) and si == 2 and idx[si] == 0)
                            if b.is_capture(m) != expect_cap: continue
                            b2 = b.copy(stack=False); b2.push(m)
                            nidx = list(idx); nidx[si] += 1; nidx = tuple(nidx)
                            res = dfs(b2, nidx if cw else wi, bi if cw else nidx, not cw, hist + [m.uci()])
                            if res: return res
                        return None
                    b0 = chess.Board(); b0.turn = start_white
                    res = dfs(b0, (0,)*len(w_streams), (0,)*len(b_streams), start_white, [])
                    if res: return res
    return None

tasks = [(chess.A3, None, None, chess.WHITE)] + [
    (chess.A2, m2, None, chess.BLACK) for m2 in
    ["c2c3","c2c4","d2d3","d2d4","e2e3","e2e4","f2f4","g2g3","g2g4","h2h4"]
]
for m2 in ["f2f3", "h2h3", "b3b4"]:
    tb = chess.Board("r1bqkbN1/1ppppppr/1p5p/8/8/1P6/1PPPPPPP/nRBQKB1R b K - 0 1")
    tb.push(chess.Move.from_uci("a8a2"))
    tb.push(chess.Move.from_uci(m2))
    for m3 in sorted(tb.legal_moves, key=lambda x: x.uci()):
        if tb.is_capture(m3): continue
        tasks.append((chess.A2, m2, m3.uci(), chess.WHITE))

out = []
for ra_dst, m2, m3, tt in tasks:
    rw = solve_r222_leaf(ra_dst, m2, m3, True, tt)
    rb = solve_r222_leaf(ra_dst, m2, m3, False, tt)
    assert rw is not None and rb is not None, (ra_dst, m2, m3, rw is not None, rb is not None)
    mw, bw = rw; mb, bb = rb
    # Full FIDE-draw-free verification with stack!
    for sw, mvs in [(True, mw), (False, mb)]:
        b = chess.Board(); b.turn = sw
        for u in mvs:
            mv = chess.Move.from_uci(u)
            assert b.is_legal(mv) and not b.is_castling(mv) and mv.promotion is None
            b.push(mv)
            assert not b.is_seventyfive_moves() and not b.is_fivefold_repetition()
        assert b.board_fen() == bw.board_fen() and b.turn == tt
    lbl = "a8" + chess.square_name(ra_dst) + "_" + (m2 or "d1") + ("_" + m3 if m3 else "")
    tc = "W" if tt else "B"
    out.append(f"106 222 02 {lbl} {tc} W | " + " ".join(mw))
    out.append(f"106 222 02 {lbl} {tc} B | " + " ".join(mb))

(D / "b2_r222_games.cert").write_text("\n".join(out) + "\n")
print(f"VERIFIED ALL {len(tasks)} / {len(tasks)} Root #222 targets -> wrote {len(out)} full FIDE-draw-free games to b2_r222_games.cert!")
