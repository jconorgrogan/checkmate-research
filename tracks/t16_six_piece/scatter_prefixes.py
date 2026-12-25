#!/usr/bin/env python3
"""
Take existing verified prefixes_KR_only.txt and prefixes_KQ_only.txt and append 4-10 legal moves
to scatter Black rooks/queens off rank 1 onto distinct ranks & files (creating diverse 2nd prefixes
for every signature so sweep6 never stalls on rank-1 slider traffic!).
"""
import chess
import time
from pathlib import Path
from gen_prefixes import verify_fide_game
from build_p1_prefixes import format_prefix_line

def scatter_line(ln):
    toks = ln.split()
    lbl = toks[0]
    mvs = [m.lower() for m in toks[1:]]
    b = chess.Board()
    for u in mvs:
        b.push(chess.Move.from_uci(u))
    if len(b.piece_map()) > 7:
        return None
    # Check if >=2 black rooks/queens share a rank or sit on rank 0, OR white R/Q on corner
    def congestion(board):
        score = 0
        b_rq = [sq for sq, pc in board.piece_map().items()
                if pc.color == chess.BLACK and pc.piece_type in (chess.ROOK, chess.QUEEN)]
        ranks = [sq >> 3 for sq in b_rq]
        # Penalize rooks/queens on rank 0 and shared ranks
        score += sum(5 for r in ranks if r == 0)
        score += 8 * (len(ranks) - len(set(ranks)))
        # Penalize White R/Q on corner or rank 7
        for sq, pc in board.piece_map().items():
            if pc.color == chess.WHITE and pc.piece_type in (chess.ROOK, chess.QUEEN):
                if (sq >> 3) == 7: score += 4
        # Penalize kings on rank 0 or 7
        if (b.king(chess.WHITE) >> 3) in (0, 7): score += 2
        if (b.king(chess.BLACK) >> 3) in (0, 7): score += 2
        return score

    if congestion(b) == 0:
        return None

    pawn_sqs = {sq for sq, pc in b.piece_map().items() if pc.piece_type == chess.PAWN}
    # Take up to 12 half-moves greedily reducing congestion!
    for _ in range(12):
        cur = congestion(b)
        if cur == 0 and not b.has_legal_en_passant():
            break
        best_m = None
        best_sc = (cur, 999)
        for m in b.legal_moves:
            if m.from_square in pawn_sqs or b.is_capture(m) or b.gives_check(m):
                continue
            b.push(m)
            ok = not b.is_stalemate()
            nc = congestion(b)
            # Spread pieces toward middle ranks (2..5)
            to_r = m.to_square >> 3
            mid_pen = abs(2 * to_r - 7)
            b.pop()
            if ok and (nc, mid_pen) < best_sc:
                best_sc = (nc, mid_pen); best_m = m
        if best_m is not None and best_sc[0] < cur:
            b.push(best_m); mvs.append(best_m.uci())
        else:
            # Make one harmless waiting move on the other color so the congested side gets a turn!
            wm = None
            for m in b.legal_moves:
                if m.from_square in pawn_sqs or b.is_capture(m) or b.gives_check(m):
                    continue
                b.push(m)
                ok = not b.is_stalemate()
                b.pop()
                if ok: wm = m; break
            if wm:
                b.push(wm); mvs.append(wm.uci())
            else:
                break

    b_ver = verify_fide_game(mvs)
    if b_ver.halfmove_clock > 45 or b_ver.has_legal_en_passant():
        return None
    return format_prefix_line(lbl + "s", mvs)

if __name__ == "__main__":
    t0 = time.time()
    base = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")
    for wch in ("R", "Q"):
        src = base / f"prefixes_K{wch}_only.txt"
        out = base / f"prefixes_K{wch}_scatter.txt"
        res = []
        for ln in src.read_text().splitlines():
            if not ln.strip(): continue
            s = scatter_line(ln)
            if s: res.append(s)
        out.write_text("\n".join(res) + "\n")
        print(f"[K{wch}_scatter] Generated {len(res)} scattered verified prefixes in {time.time()-t0:.2f}s!", flush=True)
