#!/usr/bin/env python3
"""
Generate complete, 100% python-chess-2.0.0 verified opening prefix books for:
  KB vs K+3, KR vs K+3, KQ vs K+3 (6-piece direct + 7-piece +n/+N + 8-piece +NN + KP/KP+n promo + KR castling).

Strategy:
1. Build and cache minimal stripped bases (K + k + chosen White rank-2 pawns + chosen Black rank-7 pawns).
2. Extend each stripped base via straight-file pawn promotions to hit EVERY required signature
   (piece types, bishop square colors, distinct pawn files, rights=0 or White castling rights).
3. Verify EVERY generated prefix with verify_fide_game (legality, clock <= 45, no 5-fold rep,
   exact Black-first starter-swap join!).
"""
import chess
import sys
import time
from itertools import combinations, combinations_with_replacement
from pathlib import Path
from gen_prefixes import build_stripped_base, extend_with_promotions, verify_fide_game

# Square color convention: (rank + file) & 1 -> 1 = LIGHT, 0 = DARK
# White promotes on rank 7 (rank 8): light files = {0,2,4,6} (a,c,e,g), dark files = {1,3,5,7} (b,d,f,h)
# Black promotes on rank 0 (rank 1): dark files  = {0,2,4,6} (a,c,e,g), light files = {1,3,5,7} (b,d,f,h)
W_LIGHT_FILES = [0, 2, 4, 6]
W_DARK_FILES  = [1, 3, 5, 7]
B_LIGHT_FILES = [1, 3, 5, 7]
B_DARK_FILES  = [0, 2, 4, 6]

