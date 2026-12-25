#!/usr/bin/env python3
"""Build low-rank doubled-pawn prefixes: (Ph2,Ph3,Pg3,BL,n) and (Pa2,Pa3,Pb3,BD,n)."""
import chess, random
from build_kpb_pass3 import verify_prefix_strict, shortest_step_toward, board_sig_tokens

assert __debug__

def build_shift(side):
    # side == 'h': keep Ph2 frozen, g2xh3, f2xg3, Bf1 (BL), nb8/g8
    # side == 'a': keep Pa2 frozen, b2xa3, c2xb3, Bc1 (BD), nb8/g8
    for attempt in range(400):
        rng = random.Random(99001 + attempt * 17 + (0 if side == 'h' else 7))
        b = chess.Board()
        moves = []
        sq_id, id_sq = {}, {}
        for pid, (sq, _) in enumerate(sorted(b.piece_map().items())):
            sq_id[sq] = pid; id_sq[pid] = sq

        if side == 'h':
            kept = {sq_id[chess.E1], sq_id[chess.E8], sq_id[chess.H2], sq_id[chess.G2], sq_id[chess.F2], sq_id[chess.F1], sq_id[chess.B8]}
            frozen = {sq_id[chess.H2]}
            tasks = [(sq_id[chess.G2], chess.H3), (sq_id[chess.F2], chess.G3)]
            f1 = 4  # e2e4
            expect = sorted(["BL", "Pg", "Ph", "Ph", "n"])
        else:
            kept = {sq_id[chess.E1], sq_id[chess.E8], sq_id[chess.A2], sq_id[chess.B2], sq_id[chess.C2], sq_id[chess.C1], sq_id[chess.G8]}
            frozen = {sq_id[chess.A2]}
            tasks = [(sq_id[chess.B2], chess.A3), (sq_id[chess.C2], chess.B3)]
            f1 = 4  # e2e4
            expect = sorted(["BD", "Pa", "Pa", "Pb", "n"])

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
        sac_b = [sq_id[chess.D8], sq_id[chess.A8]]
        w_sweep = sq_id[chess.D1]
        temp_protect = {w_sweep} | set(sac_b)
        spec_ids = {t[0] for t in tasks}
        t_idx = 0
        phase = "CLEAR"
        ok = True

        for step in range(320):
            if b.halfmove_clock >= 44 or b.is_game_over(claim_draw=False): ok = False; break
            unwanted = [i for i in id_sq if i not in kept and i not in temp_protect]
            if phase == "CLEAR" and not unwanted: phase = "SPECIAL"
            if phase == "SPECIAL" and t_idx >= len(tasks):
                temp_protect.clear(); phase = "CLEANUP"
            if phase == "CLEANUP" and not [i for i in id_sq if i not in kept]:
                phase = "RIGHTS"

            if phase == "RIGHTS":
                cr, toks = board_sig_tokens(b)
                if cr == 0 and toks == expect and not b.has_legal_en_passant() and not b.is_check():
                    break
                leg = list(b.legal_moves)
                chosen = None
                if b.turn == chess.WHITE and (cr & 3):
                    for m in leg:
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m): chosen = m; break
                elif b.turn == chess.BLACK and (cr & 12):
                    for m in leg:
                        if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m): chosen = m; break
                if chosen is None:
                    cands = [m for m in leg if sq_id[m.from_square] not in frozen and not b.is_capture(m) and not m.promotion and b.piece_at(m.from_square).piece_type != chess.PAWN]
                    if not cands: ok = False; break
                    chosen = rng.choice(cands)
                do_move(chosen); continue

            if b.turn == chess.WHITE and (b.castling_rights & (chess.BB_H1 | chess.BB_A1)) and step > 4:
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km: do_move(rng.choice(km)); continue
            if b.turn == chess.BLACK and (b.castling_rights & (chess.BB_H8 | chess.BB_A8)) and step > 4:
                km = [m for m in b.legal_moves if b.piece_at(m.from_square).piece_type == chess.KING and not b.is_capture(m) and not b.is_castling(m)]
                if km: do_move(rng.choice(km)); continue

            protected = kept | temp_protect
            valid = []
            for m in b.legal_moves:
                mid = sq_id[m.from_square]
                if mid in frozen: continue
                if b.piece_at(m.from_square).piece_type == chess.PAWN and mid in kept:
                    if mid not in spec_ids or phase != "SPECIAL": continue
                if b.is_capture(m):
                    csq = m.to_square + ((-8 if b.turn == chess.WHITE else 8) if b.is_en_passant(m) else 0)
                    cid = sq_id[csq]
                    if cid in protected:
                        if not (phase == "SPECIAL" and t_idx < len(tasks) and mid == tasks[t_idx][0] and m.to_square == tasks[t_idx][1] and cid in sac_b):
                            continue
                valid.append(m)
            if not valid: ok = False; break

            chosen = None
            if phase == "SPECIAL" and t_idx < len(tasks):
                pid, tgt = tasks[t_idx]
                if b.turn == chess.WHITE:
                    for m in valid:
                        if m.from_square == id_sq[pid] and m.to_square == tgt:
                            chosen = m; frozen.add(pid); t_idx += 1; break
                else:
                    asac = next((sid for sid in sac_b if sid in id_sq), None)
                    if asac is not None and id_sq[asac] != tgt:
                        ms = shortest_step_toward(b, id_sq[asac], {tgt}, {id_sq[i] for i in protected if i in id_sq and i != asac})
                        if ms in valid: chosen = ms
            if chosen is None:
                caps = [m for m in valid if b.is_capture(m) and not m.promotion and sq_id[m.from_square] not in spec_ids]
                if caps: chosen = rng.choice(caps)
            if chosen is None:
                enemy_unw = {id_sq[i] for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color != b.turn}
                own_unw = [i for i in id_sq if i not in protected and b.piece_at(id_sq[i]).color == b.turn]
                if enemy_unw:
                    cands = [(min(chess.square_distance(m.to_square, e) for e in enemy_unw) + rng.random(), m)
                             for m in valid if not m.promotion and sq_id[m.from_square] not in spec_ids]
                    if cands: cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
                elif own_unw:
                    eh = [id_sq[i] for i in id_sq if i not in frozen and b.piece_at(id_sq[i]).color != b.turn and not (b.piece_at(id_sq[i]).piece_type == chess.PAWN and i in kept)]
                    cands = [(min(chess.square_distance(m.to_square, e) for e in eh) + rng.random(), m)
                             for m in valid if not m.promotion and sq_id[m.from_square] in own_unw and eh]
                    if cands: cands.sort(key=lambda x: x[0]); chosen = cands[0][1]
            if chosen is None:
                non_kp = [m for m in valid if not m.promotion and sq_id[m.from_square] not in spec_ids]
                chosen = rng.choice(non_kp) if non_kp else rng.choice(valid)
            do_move(chosen)

        if not ok: continue
        cr, toks = board_sig_tokens(b)
        if cr != 0 or toks != expect or b.has_legal_en_passant() or b.is_check(): continue
        try:
            verify_prefix_strict(moves, 0)
            return moves
        except AssertionError:
            continue
    return None

out = []
for side in ('h', 'a'):
    m = build_shift(side)
    assert m is not None, f"Failed {side}"
    out.append(f"ppbb2_{side} " + " ".join(m))
    print(f"Built & verified ppbb2_{side} ({len(m)} plies)")
with open("prefixes_ppbb2.txt", "w") as f:
    for ln in out: f.write(ln + "\n")
