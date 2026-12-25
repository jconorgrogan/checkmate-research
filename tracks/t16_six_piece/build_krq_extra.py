#!/usr/bin/env python3
"""
Targeted extra prefix generator for closing KR vs K+3 and KQ vs K+3 to EXACTLY ZERO unresolved!
Generates:
  1. Original unmoved Black bishop prefixes: bc8 behind (pb7, pd7) and bf8 behind (pe7, pg7)
     for White R and Q (plus +n capture versions).
  2. Missing doubled/tripled Black pawn prefixes (specifically any (f,f) or (a,a,b)/(g,h,h) maxima
     that previously timed out in build_p1_prefixes_v2) for R and Q (+n versions too!).
  3. Passed-P7 prefixes across ALL 8 files (wf in 0..7) for ALL Black 3-piece combos appearing in
     unres_KR_v2_s2a.tsv (and general KR/KQ rank-8 promotion mates!).
"""
import chess
import time
from collections import Counter
from pathlib import Path
from itertools import combinations_with_replacement
from gen_prefixes import verify_fide_game, knight_path
from build_p1_prefixes import B_LIGHT_FILES, B_DARK_FILES, format_prefix_line
from build_p1_prefixes_v2 import get_base, extend_clean, get_black_pawn_plans, build_config
from prove_last8_KB import build_keep_orig_bishop_base
from build_kb_extra import build_passed_p7_prefix

def build_orig_bishop_prefix(w_piece_char, which_b, extra_n=False):
    """
    Keep Black original bc8 + pb7 + pd7 (which_b=='c8') or bf8 + pe7 + pg7 (which_b=='f8'),
    plus White Ra1/Qd1 (Wait: keep White pawn on a2/h2 and promote to R or Q, avoiding b7/d7/e7/g7!),
    plus optional Black knight ng8 (if extra_n=True).
    """
    if which_b == 'c8':
        kb = {chess.C8, chess.B7, chess.D7}
        w_keep = {chess.A1} if w_piece_char == 'R' else {chess.D1}
        # Even simpler: keep White Ra1 (for R) or Qd1 (for Q) directly! ZERO promotion needed!
        # Wait: check if Qd1 / Ra1 survive build_keep_orig_bishop_base: YES! (hunters are g1 and b8!)
    else:
        kb = {chess.F8, chess.E7, chess.G7}
        w_keep = {chess.A1} if w_piece_char == 'R' else {chess.D1}
    if extra_n:
        kb.add(chess.G8)
    mvs, b = build_keep_orig_bishop_base(w_keep, kb)
    # Clear any remaining castling rights by moving king/rook once if needed!
    if b.castling_rights != 0:
        for _ in range(6):
            if b.castling_rights == 0 and not b.has_legal_en_passant():
                break
            chosen = None
            for m in b.legal_moves:
                if m.from_square in kb or b.is_capture(m) or b.gives_check(m): continue
                if b.turn == chess.WHITE and (m.from_square == b.king(chess.WHITE) or m.from_square == chess.A1):
                    chosen = m; break
                if chosen is None: chosen = m
            assert chosen is not None
            b.push(chosen); mvs.append(chosen.uci())
    b_ver = verify_fide_game(mvs)
    assert b_ver.castling_rights == 0 and b_ver.halfmove_clock <= 45
    return format_prefix_line(f"OB_{w_piece_char}_{which_b}_{int(extra_n)}", mvs)

def board_sig_key(b):
    """Exact signature key including bishop square colors (bL/bD) and Black pawn files+ranks!"""
    tags = []
    bp = []
    for sq, pc in b.piece_map().items():
        if pc.piece_type == chess.PAWN and pc.color == chess.BLACK:
            bp.append((sq & 7, sq >> 3))
        elif pc.piece_type == chess.BISHOP:
            c_tag = 'L' if (((sq >> 3) + (sq & 7)) & 1) else 'D'
            tags.append(pc.symbol() + c_tag)
        else:
            tags.append(pc.symbol())
    bp.sort()
    return (tuple(sorted(tags)), tuple(f for f, _ in bp), tuple(r for _, r in bp))

