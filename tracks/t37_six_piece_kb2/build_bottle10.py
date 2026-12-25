#!/usr/bin/env python3
"""
Builds the 10 'King-in-a-Bottle' prefixes:
  kx8 sealed above Px7 + Px6 + px5, with White Bishop (L/D) and Black Knight n!
Strictly verified in python-chess 2.0.0 for BOTH White-first and reflected Black-first games.
"""
import chess, random
from build_kpb_pass3 import verify_prefix_strict, shortest_step_toward, board_sig_tokens

assert __debug__

SPECS = [
    (0, 'L'), (0, 'D'),
    (1, 'D'),
    (2, 'L'),
    (3, 'D'),
    (4, 'L'),
    (5, 'D'),
    (6, 'L'),
    (7, 'D'), (7, 'L'),
]

def build_bottle(fl, bcol):
    expect = sorted([f"B{bcol}", f"P{chess.FILE_NAMES[fl]}", f"P{chess.FILE_NAMES[fl]}", "n", f"p{chess.FILE_NAMES[fl]}"])
    kx_sq = chess.square(fl, 7)
    wp6_sq = chess.square(fl, 5)
    wp7_sq = chess.square(fl, 6)
    bp5_sq = chess.square(fl, 4)

    for attempt in range(1500):
        rng = random.Random(77701 + attempt * 31 + fl * 13 + (0 if bcol == 'D' else 1))
        b = chess.Board()
        moves = []
        sq_id, id_sq = {}, {}
        for pid, (sq, _) in enumerate(sorted(b.piece_map().items())):
            sq_id[sq] = pid; id_sq[pid] = sq

        kept, frozen = set(), set()
        kept.add(sq_id[chess.E1]); kept.add(sq_id[chess.E8])
        # White bishop
        kept.add(sq_id[chess.C1 if bcol == 'D' else chess.F1])
        # Black knight
        kept.add(sq_id[chess.B8 if fl >= 4 else chess.G8])

        # White pawn 1: original fl -> push to (fl, 5)
        wp1 = sq_id[chess.square(fl, 1)]
        kept.add(wp1)
        # White pawn 2: adjacent file -> push to rank 6, capture onto (fl, 6)
        w_adj = [af for af in (fl - 1, fl + 1) if 0 <= af < 8]
        wf2 = rng.choice(w_adj)
        wp2 = sq_id[chess.square(wf2, 1)]
        kept.add(wp2)
        # Black pawn: adjacent file -> push to rank 6 (0-based 5), capture onto (fl, 4)
        b_adj = [af for af in (fl - 1, fl + 1) if 0 <= af < 8]
        bf1 = rng.choice(b_adj)
        bp1 = sq_id[chess.square(bf1, 6)]
        kept.add(bp1)

        first_cands = [f for f in [4, 3, 2, 5, 1, 6, 0, 7] if f not in (fl, wf2)]
        f1 = 4 if 4 not in (fl, wf2) else first_cands[0]

        def do_move(m):
            assert b.is_legal(m)
            if m.to_square in sq_id:
                cid = sq_id.pop(m.to_square); del id_sq[cid]
            elif b.is_en_passant(m):
                csq = m.to_square + (-8 if b.turn == chess.WHITE else 8)
                cid = sq_id.pop(csq); del id_sq[cid]
            mid = sq_id.pop(m.from_square)
            sq_id[m.to_square] = mid; id_sq[mid] = m.to_square
            if b.is_castling(m):
                rf, rt = {chess.G1:(chess.H1,chess.F1), chess.C1:(chess.A1,chess.D1), chess.G8:(chess.H8,chess.F8), chess.C8:(chess.A8,chess.D8)}[m.to_square]
                rid = sq_id.pop(rf); sq_id[rt] = rid; id_sq[rid] = rt
            b.push(m); moves.append(m.uci())

        do_move(chess.Move(chess.square(f1, 1), chess.square(f1, 3)))

        w_sweep = sq_id[chess.D1]
        b_sweep = sq_id[chess.D8]
        sac_b = sq_id[chess.A8 if sq_id[chess.A8] not in kept else chess.H8]
        sac_w = sq_id[chess.A1 if sq_id[chess.A1] not in kept else chess.H1]
        temp_protect = {w_sweep, b_sweep, sac_b, sac_w}
        spec_pawns = {wp1, wp2, bp1}
        bk_id = sq_id[chess.E8]

        # Phases: CLEAR -> PARK_K -> WP1 -> WP2 -> BP1 -> CLEANUP -> RIGHTS
        phase = "CLEAR"
        ok = True

        for step in range(400):
            if b.halfmove_clock >= 44 or b.is_game_over(claim_draw=False): ok = False; break
            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted: phase = "PARK_K"
            if phase == "PARK_K" and id_sq[bk_id] == kx_sq:
                frozen.add(bk_id); phase = "WP1"
            if phase == "WP1" and id_sq[wp1] == wp6_sq:
                frozen.add(wp1); phase = "WP2"
            if phase == "WP2" and id_sq[wp2] == wp7_sq:
                frozen.add(wp2); phase = "BP1"
            if phase == "BP1" and id_sq[bp1] == bp5_sq:
                frozen.add(bp1); temp_protect.discard(w_sweep); temp_protect.discard(sac_b); temp_protect.discard(sac_w)
                phase = "CLEANUP"
            if phase == "CLEANUP":
                unw_w = [i for i in id_sq if i not in kept and b.piece_at(id_sq[i]).color == chess.WHITE]
                if not unw_w: temp_protect.clear()
                if not [i for i in id_sq if i not in kept]: phase = "RIGHTS"

            if phase == "RIGHTS":
                cr, toks = board_sig_tokens(b)
                if cr == 0 and toks == expect and not b.has_legal_en_passant() and not b.is_check():
                    break
                leg = list(b.legal_moves)
                chosen = None
                if b.turn == chess.WHITE and (cr & 3):
                    for m in leg:
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m): chosen = m; break
                if chosen is None:
                    cands = [m for m in leg if sq_id[m.from_square] not in frozen and not b.is_capture(m) and not m.promotion]
                    if not cands: ok = False; break
                    chosen = rng.choice(cands)
                do_move(chosen); continue

            if b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)) and step > 4:
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km: do_move(rng.choice(km)); continue
            if phase == "CLEAR" and b.turn == chess.BLACK and (b.castling_rights & (chess.BB_H8 | chess.BB_A8)) and step > 4:
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km: do_move(rng.choice(km)); continue

            protected = kept | temp_protect
            valid = []
            for m in b.legal_moves:
                mid = sq_id[m.from_square]
                if mid in frozen: continue
                if mid in spec_pawns and phase in ("CLEAR", "PARK_K"): continue
                if mid == wp2 and phase == "WP1": continue
                if mid == bp1 and phase in ("WP1", "WP2"): continue
                if b.is_capture(m):
                    csq = m.to_square + ((-8 if b.turn == chess.WHITE else 8) if b.is_en_passant(m) else 0)
                    cid = sq_id[csq]
                    if cid in protected:
                        ok_s = (phase == "WP2" and mid == wp2 and m.to_square == wp7_sq and cid == sac_b) or \
                               (phase == "BP1" and mid == bp1 and m.to_square == bp5_sq and cid == sac_w)
                        if not ok_s: continue
                valid.append(m)
            if not valid: ok = False; break

            chosen = None
            if phase == "PARK_K" and b.turn == chess.BLACK:
                ms = shortest_step_toward(b, id_sq[bk_id], {kx_sq}, {id_sq[i] for i in protected if i in id_sq and i != bk_id})
                if ms in valid: chosen = ms
            elif phase == "WP1" and b.turn == chess.WHITE:
                cur = id_sq[wp1]
                cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == fl and chess.square_rank(m.to_square) <= 5]
                if cands: chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                else:
                    bsq = cur + 8
                    if bsq in sq_id and b.piece_at(bsq).color == chess.WHITE:
                        bm = [m for m in valid if m.from_square == bsq]
                        if bm: chosen = rng.choice(bm)
            elif phase == "WP2":
                cur = id_sq[wp2]
                if b.turn == chess.WHITE:
                    if chess.square_rank(cur) == 5:
                        for m in valid:
                            if m.from_square == cur and m.to_square == wp7_sq: chosen = m; break
                    else:
                        cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == wf2 and chess.square_rank(m.to_square) <= 5]
                        if cands: chosen = max(cands, key=lambda m: chess.square_rank(m.to_square))
                else:
                    if sac_b in id_sq and id_sq[sac_b] != wp7_sq:
                        ms = shortest_step_toward(b, id_sq[sac_b], {wp7_sq}, {id_sq[i] for i in protected if i in id_sq and i != sac_b})
                        if ms in valid: chosen = ms
            elif phase == "BP1":
                cur = id_sq[bp1]
                if b.turn == chess.BLACK:
                    if chess.square_rank(cur) == 5:
                        for m in valid:
                            if m.from_square == cur and m.to_square == bp5_sq: chosen = m; break
                    else:
                        cands = [m for m in valid if m.from_square == cur and chess.square_file(m.to_square) == bf1 and chess.square_rank(m.to_square) >= 5]
                        if cands: chosen = min(cands, key=lambda m: chess.square_rank(m.to_square))
                else:
                    if sac_w in id_sq and id_sq[sac_w] != bp5_sq:
                        ms = shortest_step_toward(b, id_sq[sac_w], {bp5_sq}, {id_sq[i] for i in protected if i in id_sq and i != sac_w})
                        if ms in valid: chosen = ms

            if chosen is None:
                caps = [m for m in valid if b.is_capture(m) and not m.promotion and sq_id[m.from_square] not in spec_pawns]
                if caps: chosen = rng.choice(caps)
            if chosen is None:
                enemy_unw = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != b.turn}
                own_unw = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == b.turn]
                if enemy_unw:
                    cands = [(min(chess.square_distance(m.to_square, e) for e in enemy_unw) + rng.random(), m)
                             for m in valid if not m.promotion and sq_id[m.from_square] not in spec_pawns]
                    if cands: cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
                elif own_unw:
                    eh = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != b.turn and i not in spec_pawns]
                    cands = [(min(chess.square_distance(m.to_square, e) for e in eh) + rng.random(), m)
                             for m in valid if not m.promotion and sq_id[m.from_square] in own_unw and eh]
                    if cands: cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
            if chosen is None:
                non_sp = [m for m in valid if not m.promotion and sq_id[m.from_square] not in spec_pawns]
                chosen = rng.choice(non_sp) if non_sp else rng.choice(valid)
            do_move(chosen)

        if not ok: continue
        cr, toks = board_sig_tokens(b)
        pm = b.piece_map()
        if cr != 0 or toks != expect or b.has_legal_en_passant() or b.is_check(): continue
        if pm.get(kx_sq) != chess.Piece(chess.KING, chess.BLACK): continue
        if pm.get(wp6_sq) != chess.Piece(chess.PAWN, chess.WHITE): continue
        if pm.get(wp7_sq) != chess.Piece(chess.PAWN, chess.WHITE): continue
        if pm.get(bp5_sq) != chess.Piece(chess.PAWN, chess.BLACK): continue
        try:
            verify_prefix_strict(moves, 0)
            return moves, b.fen()
        except AssertionError:
            continue
    return None, None

out = []
for fl, bcol in SPECS:
    m, fen = build_bottle(fl, bcol)
    assert m is not None, f"Failed {fl} {bcol}"
    out.append(f"bottle_{chess.FILE_NAMES[fl]}{bcol} " + " ".join(m))
    print(f"Built & verified bottle_{chess.FILE_NAMES[fl]}{bcol} ({len(m)} plies): {fen}")
with open("prefixes_bottle10.txt", "w") as f:
    for ln in out: f.write(ln + "\n")
