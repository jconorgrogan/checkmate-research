#!/usr/bin/env python3
"""
Targeted extra verified prefix generator for the remaining 3,189 Priority-2 Bishop residuals
(`unres_P2_w4_s2c.tsv` [1,226], `unres_P2_w3_s2c.tsv` [1,703], `unres_P2_w2_s2c.tsv` [260]):
  1. For EVERY unique piece/pawn signature appearing in the residuals, build:
     - 7-piece prefixes with Black victims `bL`, `bD`, `r`, `q` (and 8-piece `+n+n` / `+bL+n` / `+bD+n`!)
     - 7-piece White-pawn promotion precursors with Black victims `bL`, `bD`, `r`, `q` (and passed-P7 on same file!)
     - White-sac-knight (`+N`, `+BL`, `+BD`) 7-piece prefixes (for 2-ply captures by Black!)
     - Original-bishop-kept prefixes (for trapped Black `bc8`/`bf8` behind unmoved pawns!)
"""
import chess
import time
from collections import Counter
from pathlib import Path
from multiprocessing import Pool

from build_p2_bishop_prefixes import build_one_task
from build_p2_promo_prefixes import build_promo_task

ROOT = Path("/Users/computer/checkmate-work/tracks/t16_six_piece")


def extract_sigs(path):
    sigs = set()
    with open(path) as f:
        for ln in f:
            if not ln.strip(): continue
            _, fen = ln.strip().split('\t')
            b = chess.Board(fen)
            w_pcs = []
            b_nonp = []
            b_pfiles = []
            for sq, pc in b.piece_map().items():
                if pc.piece_type == chess.KING: continue
                if pc.color == chess.WHITE:
                    if pc.piece_type == chess.BISHOP:
                        w_pcs.append('BL' if (chess.square_rank(sq)+chess.square_file(sq))%2 else 'BD')
                    else:
                        w_pcs.append(pc.symbol())
                else:
                    if pc.piece_type == chess.PAWN:
                        b_pfiles.append(chess.square_file(sq))
                    elif pc.piece_type == chess.BISHOP:
                        b_nonp.append('bL' if (chess.square_rank(sq)+chess.square_file(sq))%2 else 'bD')
                    else:
                        b_nonp.append(pc.symbol())
            w_pcs.sort(); b_nonp.sort(); b_pfiles.sort()
            # Handle doubled Black pawns
            if len(b_pfiles) == 2 and b_pfiles[0] == b_pfiles[1]:
                dst = b_pfiles[0]
                src = dst + 1 if dst < 7 else dst - 1
                sigs.add((tuple(w_pcs), tuple(b_nonp), (), (src, dst)))
            else:
                sigs.add((tuple(w_pcs), tuple(b_nonp), tuple(b_pfiles), None))
    return sigs


def main():
    t0 = time.time()
    sigs = set()
    for fn in ["unres_P2_w4_s2c.tsv", "unres_P2_w3_s2c.tsv", "unres_P2_w2_s2c.tsv"]:
        sigs |= extract_sigs(ROOT / fn)
    print(f"Extracted {len(sigs)} unique residual signatures across w=4,3,2", flush=True)

    piece_tasks = []
    promo_tasks = []
    seen_p = set()
    seen_pr = set()

    for w_pcs, b_nonp, b_pawns, b_doub in sorted(sigs):
        # 1. All single Black victims (bL, bD, r, q) + double victims (n+n, n+bL, n+bD)
        for extra_b in [('bL',), ('bD',), ('r',), ('q',), ('n', 'n'), ('bL', 'n'), ('bD', 'n')]:
            bn2 = tuple(sorted(b_nonp + extra_b))
            key = (w_pcs, bn2, b_pawns, b_doub)
            if key not in seen_p:
                seen_p.add(key)
                piece_tasks.append((f"EX_{''.join(w_pcs)}_{''.join(bn2)}", w_pcs, bn2, b_pawns, b_doub))

        # 2. Extra White victim (`+N`) for 2-ply captures by Black (e.g. Black captures a White piece!)
        #    and (`+N` + Black victim `n`/`bL`/`bD`/`r`)!
        for extra_w in [('N',), ('BL',), ('BD',)]:
            w2 = tuple(sorted(w_pcs + extra_w))
            for extra_b in [(), ('n',), ('bL',), ('bD',), ('r',)]:
                bn2 = tuple(sorted(b_nonp + extra_b))
                key = (w2, bn2, b_pawns, b_doub)
                if key not in seen_p:
                    seen_p.add(key)
                    piece_tasks.append((f"EXW_{''.join(w2)}_{''.join(bn2)}", w2, bn2, b_pawns, b_doub))

        # 3. Promotion precursors (remove 1 White piece -> replace with White pawn on file 0..7)
        #    with Black victims in {None, n, bL, bD, r, q}!
        unique_sub_w = set()
        for idx in range(len(w_pcs)):
            sub = w_pcs[:idx] + w_pcs[idx+1:]
            unique_sub_w.add(sub)
        for sub_w in sorted(unique_sub_w):
            for wf in range(8):
                for extra_b in [(), ('n',), ('bL',), ('bD',), ('r',), ('q',)]:
                    bn2 = tuple(sorted(b_nonp + extra_b))
                    key = (sub_w, wf, bn2, b_pawns, b_doub)
                    if key not in seen_pr:
                        seen_pr.add(key)
                        promo_tasks.append((f"EXPR_{''.join(sub_w)}_P{wf}_{''.join(bn2)}",
                                            sub_w, wf, bn2, b_pawns, b_doub))

    print(f"Building {len(piece_tasks)} piece tasks + {len(promo_tasks)} promo tasks...", flush=True)
    with Pool(14) as pool:
        res1 = pool.map(build_one_task, piece_tasks)
        res2 = pool.map(build_promo_task, promo_tasks)
    ok = [x for x in res1 if x is not None] + [x for x in res2 if x is not None]
    out_path = ROOT / "prefixes_P2_extra_victims.txt"
    out_path.write_text("\n".join(ok) + "\n")
    print(f"Built {len(ok)}/{len(piece_tasks)+len(promo_tasks)} verified extra victim prefixes -> {out_path} in {time.time() - t0:.2f}s", flush=True)


if __name__ == "__main__":
    main()
