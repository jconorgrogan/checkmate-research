#!/usr/bin/env python3
"""
Exact routes.py-style 1-ply / 3-ply / 5-ply + Depth-2 Continuation Closer for ALL 3,098
small non-corner dead-end sinks of qxp_castling.cpp!

Uses pure python-chess (assert __debug__, no -O) with EXACT board+turn+castling+EP key matching
(identical rigor to Checkmate-31-Equality/s5/routes.py!).
Writes machine-verifiable summary & any remaining open branches for audit.
"""
assert __debug__, "Must run without -O!"
import chess
import time
from collections import Counter
from pathlib import Path

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")
HOME = [56, 63, 0, 7]
MULT = [1, 5, 25, 125]
bits = chess.scan_forward

def req_rights(tu: int, tl: int) -> int:
    m = 0
    if tu == 1: m |= chess.BB_A8
    if tu == 2: m |= chess.BB_H8
    if tl == 1: m |= chess.BB_A1
    if tl == 2: m |= chess.BB_H1
    return m

def key(b: chess.Board):
    return (b.occupied_co[0], b.occupied_co[1], b.knights, b.pawns, b.rooks,
            b.kings, b.bishops, b.queens, b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)

def stage(b: chess.Board, x: int, z: int) -> chess.Board:
    a = b.copy(stack=False)
    a.set_piece_at(z, a.remove_piece_at(x))
    return a

def rev(m: chess.Move) -> chess.Move:
    return chess.Move(m.to_square, m.from_square)

def run_seq(b: chess.Board, seq, p: chess.Board) -> bool:
    q = b.copy(stack=False)
    for m in seq:
        if not q.is_legal(m) or q.is_capture(m):
            return False
        q.push(m)
    return key(q) == key(p)

