#!/usr/bin/env python3
"""
Generate un-walled (staggered-slider) extra prefixes for ALL w2/w3/w4 capture-victim
prefixes (especially RR/RQ/QQ/RRR where two sliders sit on rank 5 sealing off the board!).
Appends 2-6 verified quiet moves pushing sliders apart to opposite corners/ranks/files.
Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
from pathlib import Path
from prefix_lib import format_prefix_line, verify_fide_game

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def stagger_moves(mvs, variant):
    b = chess.Board()
    for u in mvs:
        b.push(chess.Move.from_uci(u.lower()))
    if b.is_check() or b.has_legal_en_passant():
        return None
    out = [u.lower() for u in mvs]
    # Perform 4-6 quiet plies spreading sliders to diverse non-walling squares (prefer corners/diverse ranks)
    pref_ranks = [0, 7, 1, 6] if variant == 0 else [7, 1, 0, 6]
    pref_files = [1, 6, 0, 7] if variant == 0 else [6, 1, 7, 0]
    used_from = set()
    for step in range(6):
        c = b.turn
        best = None
        for m in b.legal_moves:
            if b.is_capture(m) or b.gives_check(m):
                continue
            pc = b.piece_at(m.from_square)
            if pc is None or pc.piece_type == chess.PAWN:
                continue
            b.push(m)
            ok = not b.is_stalemate() and not b.is_checkmate() and not b.is_fivefold_repetition()
            # Measure how few friendly rooks/queens share a rank or file!
            sl = [sq for sq, p in b.piece_map().items() if p.color == c and p.piece_type in (chess.ROOK, chess.QUEEN)]
            wall = 0
            for i in range(len(sl)):
                for j in range(i + 1, len(sl)):
                    if (sl[i] >> 3) == (sl[j] >> 3) or (sl[i] & 7) == (sl[j] & 7):
                        wall += 1
            b.pop()
            if not ok:
                continue
            tr, tf = m.to_square >> 3, m.to_square & 7
            fr = m.from_square
            is_sl = 0 if pc.piece_type in (chess.ROOK, chess.QUEEN) else 1
            is_new = 0 if fr not in used_from else 1
            tr_sc = abs(tr - pref_ranks[step % 4]) + abs(tf - pref_files[step % 4])
            sc = (wall, is_sl, is_new, tr_sc, m.to_square)
            if best is None or sc < best[0]:
                best = (sc, m)
        if best is None:
            break
        m = best[1]
        used_from.add(m.to_square)
        b.push(m)
        out.append(m.uci())
    if b.is_check() or b.has_legal_en_passant() or b.halfmove_clock > 48:
        return None
    verify_fide_game(out)
    return out


def process_file(src_name, dst_name):
    lines = (ROOT / src_name).read_text().splitlines()
    out_lines = []
    for ln in lines:
        toks = ln.split()
        if not toks:
            continue
        lbl = toks[0]
        # Only need un-walled variants for capture precursors (_n, _r, _bL, _bD, _q) with >=2 White sliders or RR/RQ/QQ!
        if not (lbl.endswith("_n") or lbl.endswith("_r")):
            continue
        if not any(tag in lbl for tag in ("RR_", "RQ_", "QQ_", "RRR_", "RRQ_", "RQQ_", "QQQ_")):
            continue
        for var in (0, 1):
            nm = stagger_moves(toks[1:], var)
            if nm is not None:
                out_lines.append(format_prefix_line(f"{lbl}_u{var}", nm))
    (ROOT / dst_name).write_text("\n".join(out_lines) + "\n")
    print(f"{src_name} -> {dst_name}: {len(out_lines)} verified un-walled capture prefixes", flush=True)


if __name__ == "__main__":
    process_file("prefixes_p0_w2.txt", "prefixes_p0_w2_unwall.txt")
    process_file("prefixes_p0_w3.txt", "prefixes_p0_w3_unwall.txt")
    process_file("prefixes_p0_w4.txt", "prefixes_p0_w4_unwall.txt")