def build_stripped_base_safe(keep_w_files, keep_b_files, keep_w_castling=0):
    """Wrapper that handles keep_w_castling cleanly by pushing c2/g2 pawns if needed so knight never checks Ke1."""
    if keep_w_castling == 0:
        return build_stripped_base(keep_w_files, keep_b_files, 0)
    # Build castling-preserving stripped base:
    # Start e2e4 (or d2d4), push c2c3 and g2g3 early if not kept, then hunt cleanly without moving Ke1 or kept rook!
    keep_w_files = set(keep_w_files)
    keep_b_files = set(keep_b_files)
    first_file = None
    for f in [4, 3, 5, 2, 7, 0, 1, 6]:
        if f not in keep_w_files:
            first_file = f
            break
    assert first_file is not None
    b = chess.Board()
    moves = []
    def push_m(m):
        assert b.is_legal(m), f"Illegal {m.uci()} at {b.fen()}"
        b.push(m); moves.append(m.uci())

    fc = "abcdefgh"[first_file]
    push_m(chess.Move.from_uci(f"{fc}2{fc}4"))
    push_m(chess.Move.from_uci("b8a6"))
    # Push c2c3 or g2g3 if not kept and not first_file, so Black knight never delivers un-blockable check on c2/g2!
    if 2 not in keep_w_files and first_file != 2:
        push_m(chess.Move.from_uci("c2c3"))
        push_m(chess.Move.from_uci("a6b8"))
        push_m(chess.Move.from_uci("g1f3"))
        push_m(chess.Move.from_uci("b8a6"))
    else:
        push_m(chess.Move.from_uci("g1f3"))
    if 6 not in keep_w_files and first_file != 6:
        if b.turn == chess.BLACK:
            push_m(chess.Move.from_uci("a6b4"))
        push_m(chess.Move.from_uci("g2g3"))
        if b.turn == chess.BLACK:
            pass
    # Wait: let's just run a clean specialized loop for castling base!
    keep_w_sqs = {8 + f for f in keep_w_files}
    keep_b_sqs = {48 + f for f in keep_b_files}
    if keep_w_castling & 1: keep_w_sqs.add(chess.A1)
    if keep_w_castling & 2: keep_w_sqs.add(chess.H1)
    # Find hunter knights
    wk_hunter = chess.F3
    bk_hunter = chess.B4 if b.piece_at(chess.B4) == chess.Piece(chess.KNIGHT, chess.BLACK) else chess.A6

    from collections import Counter
    from gen_prefixes import knight_path
    recent = Counter()
    def targets(color):
        opp = not color
        kept_opp = keep_b_sqs if color == chess.WHITE else keep_w_sqs
        opp_h = bk_hunter if color == chess.WHITE else wk_hunter
        return [sq for sq, pc in b.piece_map().items()
                if pc.color == opp and pc.piece_type != chess.KING and sq not in kept_opp and sq != opp_h]

    for step in range(500):
        color = b.turn
        hunter = wk_hunter if color == chess.WHITE else bk_hunter
        opp_h = bk_hunter if color == chess.WHITE else wk_hunter
        kept_own = keep_w_sqs if color == chess.WHITE else keep_b_sqs
        kept_opp = keep_b_sqs if color == chess.WHITE else keep_w_sqs
        own_k = b.king(color)
        opp_k = b.king(not color)
        if b.is_check():
            chosen = None
            for m in b.legal_moves:
                if m.from_square in kept_own or m.to_square in kept_opp or m.to_square == opp_h: continue
                if color == chess.WHITE and m.from_square == own_k: continue
                if m.from_square == own_k or m.from_square == hunter:
                    chosen = m; break
            assert chosen is not None, f"Castling check escape failed {b.fen()}"
            if chosen.from_square == hunter:
                if color == chess.WHITE: wk_hunter = chosen.to_square
                else: bk_hunter = chosen.to_square
            push_m(chosen); continue
        wt, bt = targets(chess.WHITE), targets(chess.BLACK)
        if not wt and not bt: break
        targs = wt if color == chess.WHITE else bt
        chosen = None
        if targs:
            own_occ = b.occupied_co[color]
            opp_k_natt = set()
            kr, kf = divmod(opp_k, 8)
            for dr, df in [(-2,-1),(-2,1),(-1,-2),(-1,2),(1,-2),(1,2),(2,-1),(2,1)]:
                nr, nf = kr + dr, kf + df
                if 0 <= nr < 8 and 0 <= nf < 8: opp_k_natt.add(nr*8+nf)
            base_forb = {sq for sq in range(64) if (own_occ >> sq) & 1} | kept_opp | {opp_h, opp_k}
            for avoid_chk in (True, False):
                best_sc, best_m = (999, 999), None
                for t in targs:
                    forb = set(base_forb)
                    if avoid_chk: forb |= opp_k_natt
                    forb.discard(t)
                    path = knight_path(hunter, t, forb)
                    if not path or len(path) < 2: continue
                    m = chess.Move(hunter, path[1])
                    if not b.is_legal(m): continue
                    b.push(m)
                    ok = not b.is_checkmate() and not b.is_stalemate()
                    if ok and b.is_check():
                        ok = any(
                            (em.from_square == opp_k or em.from_square == opp_h)
                            and em.to_square != m.to_square and em.to_square not in kept_own
                            and not (color == chess.BLACK and em.from_square == opp_k)
                            for em in b.legal_moves
                        )
                    key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                    rep = recent[key]
                    b.pop()
                    if ok and rep < 2:
                        sc = (1 if (t in opp_k_natt and avoid_chk) else 0, len(path), rep)
                        if sc < best_sc: best_sc = sc; best_m = m
                if best_m: chosen = best_m; break
        if chosen is None:
            best_sc = (999, 999)
            for m in b.legal_moves:
                if m.from_square in kept_own or m.to_square in kept_opp or m.to_square == opp_h: continue
                if color == chess.WHITE and m.from_square == own_k: continue
                if m.from_square != hunter and m.from_square != own_k: continue
                if b.gives_check(m): continue
                b.push(m)
                key = (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)
                rep = recent[key]; ok = not b.is_stalemate()
                b.pop()
                if ok:
                    sc = (rep, 0 if m.from_square == hunter else 1)
                    if sc < best_sc: best_sc = sc; chosen = m
        assert chosen is not None, f"Castling hunt stuck {b.fen()}"
        if chosen.from_square == hunter:
            if color == chess.WHITE: wk_hunter = chosen.to_square
            else: bk_hunter = chosen.to_square
        push_m(chosen)
        if b.halfmove_clock == 0: recent.clear()
        recent[(b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings, b.turn)] += 1

    # Cleanup: wk_hunter eats bk_hunter, then bk eats wk_hunter, then bk moves off e8
    want_cr = (chess.BB_A1 if (keep_w_castling & 1) else 0) | (chess.BB_H1 if (keep_w_castling & 2) else 0)
    for step in range(200):
        has_wh = wk_hunter is not None and b.piece_at(wk_hunter) == chess.Piece(chess.KNIGHT, chess.WHITE)
        has_bh = bk_hunter is not None and b.piece_at(bk_hunter) == chess.Piece(chess.KNIGHT, chess.BLACK)
        if not has_wh and not has_bh and b.castling_rights == want_cr: break
        color = b.turn; wk = b.king(chess.WHITE); bk = b.king(chess.BLACK)
        chosen = None
        if color == chess.WHITE:
            if has_bh and has_wh and chess.Move(wk_hunter, bk_hunter) in b.legal_moves:
                chosen = chess.Move(wk_hunter, bk_hunter); wk_hunter = bk_hunter; bk_hunter = None
            elif has_bh and has_wh:
                forb = set(b.piece_map().keys()) - {wk_hunter, bk_hunter}
                path = knight_path(wk_hunter, bk_hunter, forb)
                if path and len(path) >= 2:
                    m = chess.Move(wk_hunter, path[1])
                    if b.is_legal(m) and not b.gives_check(m): chosen = m; wk_hunter = m.to_square
            elif has_wh:
                bkr, bkf = divmod(bk, 8)
                targs2 = []
                for dr in (-1,0,1):
                    for df in (-1,0,1):
                        if dr==0 and df==0: continue
                        nr, nf = bkr+dr, bkf+df
                        if 0<=nr<8 and 0<=nf<8:
                            sq = nr*8+nf
                            if (b.piece_at(sq) is None or sq == wk_hunter) and chess.square_distance(sq, wk) > 1:
                                if not any(sq in b.attacks(ps) for ps in keep_w_sqs): targs2.append(sq)
                if wk_hunter not in targs2:
                    forb = set(b.piece_map().keys()) - {wk_hunter}
                    best_m, best_l = None, 999
                    for t in targs2:
                        p = knight_path(wk_hunter, t, forb)
                        if p and len(p) < best_l:
                            m = chess.Move(wk_hunter, p[1])
                            if b.is_legal(m) and not b.gives_check(m): best_l = len(p); best_m = m
                    if best_m: chosen = best_m; wk_hunter = chosen.to_square
            if chosen is None:
                for m in b.legal_moves:
                    if m.from_square in keep_w_sqs or m.from_square == wk or m.to_square in keep_b_sqs: continue
                    if not b.gives_check(m):
                        chosen = m
                        if m.from_square == wk_hunter: wk_hunter = m.to_square
                        break
        else:
            if has_wh and chess.Move(bk, wk_hunter) in b.legal_moves:
                chosen = chess.Move(bk, wk_hunter); wk_hunter = None
            if chosen is None:
                best_sc = (999, 999)
                for m in b.legal_moves:
                    if m.from_square in keep_b_sqs or m.to_square in keep_w_sqs: continue
                    if b.gives_check(m): continue
                    b.push(m); ok = not b.is_stalemate(); b.pop()
                    if not ok: continue
                    if m.from_square == bk:
                        d = chess.square_distance(m.to_square, wk_hunter) if has_wh else (0 if m.to_square != chess.E8 else 1)
                        sc = (0, d)
                    else: sc = (1, 0)
                    if sc < best_sc: best_sc = sc; chosen = m
                if chosen and chosen.from_square == bk_hunter: bk_hunter = chosen.to_square
        assert chosen is not None, f"Castling cleanup stuck {b.fen()}"
        push_m(chosen)
    return moves, verify_fide_game(moves)


