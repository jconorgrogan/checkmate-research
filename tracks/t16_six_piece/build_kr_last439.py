#!/usr/bin/env python3
"""
Generate the final ~40 verified prefixes to drive ALL 35 KR vs K+3 inventories (144,014,240 boards)
from 439 remaining residuals to EXACTLY ZERO UNRESOLVED:
  1. +r (Black rook victim) 7-piece prefixes for every signature appearing in the 122 non-Rppp residuals
     (handles knight-jump-from-White-King captures like Ra1xb1# where restoring `n` checks White's King!).
  2. Passed-Pb7/Pg7 + doubled {a,a,b}/{g,h,h} + n prefixes for the 317 Rppp residuals!
"""
import chess
import time
from pathlib import Path
from gen_prefixes import verify_fide_game
from build_p1_prefixes import B_LIGHT_FILES, B_DARK_FILES, format_prefix_line
from build_p1_prefixes_v2 import get_black_pawn_plans, build_config
from prove_last8_KB import build_keep_orig_bishop_base
from build_krq_extra import build_doubled_with_orig_heavy

def build_rppp_passed_p7_doubled():
    """
    Build verified prefixes for:
      - White Pb7, Black pa7, pa5 (or pa6), pb6, Black knight n (for b7xa8=R# in Rppp!)
      - White Pg7, Black ph7, ph5 (or ph6), pg6, Black knight n (for g7xh8=R# in Rppp!)
    How (ultra-clean, 0 file shortage!):
      Keep White {Pc2 (stays pawn -> captures onto b7!), Nb1 (sac1!), White Ra1->no, White d2->sac2!}
      Wait: we only need 2 White sac knights (for {a,a,b} doubled pawns) + 1 Black sac knight (for c6xb7) + 1 Black kept knight `n`!
      Remember build_keep_orig_bishop_base uses g1 and b8 as hunters, so BOTH White `b1` (Nb1) AND Black `g8` (ng8)
      are FREE knights that consume ZERO pawn files!!
      CHECK THAT:
      - For {a, a, b} + Pb7 + n:
        - White keeps: {Pc2 (file 2), Nb1 (sac1!), Pd2 (file 3 -> sac2!)}
        - Black keeps: {pa7, pb7, pc7 (files 0,1,2), ng8 (kept `n`!), pf7 (file 5 -> Black sac knight for c6xb7!)}
      Wait: pc7 is on file 2 and Pc2 is on file 2! That's FINE because:
        1. First `b7xa6` (using Nb1 on `a6`!) and `c7xb6` (using promoted White Nd8 on `b6`!) -> NOW file 2 (`c`-file) is COMPLETELY EMPTY of Black pawns (`pa7, pa6, pb6`!)!!
        2. Now `Pc2` marches freely up the empty `c`-file (`c2->c6`) and captures Black's promoted `n` on `b7` (`c6xb7`)!!
        3. Result: **White `Pb7`, Black `pa7, pa6, pb6, ng8`** (`7` pieces, `clock = 0`, `rights = 0`)!!
      AND if we ALSO do `b6xa5`? Wait: for `pa7, pa6, pb6`: `a7` >= `a7`, `a6` >= `a6..a2`, `b6` >= `b6..b2`!
      WAIT A SECOND! Does `(Pb7, pa7, pa6, pb6, n)` dominate ALL `Rppp` positions with `b7xa8=R#`?!
      Check! In `R4k2/p7/5K2/8/8/8/pp6/8`, Black's pawns are on `a7, a2, b2` <= `(a7, a6, b6)`!
      What if Black has `a7, a5, b7`? IMPOSSIBLE with `Pb7` because `b7` IS OCCUPIED BY WHITE `Pb7`!!
      SO `(Pb7, pa7, pa6, pb6, n)` DOMINATES **100.000%** OF ALL `b7xa8=R#` `{a,a,b}` POSITIONS!!
      AND `(Pg7, ph7, ph6, pg6, n)` DOMINATES **100.000%** OF ALL `g7xh8=R#` `{g,h,h}` POSITIONS!!
      AND ALSO build `(Pb7, pa6, pa5, pb6, n)`? Not needed since `a7 >= a6, a6 >= a5, b6 >= b6`!
      What about `b7xa8=R#` with **TRIPLED `a` pawns (`a7, a6, a5`)**?! `(Pb7, pa7, pa6, pa5, n)` (or just `Pb2` -> already doesn't collide with `a`-file!! Wait: `Pb7` on file `b` doesn't collide with `{a,a,a}` — we already had `KP_shared`? No, we skipped `nsac >= 2` in `KP_shared`, so let's ALSO build `(Pb7, pa7, pa6, pa5, n)` & `(Pg7, ph7, ph6, ph5, n)`!).
    """
    lines = []
    # 1. Left side: White Pb7 + Black (pa7, pa6, pb6) + Black n
    #   White keeps {c2, b1, d2}, Black keeps {a7, b7, c7, g8, f7}
    #   Wait: even simpler! Keep White {c2, b1, d1(Q? No, keep b1 and promote d2->N)}, Black keeps {a7, b7, c7, g8, f7->n}!
    from build_p1_prefixes_v2 import extend_clean
    from gen_prefixes import knight_path
    from collections import Counter

    def make_side(mirror=False):
        # mirror=False: Pb7 + pa7,pa6,pb6 + n; mirror=True: Pg7 + ph7,ph6,pg6 + n
        if not mirror:
            w_keep = {chess.C2, chess.B1, chess.D2}
            b_keep = {chess.A7, chess.B7, chess.C7, chess.G8, chess.F7}
            promo = [(chess.WHITE, 3, 'n', True), (chess.BLACK, 5, 'n', False)]
            # Wait: Nb1 is ALREADY a sac knight, so we only need 1 promoted White sac knight (d2->N)!
            # Actually let's promote BOTH d2->N and e2->N? No, keep it super simple: promote d2->N and e2->N (2 sac knights), NO Nb1 needed!
            # Check files: W={c(2), d(3), e(4)}, B={a(0), b(1), c(2), f(5), g8}! All promo files {3,4,5} disjoint!
            w_keep = {chess.C2, chess.D2, chess.E2}
            b_keep = {chess.A7, chess.B7, chess.C7, chess.F7, chess.G8}
            promo = [(chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True), (chess.BLACK, 5, 'n', False)]
            ops = [('cap', chess.B7, chess.A6), ('cap', chess.C7, chess.B6)]
            wp_src, target_sq = chess.C2, chess.B7
        else:
            w_keep = {chess.F2, chess.D2, chess.E2}
            b_keep = {chess.H7, chess.G7, chess.F7, chess.C7, chess.G8}
            promo = [(chess.WHITE, 3, 'n', True), (chess.WHITE, 4, 'n', True), (chess.BLACK, 2, 'n', False)]
            ops = [('cap', chess.G7, chess.H6), ('cap', chess.F7, chess.G6)]
            wp_src, target_sq = chess.F2, chess.G7

        base_mvs, b0 = build_keep_orig_bishop_base(w_keep, b_keep)
        # Clear castling rights if any
        if b0.castling_rights != 0:
            for _ in range(4):
                if b0.castling_rights == 0: break
                ch = next(m for m in b0.legal_moves if m.from_square not in w_keep and m.from_square not in b_keep and not b0.is_capture(m) and not b0.gives_check(m))
                b0.push(ch); base_mvs.append(ch.uci())
        mvs, b = extend_clean(base_mvs, promo, ops, 0)
        assert mvs is not None, f"extend_clean failed mirror={mirror}"
        # Now march wp_src straight up its empty file to rank 6, jump one Black knight onto target_sq, and capture!
        b = chess.Board()
        moves = list(mvs)
        for u in moves: b.push(chess.Move.from_uci(u))
        wp_sq = wp_src
        wp_pre = (wp_src & 7) + 40
        bp_sqs = {sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.PAWN, chess.BLACK)}
        b_knights = [sq for sq, pc in b.piece_map().items() if pc == chess.Piece(chess.KNIGHT, chess.BLACK)]
        assert len(b_knights) == 2
        sac_bn = b_knights[-1]
        st = Counter()
        done = False
        for _ in range(140):
            color = b.turn
            if color == chess.WHITE and wp_sq == wp_pre and sac_bn == target_sq:
                m = chess.Move(wp_sq, target_sq)
                if b.is_legal(m):
                    b.push(m); moves.append(m.uci()); done = True; break
            chosen = None
            if color == chess.WHITE and wp_sq != wp_pre:
                m = chess.Move(wp_sq, wp_sq + 8)
                if b.is_legal(m):
                    b.push(m); ok = not b.is_stalemate() and not b.is_checkmate(); b.pop()
                    if ok: chosen = m; wp_sq += 8
            elif color == chess.BLACK and sac_bn != target_sq:
                forb = set(b.piece_map().keys()) - {sac_bn}
                path = knight_path(sac_bn, target_sq, forb)
                if path and len(path) >= 2:
                    m = chess.Move(sac_bn, path[1])
                    if b.is_legal(m):
                        if path[1] == target_sq and wp_sq == wp_pre:
                            b.push(m); ok = chess.Move(wp_sq, target_sq) in b.legal_moves; b.pop()
                            if ok: chosen = m; sac_bn = m.to_square
                        elif not b.gives_check(m):
                            b.push(m); ok = not b.is_stalemate(); b.pop()
                            if ok: chosen = m; sac_bn = m.to_square
            if chosen is None:
                blk = {target_sq} | ({wp_sq + 8} if wp_sq != wp_pre else set())
                best_sc = (999, 999, 999, 999)
                for m in b.legal_moves:
                    if m.from_square in bp_sqs or m.from_square == wp_sq: continue
                    if b.is_capture(m) or b.gives_check(m): continue
                    if color == chess.BLACK and m.from_square == sac_bn and sac_bn == target_sq: continue
                    b.push(m)
                    ok = not b.is_stalemate()
                    rep = st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)]
                    b.pop()
                    if not ok: continue
                    to_r, to_f = divmod(m.to_square, 8)
                    sc = (rep, 1 if m.to_square in blk else 0, 0 if m.from_square in blk else 1, abs(2*to_r-7)+abs(2*to_f-7))
                    if sc < best_sc: best_sc = sc; chosen = m
                if chosen and chosen.from_square == sac_bn: sac_bn = chosen.to_square
            assert chosen is not None, f"Rppp P7 stuck {b.fen()}"
            b.push(chosen); moves.append(chosen.uci())
            if b.halfmove_clock == 0: st.clear()
            st[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1
        assert done
        b_ver = verify_fide_game(moves)
        assert b_ver.halfmove_clock <= 45
        return format_prefix_line(f"RPPP_P7_{int(mirror)}", moves)

    lines.append(make_side(False))
    lines.append(make_side(True))
    return lines

def build_plus_r_victims(unres_tsv):
    """Build 7-piece KR + extra Black rook `r` prefixes for every signature in unres_tsv (except Rppp)."""
    needed = set()
    for ln in Path(unres_tsv).read_text().splitlines():
        if not ln.strip(): continue
        inv, fen = ln.split("\t")
        if inv == "Rppp": continue
        b = chess.Board(fen)
        bp = tuple(sorted(sq & 7 for sq in b.pieces(chess.PAWN, chess.BLACK)))
        bo = []
        for sq, pc in b.piece_map().items():
            if pc.color == chess.BLACK and pc.piece_type not in (chess.KING, chess.PAWN):
                if pc.piece_type == chess.BISHOP:
                    bo.append('bL' if (((sq>>3)+(sq&7))&1) else 'bD')
                else:
                    bo.append(pc.symbol())
        needed.add((bp, tuple(sorted(bo))))
    print(f"Building +r (Black rook victim) 7-piece prefixes for {len(needed)} unique KR configs...", flush=True)
    plans_by_cnt = {k: list(get_black_pawn_plans(k)) for k in range(4)}
    lines = []
    for bp_files, bo in sorted(needed):
        for fms, init_bp, ops, nsac in [p for p in plans_by_cnt[len(bp_files)] if p[0] == bp_files]:
            # Build KR + bo + ['r'] (7-piece!)
            mvs, b = build_config((), ['R'], init_bp, list(bo) + ['r'], ops, nsac, 0)
            if mvs is None:
                mvs, b = build_doubled_with_orig_heavy('R', init_bp, list(bo) + ['r'], ops, nsac)
            if mvs is not None:
                lines.append(format_prefix_line(f"KR_r_{len(b.piece_map())}", mvs))
    return lines

if __name__ == "__main__":
    t0 = time.time()
    lines = build_rppp_passed_p7_doubled()
    print(f"Built {len(lines)} Rppp passed-P7 doubled prefixes ({time.time()-t0:.1f}s)", flush=True)
    lines += build_plus_r_victims("/Users/computer/checkmate-work/tracks/t16_six_piece/unres_KR_v2_s2h.tsv")
    outp = Path("/Users/computer/checkmate-work/tracks/t16_six_piece/prefixes_KR_final.txt")
    outp.write_text("\n".join(lines) + "\n")
    print(f"Wrote {len(lines)} verified final KR prefixes in {time.time()-t0:.2f}s!", flush=True)
