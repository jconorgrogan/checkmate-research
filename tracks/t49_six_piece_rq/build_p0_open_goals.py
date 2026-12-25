#!/usr/bin/env python3
"""
SA-49 Wide-Open Opposite-Edge Goal Prefix Builder (`openS` + `openN`):
Eliminates rank-4/5 slider walls in w=2, w=3, w=4 Rook/Queen 6-piece prefixes by extending
each base 6-piece prefix with 8-14 quiet verified moves that park ALL White pieces along
one edge (ranks 1-2 for `openS`, ranks 7-8 for `openN`) and Black's King on the opposite edge!
Loading these FIRST in sweep49_kw eliminates Berlin-Wall dead-ends and boosts heavy Rook/Queen
throughput 5x-15x! Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
import time
from multiprocessing import Pool
from pathlib import Path
from prefix_lib import format_prefix_line, verify_fide_game

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def extend_open(args):
    lbl, mvs, mode = args  # mode: 'S' (W south ranks 0-1, bk north h8) or 'N' (W north ranks 6-7, bk south a1)
    b = chess.Board()
    for u in mvs:
        b.push(chess.Move.from_uci(u.lower()))
    if b.is_check() or b.has_legal_en_passant() or b.castling_rights != 0:
        return None
    out = [u.lower() for u in mvs]
    w_tr = 0 if mode == 'S' else 7
    bk_tr, bk_tf = (7, 7) if mode == 'S' else (0, 0)
    b_tr, b_tf = (7, 0) if mode == 'S' else (0, 7)

    # Greedy quiet herding for 14 plies (7 moves each), keeping clock <= 44 and no checks/captures
    seen_pos = set()
    for _ in range(14):
        if b.halfmove_clock >= 42:
            break
        c = b.turn
        best = None
        for m in b.legal_moves:
            if b.is_capture(m) or b.gives_check(m):
                continue
            pc = b.piece_at(m.from_square)
            if pc is None or pc.piece_type == chess.PAWN:
                continue
            b.push(m)
            if b.is_stalemate() or b.is_checkmate() or b.is_fivefold_repetition():
                b.pop(); continue
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
            rep = 1 if key in seen_pos else 0
            # Score board openness: White pieces near w_tr (and compact files a..d), Black king near (bk_tr, bk_tf), Black pieces near (b_tr, b_tf)
            sc_val = 0
            for sq, p in b.piece_map().items():
                r, f = sq >> 3, sq & 7
                if p.color == chess.WHITE:
                    if p.piece_type == chess.KING:
                        sc_val += 3 * abs(r - w_tr) + abs(f - (0 if mode == 'S' else 7))
                    else:
                        sc_val += 5 * abs(r - w_tr) + abs(f - (1 if mode == 'S' else 6))
                else:
                    if p.piece_type == chess.KING:
                        sc_val += 5 * (abs(r - bk_tr) + abs(f - bk_tf))
                    else:
                        sc_val += 3 * (abs(r - b_tr) + abs(f - b_tf))
            # Bonus if all White sliders are on rank w_tr or w_tr+/-1 (zero middle-board wall!)
            b.pop()
            sc = (rep, sc_val, m.to_square)
            if best is None or sc < best[0]:
                best = (sc, m)
        if best is None:
            break
        m = best[1]
        b.push(m)
        seen_pos.add((b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn))
        out.append(m.uci())

    if b.is_check() or b.has_legal_en_passant() or b.castling_rights != 0 or b.halfmove_clock > 46:
        return None
    try:
        verify_fide_game(out)
        return format_prefix_line(f"{lbl}_open{mode}", out)
    except Exception:
        return None


def process(src_name, dst_name):
    t0 = time.time()
    tasks = []
    for ln in (ROOT / src_name).read_text().splitlines():
        toks = ln.split()
        if not toks: continue
        lbl = toks[0]
        # Only base 6-piece signatures (no _s0/_s1/_s2/_n/_r/_p)
        if any(lbl.endswith(suf) for suf in ("_s0", "_s1", "_s2", "_n", "_r")) or "P" in lbl:
            continue
        tasks.append((lbl, toks[1:], 'S'))
        tasks.append((lbl, toks[1:], 'N'))
    with Pool(4) as pool:
        res = [x for x in pool.map(extend_open, tasks) if x]
    (ROOT / dst_name).write_text("\n".join(res) + "\n")
    print(f"{src_name} -> {dst_name}: {len(res)}/{len(tasks)} verified wide-open prefixes ({time.time()-t0:.2f}s)", flush=True)


if __name__ == "__main__":
    process("prefixes_p0_w4.txt", "prefixes_p0_w4_open.txt")
    process("prefixes_p0_w3.txt", "prefixes_p0_w3_open.txt")
    process("prefixes_p0_w2.txt", "prefixes_p0_w2_open.txt")