# Base cache: (frozenset(keep_w), frozenset(keep_b), keep_w_castling) -> moves
BASE_CACHE = {}
def get_base(kw, kb, cr=0):
    key = (frozenset(kw), frozenset(kb), cr)
    if key not in BASE_CACHE:
        mvs, _ = build_stripped_base_safe(kw, kb, cr)
        BASE_CACHE[key] = mvs
    return BASE_CACHE[key]

def choose_files_and_build(w_pawns, w_officers, b_pawns, b_officers, cr=0):
    """
    w_pawns: tuple of distinct files 0..7 to keep as White pawns
    w_officers: list of tags in {'N','R','Q','BL','BD'} (note: if cr!=0, ONE 'R' is already kept via cr!)
    b_pawns: tuple of distinct files 0..7 to keep as Black pawns
    b_officers: list of tags in {'n','r','q','bL','bD'}
    Returns verified UCI move list!
    """
    kw = set(w_pawns)
    kb = set(b_pawns)
    # Occupied pawn files we must avoid for promoting opponent pawns (Wait: promoting White pawns
    # must avoid ALL of kb; promoting Black pawns must avoid ALL of kw! And all promo files must be disjoint from each other too!)
    promo_plan = []

    used_w_promo = set()
    used_b_promo = set()

    # For White officers (note: if cr!=0, one R is kept on a1/h1, not promoted!)
    w_off_rem = list(w_officers)
    if cr != 0:
        assert 'R' in w_off_rem
        w_off_rem.remove('R')

    # Assign specific bishop colors FIRST (most constrained), then N/R/Q!
    # Also ensure White promo files do NOT collide with kb or kw or used_b_promo
    def pick_file(pref_list, forbidden):
        for f in pref_list:
            if f not in forbidden:
                return f
        return None

    # Sort officers: bishops first
    w_sorted = [x for x in w_off_rem if x in ('BL', 'BD')] + [x for x in w_off_rem if x not in ('BL', 'BD')]
    b_sorted = [x for x in b_officers if x in ('bL', 'bD')] + [x for x in b_officers if x not in ('bL', 'bD')]

    # Try assigning White then Black, avoiding cross-file collisions between ANY kept pawn and ANY promo file
    # (Wait: a White kept pawn on file f does NOT block a Black promo if... actually yes, a White pawn on f2 blocks a Black pawn reaching f1! So promo files must be completely disjoint from kw | kb | other_promos!)
    forb_all = set(kw) | set(kb)
    for tag in w_sorted:
        prefs = W_LIGHT_FILES if tag == 'BL' else (W_DARK_FILES if tag == 'BD' else [0,1,2,3,4,5,6,7])
        f = pick_file(prefs, forb_all)
        assert f is not None, f"No free file for W {tag}: kw={kw} kb={kb} forb={forb_all}"
        forb_all.add(f); kw.add(f)
        promo_plan.append((chess.WHITE, f, tag[0].lower()))
    for tag in b_sorted:
        prefs = B_LIGHT_FILES if tag == 'bL' else (B_DARK_FILES if tag == 'bD' else [0,1,2,3,4,5,6,7])
        f = pick_file(prefs, forb_all)
        assert f is not None, f"No free file for B {tag}: kw={kw} kb={kb} forb={forb_all}"
        forb_all.add(f); kb.add(f)
        promo_plan.append((chess.BLACK, f, tag[0].lower()))

    base_mvs = get_base(kw, kb, cr)
    if promo_plan:
        mvs, b = extend_with_promotions(base_mvs, promo_plan)
    else:
        mvs = base_mvs
        b = verify_fide_game(mvs)
    return mvs, b