def build_missing_doubled(w_chars, existing_files):
    """Find any doubled/tripled Black pawn sig (including exact bishop colors!) missing from KR/KQ prefix files!"""
    have = set()
    for fn in existing_files:
        p = Path(fn)
        if not p.exists(): continue
        for ln in p.read_text().splitlines():
            if not ln.strip(): continue
            b = chess.Board()
            for u in ln.split()[1:]: b.push(chess.Move.from_uci(u.lower()))
            have.add(board_sig_key(b))

    lines = []
    off_types = ['n', 'bL', 'bD', 'r', 'q']
    for wch in w_chars:
        for bp_cnt in (2, 3):
            bo_cnt = 3 - bp_cnt
            for fms, init_bp, ops, nsac in get_black_pawn_plans(bp_cnt):
                if nsac == 0: continue
                for bo in combinations_with_replacement(off_types, bo_cnt):
                    bo = list(bo)
                    for exn in ([], ['n']):
                        if len(init_bp) + len(bo) + len(exn) + 1 + nsac > 8: continue
                        tags = tuple(sorted(['K', 'k', wch] + bo + exn))
                        matched = [x for x in have if x[0] == tags and x[1] == fms]
                        need = 2 if (fms == (0,0,1) or fms == (6,7,7)) else 1
                        if len(matched) >= need:
                            continue
                        mvs, b = build_config((), [wch], init_bp, bo + exn, ops, nsac, 0)
                        if mvs is not None:
                            lines.append(format_prefix_line(f"MD_{wch}_{len(b.piece_map())}", mvs))
                            have.add(board_sig_key(b))
                        else:
                            mvs2, b2 = build_doubled_with_orig_heavy(wch, init_bp, bo + exn, ops, nsac)
                            if mvs2 is not None:
                                lines.append(format_prefix_line(f"MD2_{wch}_{len(b2.piece_map())}", mvs2))
                                have.add(board_sig_key(b2))
    return lines

def build_doubled_with_orig_heavy(wch, init_bp, b_offs, ops, nsac):
    """Fallback builder keeping White Ra1 (for R) or Qd1 (for Q) + promoting Black officers + White sac knights."""
    w_keep_sq = chess.A1 if wch == 'R' else chess.D1
    kw_files = set()
    kb_files = set(init_bp)
    forb = set(kb_files) | ({0} if wch == 'R' else {3})
    promo_plan = []
    b_sorted = [x for x in b_offs if x in ('bL', 'bD')] + [x for x in b_offs if x not in ('bL', 'bD')]
    for tag in b_sorted:
        prefs = B_LIGHT_FILES if tag == 'bL' else (B_DARK_FILES if tag == 'bD' else [0,1,2,3,4,5,6,7])
        f = next((x for x in prefs if x not in forb), None)
        if f is None: return None, None
        forb.add(f); kb_files.add(f)
        promo_plan.append((chess.BLACK, f, tag[0].lower(), False))
    for _ in range(nsac):
        f = next((x for x in range(8) if x not in forb), None)
        if f is None: return None, None
        forb.add(f); kw_files.add(f)
        promo_plan.append((chess.WHITE, f, 'n', True))
    w_keep = {w_keep_sq} | {8 + f for f in kw_files}
    b_keep = {48 + f for f in kb_files}
    mvs, b = build_keep_orig_bishop_base(w_keep, b_keep)
    # Clear castling rights if any before extend_clean
    if b.castling_rights != 0:
        for _ in range(6):
            if b.castling_rights == 0: break
            ch = next((m for m in b.legal_moves if m.from_square not in b_keep and m.from_square not in {8+f for f in kw_files} and not b.is_capture(m) and not b.gives_check(m) and (b.turn != chess.WHITE or m.from_square == b.king(chess.WHITE) or m.from_square == w_keep_sq)), None)
            if ch is None: break
            b.push(ch); mvs.append(ch.uci())
    return extend_clean(mvs, promo_plan, ops, 0)

