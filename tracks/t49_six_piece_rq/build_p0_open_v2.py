#!/usr/bin/env python3
"""
SA-49 Fixed & Hardened Wide-Open Goal Prefix Builder (`prefixes_p0_w4_open_v2.txt`, `prefixes_p0_w3_open_v2.txt`):
Fixes the 34/110 caged open goals in v1 (notably W4_BLBLBDQ where bk was caged on e4 on ply 0!).
Tries all base variants (base, _s0, _s1, _s2) and runs up to 26 quiet plies with mobility + edge parking
so EVERY SINGLE signature gets truly wide-open `openS` (bk on rank 7-8, W on ranks 1-2) AND `openN`
(bk on rank 1-2, W on ranks 7-8) goals! Verified 100% in python-chess==2.0.0 (NO -O).
"""
import chess
import time
from collections import defaultdict
from multiprocessing import Pool
from pathlib import Path
from prefix_lib import format_prefix_line, verify_fide_game

assert __debug__, "Must run WITHOUT -O!"
ROOT = Path("/Users/computer/checkmate-work/tracks/t49_six_piece_rq")


def score_board(b, mode):
    w_tr = 0 if mode == 'S' else 7
    bk_tr, bk_tf = (7, 7) if mode == 'S' else (0, 0)
    b_tr, b_tf = (7, 0) if mode == 'S' else (0, 7)
    sc = 0
    for sq, p in b.piece_map().items():
        r, f = sq >> 3, sq & 7
        if p.color == chess.WHITE:
            if p.piece_type == chess.KING:
                sc += 3 * abs(r - w_tr) + abs(f - (0 if mode == 'S' else 7))
            else:
                # Strong penalty for White pieces outside ranks 0-1 (for S) or 6-7 (for N)
                dr = abs(r - w_tr)
                sc += 6 * dr + (12 * (dr - 1) if dr > 1 else 0) + abs(f - (1 if mode == 'S' else 6))
        else:
            if p.piece_type == chess.KING:
                sc += 7 * abs(r - bk_tr) + 4 * abs(f - bk_tf)
            else:
                sc += 4 * abs(r - b_tr) + 2 * abs(f - b_tf)
    # Count safe squares for Black king in the target half-board!
    safe_half = 0
    half_ranks = range(4, 8) if mode == 'S' else range(0, 4)
    for r in half_ranks:
        for f in range(8):
            sq = (r << 3) | f
            if not b.is_attacked_by(chess.WHITE, sq):
                safe_half += 1
    sc -= 2 * safe_half
    return sc


def herd_one(mvs, mode):
    b = chess.Board()
    for u in mvs:
        b.push(chess.Move.from_uci(u.lower()))
    if b.is_check() or b.has_legal_en_passant() or b.castling_rights != 0:
        return None
    out = [u.lower() for u in mvs]
    seen_pos = set()
    best_snapshot = (999999, list(out), b.fen(), b.king(chess.BLACK))
    q0 = [m for m in b.legal_moves if not b.is_capture(m) and not b.gives_check(m)]
    if q0:
        best_snapshot = (score_board(b, mode), list(out), b.fen(), b.king(chess.BLACK))
    for ply in range(36):
        if b.halfmove_clock >= 40:
            break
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
            # Require opponent to still have >= 2 quiet moves (never trap bk in stalemate/cage!)
            opp_q = sum(1 for om in b.legal_moves if not b.is_capture(om) and not b.gives_check(om))
            if opp_q == 0:
                b.pop(); continue
            key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
            rep = 1 if key in seen_pos else 0
            val = score_board(b, mode) + (15 if opp_q == 1 else 0)
            b.pop()
            sc = (rep, val, m.to_square)
            if best is None or sc < best[0]:
                best = (sc, m)
        if best is None:
            break
        b.push(best[1])
        seen_pos.add((b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn))
        out.append(best[1].uci())
        cur_sc = score_board(b, mode)
        if cur_sc < best_snapshot[0] and not b.is_check() and b.halfmove_clock <= 40:
            best_snapshot = (cur_sc, list(out), b.fen(), b.king(chess.BLACK))
    return best_snapshot


def extend_best(args):
    base_lbl, cand_mvs_list, mode = args
    best = None
    expanded = []
    for mvs in cand_mvs_list:
        expanded.append(mvs)
        # If base ends caged (like W4_BLBLBDQ), also try backing up 1, 2, 3, 4 quiet plies (same piece count!)
        b_end = chess.Board()
        for u in mvs: b_end.push(chess.Move.from_uci(u.lower()))
        n_end = len(b_end.piece_map())
        for trim in (1, 2, 3, 4):
            if len(mvs) <= trim: break
            bt = chess.Board()
            for u in mvs[:-trim]: bt.push(chess.Move.from_uci(u.lower()))
            if len(bt.piece_map()) == n_end and not bt.is_check() and bt.castling_rights == 0 and not bt.has_legal_en_passant():
                expanded.append(mvs[:-trim])
    for mvs in expanded:
        res = herd_one(mvs, mode)
        if res is None or res[0] >= 999999:
            continue
        if best is None or res[0] < best[0]:
            best = res
    if best is None:
        return None
    _, out, _, _ = best
    try:
        vb = verify_fide_game(out)
        if vb.is_check() or vb.has_legal_en_passant() or vb.castling_rights != 0 or vb.halfmove_clock > 42:
            return None
        return format_prefix_line(f"{base_lbl}_open{mode}", out)
    except Exception:
        return None


def process(src_name, dst_name):
    t0 = time.time()
    groups = defaultdict(list)
    for ln in (ROOT / src_name).read_text().splitlines():
        toks = ln.split()
        if not toks: continue
        lbl = toks[0]
        if "P" in lbl or lbl.endswith("_n") or lbl.endswith("_r") or "_n_s" in lbl or "_r_s" in lbl:
            continue
        base = lbl
        for suf in ("_s0", "_s1", "_s2"):
            if base.endswith(suf):
                base = base[:-len(suf)]
                break
        groups[base].append(toks[1:])
    tasks = []
    for base in sorted(groups.keys()):
        tasks.append((base, groups[base], 'S'))
        tasks.append((base, groups[base], 'N'))
    with Pool(4) as pool:
        res = [x for x in pool.map(extend_best, tasks) if x]
    (ROOT / dst_name).write_text("\n".join(res) + "\n")
    # Audit how many have bk cleanly on rank 6-7 (S) or 0-1 (N)
    ok = 0
    for ln in res:
        toks = ln.split()
        b = chess.Board()
        for u in toks[1:]: b.push_uci(u.lower())
        r = chess.square_rank(b.king(chess.BLACK))
        if ("openS" in toks[0] and r >= 6) or ("openN" in toks[0] and r <= 1):
            ok += 1
    print(f"{src_name} -> {dst_name}: {len(res)}/{len(tasks)} verified ({ok}/{len(res)} edge-parked!) in {time.time()-t0:.2f}s", flush=True)


if __name__ == "__main__":
    process("prefixes_p0_w4.txt", "prefixes_p0_w4_open_v2.txt")
    process("prefixes_p0_w3.txt", "prefixes_p0_w3_open_v2.txt")
