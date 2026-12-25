"""Generate and verify ALL Mode-3 explicit FIDE-draw-free full games from chess.Board()
(BOTH White-first AND Black-first starters, exact castling rights, 0 EP, end turn = WHITE)
covering EVERY connected component of all 36 Mode-3 `Y+8` jobs of III-preD `3b`:
  - Base parity components 0 & 1 (raw=0, KQkq) for all 8 patterns
  - Isolated-pair components:
      * raw=0   u={g1, h3} (KQkq) — all 8 patterns
      * raw=125 u={h1, g3} (Qqk, tL!=2) — all 8 patterns
      * raw=25  u={a1, b3} (Kqk, tL!=1) — all 8 patterns
      * raw=0   u={b8, h4} & {c6, h4} (KQkq) — h7g6f5 g7g6 (isolated h4 square!)
"""
from pathlib import Path
from collections import deque
import chess

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")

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

def build_mode3_game(X, Y, Z, D_from, D_to, start_white, target_u, rook_mv=None, req_cr=chess.BB_CORNERS):
    """Build explicit FIDE-draw-free game from chess.Board(turn=start_white) ending at:
       - Mode-3 3b pawn layout (X->Y->Z + D_from->D_to)
       - Optional rook_mv (e.g. (H1,G1) for raw=125 or (A1,B1) for raw=25)
       - Black knights at exact unordered pair `target_u = (tu1, tu2)`
       - 0 White knights, castling_rights >= req_cr, 0 EP, turn = WHITE!
    """
    if D_from == chess.B7:
        tri = [(chess.C8, chess.B7), (chess.B7, chess.A6), (chess.A6, chess.C8)]
    elif D_from == chess.E7:
        tri = [(chess.F8, chess.E7), (chess.E7, chess.D6), (chess.D6, chess.F8)]
    elif D_from == chess.G7:
        tri = [(chess.F8, chess.G7), (chess.G7, chess.H6), (chess.H6, chess.F8)]
    tri_sqs = {u for a, b_ in tri for u in (a, b_)}
    final_cap_from = X if D_to == Y else (X - 8)
    final_cap_to = Y if D_to == Y else (Y - 8)
    tu1, tu2 = target_u

    # Note: for target_u containing h4 on h7g6f5 g7g6, Black MUST reach h4 BEFORE D_from->Y (g7-g6) or YxZ (g6xf5)!
    # In fact, routing BOTH Black knights to target_u BEFORE YxZ (while White still has both Nb1 & Ng1 free!) works universally
    # EXCEPT we need one Black knight to stay free for shuttling if needed — OR White always shuttles its 2nd knight k2!
    # Wait: if White has k2 free to shuttle, White only needs k2 to have >= 0 shuttle pairs, so if Black has MORE moves
    # than White, White pads with k2<->w_sh! What if White has MORE moves than Black? Then Black shuttles ONE knight BEFORE parking it!
    for bk_assign in [(chess.B8, chess.G8), (chess.G8, chess.B8)]:
        b_src1, b_src2 = bk_assign
        for k1, k2 in [(chess.B1, chess.G1), (chess.G1, chess.B1)]:
            # If rook_mv == (H1, G1), k1 must move off G1 first; if rook_mv == (A1, B1), k1 must move off B1 first!
            if rook_mv and k2 == (chess.G1 if rook_mv == (chess.H1, chess.G1) else chess.B1):
                continue  # make k1 be the knight on the rook's destination square so k1 leaves FIRST!
            base_forb = set(range(0, 16)) | set(range(48, 64))
            for avoid_mode in (0, 1, 2):
              # Build paths with optional mutual path avoidance so wp and bp never collide mid-flight!
              fw1 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | tri_sqs | {tu1, tu2, Y, final_cap_to, X-8, k2}) - {k1, Z}
              fw2 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E8])) | {tu1, tu2, Z, X-8, k1}) - {k2, final_cap_to}
              fb1 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {k1, k2, b_src2, Z, Y, final_cap_to, X - 8}) - {b_src1, tu1}
              fb2 = (base_forb | set(chess.scan_forward(chess.BB_KNIGHT_ATTACKS[chess.E1])) | {k1, k2, tu1, Z, Y, final_cap_to, X - 8}) - {b_src2, tu2}
              if tu1 == chess.H4: fb1 -= {chess.F5, chess.G6}
              if tu2 == chess.H4: fb2 -= {chess.F5, chess.G6}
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

              used_sq = {s for _, s in wp1} | {s for _, s in wp2} | {s for _, s in bp1} | {s for _, s in bp2} | {tu1, tu2, Z, Y, final_cap_to, X-8} | tri_sqs
              w_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k2])
                            if 16 <= s < 48 and s not in used_sq and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[s])]
              if not w_sh_cands:
                  w_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[k2])
                                if 16 <= s < 48 and s not in {tu1, tu2, Z, Y, final_cap_to, X-8} and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[s])]
              if not w_sh_cands: continue
              b_sh_cands = [s for s in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[b_src2])
                            if 16 <= s < 48 and s not in {tu1, tu2, Z, Y, final_cap_to, X-8} and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[s])]
              b_sh_list = b_sh_cands if b_sh_cands else [None]

              for w_sh in w_sh_cands:
                for b_sh in b_sh_list:
                  if b_sh == w_sh: continue
                  for tri_p in (0, 1, 3):
                    for x_p in ([0] if D_to == Y else [1, 3]):
                      for bp2_p in ([1] if tu2 == chess.H4 else [1, 3]):
                        for pad_first in (False, True):
                          if tri_p == 3 and any(t in tri_sqs for _, t in wp2): continue
                          w1 = [wp1[0]] + ([rook_mv] if rook_mv else []) + wp1[1:]
                          b1 = []
                          if tu1 == chess.H4: b1 += bp1
                          if tu2 == chess.H4: b1 += bp2
                          b1.append((D_from, Y))
                          if tri_p == 1: b1 += tri
                          if x_p == 1: b1.append((X, X - 8))
                          if tu1 != chess.H4: b1 += bp1
                          if tu2 != chess.H4 and bp2_p == 1: b1 += bp2

                          w3 = list(wp2)
                          b3 = []
                          if tri_p == 3: b3 += tri
                          if x_p == 3: b3.append((X, X - 8))
                          if bp2_p == 3: b3 += bp2

                          diff1 = 1 if start_white else 0
                          if (len(w1) - len(b1) - diff1) % 2 != 0: continue
                          if (len(w3) - len(b3) - 1) % 2 != 0: continue
                          if len(w1) > len(b1) + diff1 and b_sh is None: continue
                          if len(w3) > len(b3) + 1 and (bp2_p != 3 or b_sh is None): continue

                          w1_pad = list(w1)
                          b1_pad = list(b1)
                          while len(w1_pad) < len(b1_pad) + diff1:
                              if pad_first: w1_pad = [(k2, w_sh), (w_sh, k2)] + w1_pad
                              else: w1_pad.extend([(k2, w_sh), (w_sh, k2)])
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
                              and len(b.pieces(chess.KNIGHT, chess.WHITE)) == 0):
                              return moves, b
    raise RuntimeError(f"Failed {(X, Y, Z, D_from, D_to, start_white, target_u, rook_mv)}")