def build_qxp_board(tag: str, d: int, s: int, r: int, bu: int, bv: int) -> chess.Board:
    kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
    is_q = (kind == 'Q')
    l = 1 if d < 32 else 0
    r0 = r % 625
    dv = [r0 % 5, (r0 // 5) % 5, (r0 // 25) % 5, (r0 // 125) % 5]
    fu = (r // 625) & 1
    fl = (r // 1250) & 1
    kd1 = r // 2500

    b = chess.Board()
    b.castling_rights = req_rights(tu, tl)
    for sq in (1, 6, 57, 62, 0, 7, 56, 63, 3 if is_q else 5):
        b.remove_piece_at(sq)
    if kd1:
        b.set_piece_at(3, b.remove_piece_at(4))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j in range(4):
        h = HOME[j]
        col = chess.WHITE if j >= 2 else chess.BLACK
        v = dv[j]
        if (h ^ 8) != s and v >= 2:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        rsq = h ^ (8 if v == 4 else (1 if v in (1, 3) else 0))
        b.set_piece_at(rsq, chess.Piece(chess.ROOK, col))
    if fu: b.set_piece_at(45, b.remove_piece_at(53))
    if fl: b.set_piece_at(21, b.remove_piece_at(13))
    for sq in bits(bu): b.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.BLACK))
    for sq in bits(bv): b.set_piece_at(sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    b.turn = chess.WHITE if (1 - l) == 1 else chess.BLACK
    assert b.is_valid() and not b.is_check() and len(b.piece_map()) == 30
    return b

OO_CYCS = [
    [chess.Move.from_uci(u) for u in ("g1h1", "f1e1", "e1g1", "g1f1", "h1g1")],
    [chess.Move.from_uci(u) for u in ("g1h2", "f1e1", "e1g1", "g1f1", "h2g1")],
]

def main():
    t0 = time.time()
    sinks = []
    sink_keys = set()
    with open(OUT_DIR / "qxp_all_3098_sinks.txt") as f:
        for ln in f:
            tag, dname, d, s, r, bu, bv, iw = ln.split()
            d, s, r, bu, bv = int(d), int(s), int(r), int(bu), int(bv)
            sinks.append((tag, dname, d, s, r, bu, bv))
            sink_keys.add((tag, d, s, r, bu, bv))
    assert len(sinks) == 3098

    total = Counter()
    open_sinks = []
    oo_certs = []

    for tag, dname, d, s, r, bu, bv in sinks:
        kind, tu, tl = tag[0], int(tag[1]), int(tag[2])
        is_q = (kind == 'Q')
        req = req_rights(tu, tl)
        l = 1 if d < 32 else 0
        org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
        is_adv = (org != s)
        is_edge_home = (org in (8, 15, 48, 55))
        corner_sq = (org ^ 8) if is_edge_home else -1
        ban_mask = (0 if is_adv else (1 << org)) | ((1 << corner_sq) if is_edge_home else 0)

        b = build_qxp_board(tag, d, s, r, bu, bv)
        assert not b.is_checkmate()
        own = b.turn

        def valid_same_frame(a: chess.Board) -> bool:
            kn = a.knights
            if ban_mask & kn: return False
            if a.was_into_check() or a.is_check(): return False
            au = a.occupied_co[chess.BLACK] & kn
            av = a.occupied_co[chess.WHITE] & kn
            if is_q and tl == 2 and d == 17 and s == 10 and au == 1: return False
            if (not is_q) and tl == 2 and d == 23 and s == 14 and au == 64: return False
            return (tag, d, s, r, au, av) not in sink_keys

        # Step 1: Collect all quiet, reservation-preserving moves `m` on `b` (INCLUDING legal O-O on B*2!)
        moves = {}
        oo_moves = {}
        for m in b.legal_moves:
            if b.is_capture(m):
                total['cap'] += 1; continue
            p = b.copy(stack=False); p.push(m)
            if b.is_castling(m):
                # Executing reserved O-O on B*2 MUST be explicitly proved closed (NEVER skipped!).
                assert tag[0] == 'B' and tl == 2 and m.uci() == 'e1g1'
                oo_moves[m] = p
                continue
            if (p.castling_rights & req) != req:
                total['tagdrop'] += 1; continue
            if p.is_check():
                assert not p.is_checkmate(), f"MATE at {tag} {dname} {r} {m.uci()}"
                for n in p.legal_moves:
                    if p.is_capture(n): continue
                    q = p.copy(stack=False); q.push(n)
                    if (q.castling_rights & req) == req:
                        break
                else:
                    total['chk_forced'] += 1
                    continue
            if b.piece_type_at(m.from_square) == chess.KNIGHT:
                for z in bits(chess.BB_KNIGHT_ATTACKS[m.to_square] & ~b.occupied & ~ban_mask):
                    a = stage(b, m.from_square, z)
                    if valid_same_frame(a) and run_seq(a, [chess.Move(z, m.to_square)], p):
                        total['1ply'] += 1; break
                else:
                    moves[m] = p
            else:
                moves[m] = p

        # Step 2: routes.py 5-ply & 3-ply knight staging!
        if moves:
            for x in b.pieces(chess.KNIGHT, own):
                for w in bits(chess.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
                    if not moves: break
                    # 5-ply: own knight x -> w -> z, opponent wait move!
                    for z in bits(chess.BB_KNIGHT_ATTACKS[w] & ~b.occupied & ~ban_mask):
                        a = stage(b, x, z)
                        if not valid_same_frame(a): continue
                        q = a.copy(stack=False); q.turn = not q.turn
                        for wait in q.legal_moves:
                            if q.piece_type_at(wait.from_square) in (chess.PAWN, chess.KING) or q.is_capture(wait):
                                continue
                            # Check wait preserves req rights!
                            qw = q.copy(stack=False); qw.push(wait)
                            if (qw.castling_rights & req) != req: continue
                            for m, p in list(moves.items()):
                                if m.from_square == x: continue
                                if run_seq(a, [m, wait, chess.Move(z, w), rev(wait), chess.Move(w, x)], p):
                                    total['5ply'] += 1; del moves[m]
                            if not moves: break
                        if not moves: break
                    if not moves: break
                    # 3-ply: own knight x -> w, opp knight k -> z!
                    if (ban_mask >> w) & 1: continue
                    for k in b.pieces(chess.KNIGHT, not own):
                        for z in bits(chess.BB_KNIGHT_ATTACKS[k] & ~b.occupied & ~ban_mask & ~(1 << w)):
                            a = stage(stage(b, x, w), k, z)
                            if not valid_same_frame(a): continue
                            for m, p in list(moves.items()):
                                if m.from_square == x: continue
                                if run_seq(a, [m, chess.Move(z, k), chess.Move(w, x)], p):
                                    total['3ply'] += 1; del moves[m]
                            if not moves: break
                        if not moves: break

        # Step 2b: Close EVERY legal O-O (`e1g1`) explicitly via exact `run_seq` (3/5-ply or 11-ply Kh1/Kh2 5-cycle)!
        for oo_m, p_oo in list(oo_moves.items()):
            closed_oo = False
            req_p = p_oo.castling_rights
            opp_waits = []
            for wm in p_oo.legal_moves:
                if p_oo.piece_type_at(wm.from_square) in (chess.PAWN, chess.KING) or p_oo.is_capture(wm):
                    continue
                pw = p_oo.copy(stack=False); pw.push(wm)
                if (pw.castling_rights & req_p) != req_p or pw.is_check():
                    continue
                opp_waits.append(wm)
            for k in b.pieces(chess.KNIGHT, not own):
                for z in bits(chess.BB_KNIGHT_ATTACKS[k] & ~b.occupied & ~ban_mask):
                    a = stage(b, k, z)
                    if not valid_same_frame(a):
                        continue
                    for cyc in OO_CYCS:
                        for wm in opp_waits:
                            seq = [oo_m, chess.Move(z, k), cyc[0], wm, cyc[1], rev(wm), cyc[2], wm, cyc[3], rev(wm), cyc[4]]
                            if run_seq(a, seq, p_oo):
                                total['oo_11ply_cyc'] += 1
                                oo_certs.append(f"{tag} {dname} {d} {s} {r} {bu} {bv} | {a.fen()} | {' '.join(mv.uci() for mv in seq)}")
                                closed_oo = True
                                break
                        if closed_oo: break
                    if closed_oo: break
                if closed_oo: break
            if not closed_oo:
                moves[oo_m] = p_oo

        if not moves:
            total['SINKS_CLOSED'] += 1
        else:
            total['SINKS_OPEN'] += 1
            open_sinks.append((tag, dname, d, s, r, bu, bv, [m.uci() for m in moves]))

    assert total['oo_11ply_cyc'] == 338, dict(total)
    (OUT_DIR / "qxp_d1_oo_338.cert").write_text('\n'.join(oo_certs) + '\n')
    print(f"DONE in {time.time() - t0:.2f}s! Totals: {dict(total)}")
    print(f"Closed {total['SINKS_CLOSED']} / 3098 sinks! Remaining open sinks: {len(open_sinks)}")
    by_pat = Counter()
    for tag, dname, d, s, r, bu, bv, ms in open_sinks:
        us = tuple(chess.square_name(i) for i in bits(bu))
        ls = tuple(chess.square_name(i) for i in bits(bv))
        by_pat[(us, ls, d < 32)] += 1
    print("Remaining open sinks by (U, L, is_lower_cap):")
    for k, v in by_pat.most_common(20):
        print(f"  {v:4d}x  U={k[0]} L={k[1]} l={k[2]}")
    for x in open_sinks[:10]:
        print("  EX:", x[:5], "moves:", x[7][:8])
    with open(OUT_DIR / "qxp_sinks_after_routes.txt", "w") as f:
        for tag, dname, d, s, r, bu, bv, ms in open_sinks:
            f.write(f"{tag} {dname} {d} {s} {r} {bu} {bv} | {' '.join(ms)}\n")

if __name__ == "__main__":
    main()