def format_prefix_line(label, moves):
    """Format in Checkmate-Five prefix format: uppercase promotion char for White, lowercase for Black."""
    b = chess.Board()
    out = [label]
    for u in moves:
        m = chess.Move.from_uci(u)
        if m.promotion:
            ch = chess.piece_symbol(m.promotion)
            if b.turn == chess.WHITE:
                ch = ch.upper()
            out.append(u[:4] + ch)
        else:
            out.append(u)
        b.push(m)
    return " ".join(out)

def enum_black_configs(k_black):
    """Yield all (b_pawns_tuple, b_officers_list) for k_black black non-king pieces (distinct pawn files, bishop colors)."""
    # Split k_black into bp pawns + bo officers
    off_types = ['n', 'bL', 'bD', 'r', 'q']
    for bp in range(k_black + 1):
        bo = k_black - bp
        for pfiles in combinations(range(8), bp):
            for offs in combinations_with_replacement(off_types, bo):
                yield pfiles, list(offs)

def generate_lone_winner_book(winner_char, out_path):
    """
    Generate complete prefix book for K+{winner_char} vs K+3:
    1. Direct 6-piece prefixes: K+{winner} vs K+3 (all distinct Black pawn files & bishop colors)
    2. 7-piece +n prefixes: K+{winner} vs K+3+n (for White mating captures!)
    3. 7-piece +N prefixes: K+{winner}+N vs K+3 (for un-doubling Black pawns when bp >= 2!)
    4. 8-piece +NN prefixes: K+{winner}+N+N vs K+3 (for un-tripling Black pawns when bp == 3!)
    5. 6-piece KP vs K+3 & 7-piece KP+n vs K+3 (for mating promotions P->B/R/Q, quiet or capture!)
    6. For R: 6-piece castling prefixes (cr=1 and cr=2) for O-O# and O-O-O#!
    """
    t0 = time.time()
    w_tags = ['BL', 'BD'] if winner_char == 'B' else [winner_char]
    lines = []
    seen = set()

    def add(wp, wo, bp, bo, cr=0):
        sig_key = (tuple(sorted(wp)), tuple(sorted(wo)), tuple(sorted(bp)), tuple(sorted(bo)), cr)
        if sig_key in seen:
            return
        seen.add(sig_key)
        mvs, b = choose_files_and_build(wp, wo, bp, bo, cr)
        lbl = f"{winner_char}_{len(b.piece_map())}_{cr}"
        lines.append(format_prefix_line(lbl, mvs))

    b3_list = list(enum_black_configs(3))
    print(f"[{winner_char}] Enumerated {len(b3_list)} distinct 3-black-piece configs.", flush=True)

    # 1. Direct 6-piece + 2. 7-piece +n
    for wt in w_tags:
        for bp, bo in b3_list:
            add((), [wt], bp, bo, 0)
            # 7-piece +n (for mating capture by White piece!)
            if len(bp) + len(bo) + 1 + 1 <= 8:
                add((), [wt], bp, bo + ['n'], 0)
            # 7-piece +N (for un-doubling Black pawns when bp >= 2, or Black capture on ply 2)
            if len(bp) >= 2:
                add((), [wt, 'N'], bp, bo, 0)
            # 8-piece +NN (for tripled Black pawns when bp == 3)
            if len(bp) == 3:
                add((), [wt, 'N', 'N'], bp, bo, 0)
            # Also +bL / +bD? Wait: usually +n suffices, unless Black captured a White piece! Wait: in K+X vs K+3,
            # what if on ply 2 Black captured a White piece? Restoring White N (+N) handles that too!
            if len(bp) <= 1:
                add((), [wt, 'N'], bp, bo, 0)

    # 5. Promotion prefixes: KP vs K+3 (6-piece) & KP+n vs K+3 (7-piece)
    # Note: for KP vs K+3, White pawn can be on any file f in 0..7; if f is also in bp, that's ok because
    # KP is a KEPT pawn (doesn't promote in the prefix!), only Black promos must avoid f!
    for bp, bo in b3_list:
        for wf in range(8):
            # Check enough free files for Black promos (8 - |{wf}| - |bp| >= len(bo))
            used = len(set(bp) | {wf})
            if 8 - used >= len(bo):
                add((wf,), [], bp, bo, 0)
            if 8 - used >= len(bo) + 1:
                add((wf,), [], bp, bo + ['n'], 0)

    # 6. Castling prefixes for R (cr=1 WQ, cr=2 WK)
    if winner_char == 'R':
        for bp, bo in b3_list:
            add((), ['R'], bp, bo, 1)
            add((), ['R'], bp, bo, 2)

    Path(out_path).write_text("\n".join(lines) + "\n")
    dt = time.time() - t0
    print(f"[{winner_char}] Wrote {len(lines)} verified prefixes (from {len(BASE_CACHE)} cached bases) to {out_path} in {dt:.2f}s!", flush=True)

if __name__ == "__main__":
    wch = sys.argv[1]
    outp = sys.argv[2]
    generate_lone_winner_book(wch, outp)