specs = [
    ("a7b6c5", chess.A7, chess.B6, chess.C5, chess.B7, chess.B6),
    ("a7b6c5", chess.A7, chess.B6, chess.C5, chess.B7, chess.B5),
    ("h7g6f5", chess.H7, chess.G6, chess.F5, chess.G7, chess.G6),
    ("h7g6f5", chess.H7, chess.G6, chess.F5, chess.G7, chess.G5),
    ("f7e6d5", chess.F7, chess.E6, chess.D5, chess.E7, chess.E6),
    ("f7e6d5", chess.F7, chess.E6, chess.D5, chess.E7, chess.E5),
    ("f7g6h5", chess.F7, chess.G6, chess.H5, chess.G7, chess.G6),
    ("f7g6h5", chess.F7, chess.G6, chess.H5, chess.G7, chess.G5),
]

out_lines = []
for name, X, Y, Z, Df, Dt in specs:
    # Base 2 parity components + 3 isolated-corner components!
    alt_sq = chess.C6 if chess.C6 not in (Y, Z, Dt) else chess.F6
    alt_pair = (chess.C6, chess.G8) if alt_sq == chess.C6 else (chess.B8, chess.F6)
    tasks = [
        (0,   (chess.B8, chess.G8), None, chess.BB_CORNERS, "base0"),
        (0,   alt_pair,             None, chess.BB_CORNERS, "base1"),
        (0,   (chess.G1, chess.H3), None, chess.BB_CORNERS, "iso_g1h3"),
        (125, (chess.H1, chess.G3), (chess.H1, chess.G1), chess.BB_A1 | chess.BB_A8 | chess.BB_H8, "iso_h1g3"),
        (25,  (chess.A1, chess.B3), (chess.A1, chess.B1), chess.BB_H1 | chess.BB_A8 | chess.BB_H8, "iso_a1b3"),
    ]
    if name == "h7g6f5" and Dt == chess.G6:
        tasks.append((0, (chess.H4, chess.B8), None, chess.BB_CORNERS, "iso_h4_0"))
        tasks.append((0, (chess.H4, chess.C6), None, chess.BB_CORNERS, "iso_h4_1"))
    for raw_id, tu, rmv, req, lbl in tasks:
        mw, bw = build_mode3_game(X, Y, Z, Df, Dt, True, tu, rmv, req)
        mb, bb = build_mode3_game(X, Y, Z, Df, Dt, False, tu, rmv, req)
        assert bw.board_fen() == bb.board_fen() and bw.turn == bb.turn == chess.WHITE
        out_lines.append(f"{name} {X} {Y} {Z} {Df} {Dt} {raw_id} {lbl} W | {' '.join(mw)}")
        out_lines.append(f"{name} {X} {Y} {Z} {Df} {Dt} {raw_id} {lbl} B | {' '.join(mb)}")
    print(f"OK {name} {chess.square_name(Df)}{chess.square_name(Dt)}: ALL {len(tasks)} components x 2 starters verified!")

(D / "seeds_3b_mode3.txt").write_text("\n".join(out_lines) + "\n")
print(f"TOTAL: Wrote {len(out_lines)} verified full chess.Board() games to seeds_3b_mode3.txt!")