def build_all_passed_p7_from_residuals(unres_tsv):
    """Scan residual FENs with White R/Q on rank 8 and generate exact missing passed-P7 (+ optional n) prefixes!"""
    needed = set()
    for ln in Path(unres_tsv).read_text().splitlines():
        if not ln.strip(): continue
        inv, fen = ln.split("\t")
        b = chess.Board(fen)
        heavies = list(b.pieces(chess.ROOK, chess.WHITE)) + list(b.pieces(chess.QUEEN, chess.WHITE)) + list(b.pieces(chess.BISHOP, chess.WHITE))
        if not heavies: continue
        hsq = heavies[0]
        if (hsq >> 3) != 7: continue
        hf = hsq & 7
        bp = sorted(b.pieces(chess.PAWN, chess.BLACK))
        bp_files = tuple(sorted(sq & 7 for sq in bp))
        # Candidate White pawn files on rank 7 that could promote onto hsq: hf (quiet), hf-1, hf+1 (capture)
        bo = []
        for sq, pc in b.piece_map().items():
            if pc.color == chess.BLACK and pc.piece_type not in (chess.KING, chess.PAWN):
                if pc.piece_type == chess.BISHOP:
                    bo.append('bL' if (((sq>>3)+(sq&7))&1) else 'bD')
                else:
                    bo.append(pc.symbol())
        bo = tuple(sorted(bo))
        for wf in [hf, hf - 1, hf + 1]:
            if 0 <= wf < 8 and wf in bp_files:
                needed.add((wf, bp_files, bo, wf != hf))
    print(f"Found {len(needed)} unique passed-P7 configs from {unres_tsv}!", flush=True)
    # Map bp_files -> plan
    plans_by_cnt = {k: list(get_black_pawn_plans(k)) for k in range(4)}
    lines = []
    for wf, bp_files, bo, exn in sorted(needed):
        matched_plans = [p for p in plans_by_cnt[len(bp_files)] if p[0] == bp_files]
        for fms, init_bp, ops, nsac in matched_plans:
            mvs, b = build_passed_p7_prefix(wf, fms, init_bp, list(bo), ops, nsac, exn)
            if mvs:
                lines.append(format_prefix_line(f"P7R_{len(b.piece_map())}", mvs))
    return lines

if __name__ == "__main__":
    t0 = time.time()
    out_lines = []
    # 1. Original bc8/bf8 prefixes for R and Q!
    for wch in ('R', 'Q'):
        for wb in ('c8', 'f8'):
            for exn in (False, True):
                out_lines.append(build_orig_bishop_prefix(wch, wb, exn))
    print(f"Built {len(out_lines)} original bc8/bf8 prefixes ({time.time()-t0:.1f}s)", flush=True)

    # 2. Missing doubled/tripled Black pawn prefixes for R and Q!
    md = build_missing_doubled(['R', 'Q'], [
        "/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KR_only.txt",
        "/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KQ_only.txt",
    ])
    out_lines.extend(md)
    print(f"Built {len(md)} missing doubled/tripled prefixes ({time.time()-t0:.1f}s)", flush=True)

    # 3. Passed-P7 prefixes for ALL rank-8 residuals in KR!
    p7 = build_all_passed_p7_from_residuals("/Users/computer/checkmate-work/tracks/t16_six_piece/unres_KR_v2_s2a.tsv")
    out_lines.extend(p7)
    print(f"Built {len(p7)} passed-P7 prefixes ({time.time()-t0:.1f}s)", flush=True)

    outp = Path("/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KRQ_extra.txt")
    outp.write_text("\n".join(out_lines) + "\n")
    print(f"TOTAL: wrote {len(out_lines)} verified extra prefixes to {outp} in {time.time()-t0:.2f}s!", flush=True)
