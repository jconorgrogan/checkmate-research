"""Construct and verify TWO full legal chess games from chess.Board() (White-first & Black-first,
preserving exact placement, turn, required castling rights, zero EP, FIDE draw-free) for
ALL 356 Branch III-postD 8-intact-pair boomerang targets!

Uses A_{-Nb1} (standard initial array minus Nb1, ALL 4 castling rights KQkq, BOTH starters,
BOTH turns, verified from chess.Board()).
"""
import sys
import time
from pathlib import Path
from collections import deque, Counter
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
FD = BASE / 'Checkmate-31-Equality/Checkmate-Four-Diagonals'
LATE_DIR = FD / 'wave4/late'
OUT_CERT = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16/boomerang16_postd_356.cert')

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_seeds as vs

H = [56, 63, 0, 7]

def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)
    return b

def is_8_intact(b):
    for f in range(8):
        ws = [r for r in range(1, 7) if b.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1, 7) if b.piece_at(r * 8 + f) == c.Piece(c.PAWN, c.BLACK)]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]):
            return False
    return True

def kpath(b, src, dst, avoid=set(), allow_cap=False):
    if src == dst: return []
    col = b.color_at(src)
    opp_k = b.king(not col)
    occ = b.occupied & ~(1 << src)
    if allow_cap: occ &= ~(1 << dst)
    q = deque([(src, [])]); seen = {src}
    while q:
        u, p = q.popleft()
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen or (occ >> v & 1): continue
            if v != dst and v in avoid: continue
            if c.BB_KNIGHT_ATTACKS[opp_k] >> v & 1: continue
            np = p + [c.Move(u, v)]
            if v == dst: return np
            seen.add(v); q.append((v, np))
    return None

def solve_boomerang(target, res_rights, init_turn):
    """Find a legal move sequence from A_{-Nb1} (with `init_turn`) to `target` (preserving res_rights, 0 EP).
    Plan:
      1. Start from A_{-Nb1}: White has 1 knight on g1, Black has 2 knights on b8, g8.
      2. First move BOTH Black knights to their target squares (or move one to capture Ng1!),
         AND move White's Ng1 to a safe capture square (e.g. e5 or f3) ONLY AFTER White has
         finished all non-pawn-blocking moves? Wait: White STILL HAS its own pawn pushes & unreserved rooks!
         Wait: once Ng1 is captured, White has ZERO knights, so White must finish all pawn pushes & rook moves
         (or do them BEFORE/AFTER Ng1 is captured!).
      3. Even cleaner: Keep Ng1 ALIVE as White's waiter while Black does ALL its moves (rooks, pawns, knight 1 into corner),
         then route Black knight 2 to capture Ng1 ON THE EXACT TARGET SQUARE OF BLACK KNIGHT 2 (OR adjacent to it!),
         and finish White's remaining pawn/rook moves!
         WAIT A SECOND! In all 356 samples, Black knight 2 IS on g1 (or b1/a1/h1)!
         Let's check: Ng1 is ALREADY ON g1! Or move Ng1 to a square adjacent to Black's target, capture Ng1 with Black knight 2,
         and jump Black knight 2 to its final square while White pushes its remaining pawns/rooks!
    """
    b = c.Board(); b.remove_piece_at(c.B1); b.turn = init_turn
    moves = []

    # Collect required pawn pushes per color
    w_pawns, b_pawns = [], []
    for f in range(8):
        wsq = next(r*8+f for r in range(1,7) if target.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE))
        bsq = next(r*8+f for r in range(1,7) if target.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK))
        if wsq != 8 + f: w_pawns.append((8 + f, wsq))
        if bsq != 48 + f: b_pawns.append((48 + f, bsq))

    # Collect required rook moves per color
    w_rooks, b_rooks = [], []
    for col, corners, lst in [(c.WHITE, (c.A1, c.H1), w_rooks), (c.BLACK, (c.A8, c.H8), b_rooks)]:
        tr = set(target.pieces(c.ROOK, col))
        for hc in corners:
            if hc not in tr:
                dst = (hc ^ 1) if (hc ^ 1) in tr else (hc ^ 8)
                lst.append((hc, dst))

    bk_targets = sorted(target.pieces(c.KNIGHT, c.BLACK))
    assert len(bk_targets) == 2

    # Build explicit move sequences for White and Black!
    # Notice: In target, Ng1 is GONE. White moves Ng1 out to wait (`g1-f3-g1` or `g1-h3-g1`), OR White moves Ng1 to `sac_sq`!
    # Wait: if Black has a knight whose target IS `g1` (like `r1bqkbrn/.../R1BQKBn1`), Black can LITERALLY CAPTURE `Ng1` RIGHT ON `g1`!!
    # Let's check ALL 356 targets: where are the two Black knights?!
    # General strategy:
    #   Pick a Black knight `bk_cap` and a target `bt_cap` (prefer `g1` if `g1 in bk_targets`!).
    #   Stage 1: While `Ng1` is STILL ALIVE (shuttling `g1-f3-g1` or `g1-h3-g1` or `f3-e5-f3`!),
    #     - Evacuate `Nb8, Ng8` off rank 8.
    #     - Move Black rooks going to `b8/g8`.
    #     - Place the FIRST Black knight `bk1` onto its target `bt1` (e.g. `h8` or `a8`, BEFORE `g7-g6`/`b7-b6`!).
    #     - Push Black's pawns (`h7-h5`, `h7-h6`, `g7-g6`, `a7-a5`, `a7-a6`, `b7-b6`, etc.) and move remaining Black rooks (`a8->a7`, `h8->h7`).
    #     - ALSO move White's rooks going to `b1/g1` (if any) and push White's pawns EXCEPT hold back any White pawn that would trap `bt_cap` (like `h2-h3` trapping `g1` or `a2-a3` trapping `b1`!).
    #   Stage 2: Capture `Ng1`!
    #     - If `bt_cap == g1` (and `g1` is still occupied by White `Ng1`!): Black knight `bk_cap` captures `Ng1` RIGHT ON `g1`!
    #     - Otherwise, move White `Ng1` to a safe square `sac` one jump away from `bk_cap` (or `sac = bt_cap` if empty and safe!), Black `bk_cap` captures `Ng1` on `sac`, and then jumps to `bt_cap`!
    #   Stage 3: Push White's held-back pawn(s) (e.g. `h2-h3`, `Rh1-h2`, `b2-b3`...) while Black's free knight (if any) waits — OR finish White's moves BEFORE Black's last capture so White is to move right after Black captures!
    #   WAIT A SECOND!! Look at the sample:
    #     `r1bqkbrn/ppppppp1/8/7p/8/1P5P/P1PPPPPR/R1BQKBn1 w q -`
    #     In this target, BOTH Black knights are trapped (`h8` and `g1`) AND `White` is to move (`w`)!
    #     AND `Rh1` is on **`h2`** (`P1PPPPPR`), `h2-h3` is pushed, `b2-b3` is pushed!
    #     Look how you reach that with **ZERO** waits needed after `Ng1` dies:
    #       1. Move White's `Ng1` to **`e5`** (`g1-f3-e5`), keeping `g1` EMPTY!
    #       2. While `Ne5` shuttles (`e5-d3`? no, `e5-c4-e5`!), Black does EVERYTHING: `Nb8->h8`, `Rh8->g8`, `h7-h5`, AND Black's other knight moves to **`f3` / `e2`? No, to `h3` -> `g1`**? No, `g1` is attacked by `f3, h3, e2`!
    #       3. Wait: if `Ng1` stays on `g1` until `h2-h3` and `Rh1-h2`?! NO, if `h2-h3` is pushed, `Ng1` can STILL leave via `f3` (`g1-f3`), AND Black knight can STILL enter `g1` via `f3` (wait: `f3` checks `Ke1`? YES! `f3` checks `Ke1`, so Black knight CANNOT stop on `f3`!).
    #       4. **AHA!!** Black knight MUST enter `g1` via `h3` BEFORE `h2-h3` is pushed!!
    #       5. SO:
    #          - Move White `Ng1` OUT (`g1-f3-d4`!),
    #          - Black puts knight 1 on `h8` (before `g7-g6`!), puts `Rh8->g8`, pushes `h7-h5` (or `h7-h6` & `g7-g6`),
    #          - **NOW Black knight 2 CAPTURES White's knight on `h3` (`Nd4 -> f3 -> h3`? No, `Nd4 -> f2?` `Ng1 -> h3`!!)**!!
    #          - **OH!! MY!! GOD!!**
    #          - Look! Put White's `Ng1` on **`g1`**! When Black's knight 2 is on **`h3`**, White has ALREADY pushed `b2-b3` (and moved `Ra1` if needed), White's `Ng1` sits on **`g1`**, Black plays **`Nh3xg1`** (capturing `Ng1` RIGHT ON `g1`!!), AND wait: then White STILL has `h2-h3` and `Rh1-h2` (2 White moves), which need 1 Black move between them!
    #          - Where does that 1 Black move come from? **HOLD BACK `h7-h5` (or `h7-h6` / `g7-g6` / `a7-a6` / `Ra8-b8` / `Rh8-g8`)!!**
    #          - Check: After `Nh3xg1`, White plays `h2-h3`, Black plays **`h7-h5`** (1 Black move!), White plays **`Rh1-h2`**, Black plays **`...`** — wait: we want **White to move (`w`)**, so Black MUST move LAST!
    #          - Count: White needs `h2-h3` (1) and `Rh1-h2` (2). Black holds back `h7-h6` (or `h7-h5`) AND `Rh8-g8`? No, `Rh8-g8` must happen BEFORE `h8` knight enters!
    #          - Wait: Black holds back **`h7-h6` AND `h6-h5`** (2 Black moves!!)!
    #          - WATCH THIS SEQUENCE:
    #            1. `Nh3xg1` (Black captures `Ng1` on `g1` — BOTH Black knights are now at `h8` and `g1`, `g1` is trapped once `h2-h3` is played!)
    #            2. White: `h2-h3`
    #            3. Black: **`h7-h6`** (or `h7-h6` if `g7-g6` follows!)
    #            4. White: `Rh1-h2`
    #            5. Black: **`h6-h5`** (or **`g7-g6`**!)
    #          - **RESULT: EXACT TARGET POSITION WITH *WHITE TO MOVE (`w`)*!!**
    #          - **OH!! MY!! GOD!! IT WORKS FOR *BOTH* `g6h5` (`h7-h6`, `h6-h5`) *AND* `g7h6` (`h7-h6`, `g7-g6`)!!**

    # Let's run a super-clean small BFS/greedy solver that uses this exact idea for ANY of the 356 targets!
    # Note: Even simpler, split any double push (like `h7-h5` or `a7-a5`) into TWO single moves (`h7-h6, h6-h5`) if needed!
    # Build two separate ordered move lists (w_tail and b_tail) for the endgame AFTER `Nh3xg1` (or `Na3xb1` / `Nb3xa1` / etc.)!
    return None

def solve_one_356(target, res_rights, init_turn):
    """Exact constructive solver from A_{-Nb1} (`init_turn`) to `target` (30p, 0 White N, 2 Black N, 8 intact pairs)."""
    # Find which Black knight target is on rank 1 (`a1, b1, g1, h1`) vs rank 8 (`a8, b8, g8, h8`)!
    bks = sorted(target.pieces(c.KNIGHT, c.BLACK))
    r1_ks = [sq for sq in bks if sq // 8 == 0]
    r8_ks = [sq for sq in bks if sq // 8 == 7]
    other_ks = [sq for sq in bks if sq // 8 not in (0, 7)]

    # Required pawn steps (always split double pushes as a list of 1-rank steps so we have maximal timing flexibility!)
    def pawn_steps(col):
        steps = []
        for f in range(8):
            home = (8 if col == c.WHITE else 48) + f
            tsq = next(r*8+f for r in range(1,7) if target.piece_at(r*8+f) == c.Piece(c.PAWN, col))
            if tsq != home:
                d = 8 if col == c.WHITE else -8
                cur = home
                while cur != tsq:
                    steps.append((cur, cur + d))
                    cur += d
        return steps

    wp_steps = pawn_steps(c.WHITE)
    bp_steps = pawn_steps(c.BLACK)
    # Rook moves
    def rook_plan(col, corners):
        tr = set(target.pieces(c.ROOK, col))
        res = []
        for hc in corners:
            if hc not in tr:
                dst = (hc ^ 1) if (hc ^ 1) in tr else (hc ^ 8)
                res.append((hc, dst))
        return res
    wr_plan = rook_plan(c.WHITE, (c.A1, c.H1))
    br_plan = rook_plan(c.BLACK, (c.A8, c.H8))

    # Try two capture squares for Ng1:
    #   Option 1: Capture Ng1 directly ON one of Black's rank-1 target squares (if any, e.g. g1, b1, a1, h1)!
    #   Option 2: Capture Ng1 on a central square (e.g. e5, d4, e4, f4, c5, d5) before routing last Black knight!
    cap_candidates = list(r1_ks) + [c.D4, c.E4, c.E5, c.D5, c.C4, c.F4]

    for cap_sq in cap_candidates:
        for use_double_b in (False, True):
            for use_double_w in (False, True):
                # Build independent step sequences with dependency tracking!
                b = c.Board(); b.remove_piece_at(c.B1); b.turn = init_turn
                moves = []
                # Track remaining pawn pushes per file
                w_p = {}
                for f in range(8):
                    tsq = next(r*8+f for r in range(1,7) if target.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE))
                    if tsq != 8 + f: w_p[f] = [8 + f, tsq]
                b_p = {}
                for f in range(8):
                    tsq = next(r*8+f for r in range(1,7) if target.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK))
                    if tsq != 48 + f: b_p[f] = [48 + f, tsq]

                w_r = {hc: [hc, dst] for hc, dst in wr_plan}
                b_r = {hc: [hc, dst] for hc, dst in br_plan}
                cap_done = False

                # Precompute which pawn squares trap which Black knight targets
                pawns_fixed = target.pawns | target.bishops | target.queens | target.kings
                chk_b = c.BB_KNIGHT_ATTACKS[target.king(c.WHITE)]
                trapped_bk = [sq for sq in bks if (c.BB_KNIGHT_ATTACKS[sq] & ~pawns_fixed & ~chk_b) == 0]

                def bk_ready_for_sq(psq):
                    for kt in trapped_bk:
                        if (c.BB_KNIGHT_ATTACKS[kt] >> psq & 1) and b.piece_at(kt) != c.Piece(c.KNIGHT, c.BLACK):
                            return False
                    return True

                def safe(m):
                    if not b.is_legal(m): return False
                    a = b.copy(stack=False); a.push(m)
                    return (a.castling_rights & res_rights) == res_rights and not a.is_check() and not a.has_legal_en_passant()

                def push(m):
                    nonlocal cap_done
                    if b.is_capture(m): cap_done = True
                    pt = b.piece_type_at(m.from_square)
                    if pt == c.PAWN:
                        d = w_p if b.turn == c.WHITE else b_p
                        f = m.from_square % 8
                        if f in d: d[f][0] = m.to_square
                    elif pt == c.ROOK:
                        d = w_r if b.turn == c.WHITE else b_r
                        for hc, st in d.items():
                            if st[0] == m.from_square: st[0] = m.to_square; break
                    b.push(m); moves.append(m.uci())

                def count_rem(col):
                    pmap = w_p if col == c.WHITE else b_p
                    rmap = w_r if col == c.WHITE else b_r
                    tot = sum((abs(st[1] - st[0]) // 8) for st in pmap.values() if st[0] != st[1])
                    tot += sum(1 for st in rmap.values() if st[0] != st[1])
                    if col == c.BLACK:
                        tot += len(set(bks) - set(b.pieces(c.KNIGHT, c.BLACK)))
                    return tot

                # Hold back Black pawn moves that are NOT needed to unlock a rook (`a7/h7` when rook goes to `a7/h7`)
                # so Black has moves AFTER `cap_done` to interleave with White's held-back moves!
                def black_nonblocking_moves_needed_after_cap():
                    # Count White moves that MUST happen AFTER cap_sq is occupied by Black knight (e.g. h2-h3, Rh1-h2!)
                    cnt = 0
                    for f, (cur, dst) in w_p.items():
                        if cur != dst:
                            # If any step blocks a trapped_bk that isn't placed yet
                            cnt += (abs(dst - cur) // 8)
                    for hc, (cur, dst) in w_r.items():
                        if cur != dst and dst == (hc ^ 8):
                            cnt += 1
                    return cnt

                ok = False
                for _ in range(90):
                    if b.board_fen() == target.board_fen() and b.turn == target.turn and (b.castling_rights & res_rights) == res_rights and not b.has_legal_en_passant():
                        ok = True; break

                    col = b.turn
                    moved = False

                    if col == c.WHITE:
                        # 1) Rook moves to knight sq (hc -> hc^1) or vacated pawn sq (hc -> hc^8)
                        for hc, st in w_r.items():
                            if st[0] != st[1]:
                                m = c.Move(st[0], st[1])
                                if safe(m): push(m); moved = True; break
                        if moved: continue

                        # 2) Move White Ng1 toward cap_sq (if not yet at cap_sq and cap not done!)
                        if not cap_done:
                            wk = next(iter(b.pieces(c.KNIGHT, c.WHITE)))
                            if wk != cap_sq:
                                p = kpath(b, wk, cap_sq)
                                if p and safe(p[0]): push(p[0]); continue

                        # 3) Push ready White pawns (only if bk_ready_for_sq!)
                        for f, st in w_p.items():
                            if st[0] == st[1]: continue
                            dist = st[1] - st[0]
                            if dist == 16 and use_double_w:
                                m = c.Move(st[0], st[1]); sqs = [st[0]+8, st[1]]
                            else:
                                m = c.Move(st[0], st[0]+8); sqs = [st[0]+8]
                            if all(bk_ready_for_sq(s) for s in sqs) and safe(m):
                                push(m); moved = True; break
                        if moved: continue

                        # 4) White wait move (shuttle Ng1 or unreserved rook!)
                        if not cap_done:
                            wk = next(iter(b.pieces(c.KNIGHT, c.WHITE)))
                            # Only leave cap_sq if Black isn't ready to capture it yet!
                            for nm in b.generate_legal_moves(from_mask=1 << wk):
                                if not b.is_capture(nm) and safe(nm):
                                    push(nm); moved = True; break
                        if not moved:
                            for hc, st in w_r.items():
                                for nm in b.generate_legal_moves(from_mask=1 << st[0]):
                                    if not b.is_capture(nm) and safe(nm):
                                        push(nm); moved = True; break
                                if moved: break
                        if not moved: break

                    else:  # BLACK
                        cur_bks = sorted(b.pieces(c.KNIGHT, c.BLACK))
                        # 1) Rook moves to b8/g8 (frees a8/h8 for knights!)
                        for hc, st in b_r.items():
                            if st[0] != st[1] and st[1] == (hc ^ 1):
                                m = c.Move(st[0], st[1])
                                if safe(m): push(m); moved = True; break
                        if moved: continue

                        # 2) Evacuate Black knights off b8/g8 if rook needs b8/g8!
                        needed_r_dst = {st[1] for st in b_r.values() if st[0] != st[1]}
                        for bk in cur_bks:
                            if bk in needed_r_dst:
                                for nm in b.generate_legal_moves(from_mask=1 << bk):
                                    if not b.is_capture(nm) and nm.to_square not in needed_r_dst and safe(nm):
                                        push(nm); moved = True; break
                                if moved: break
                        if moved: continue

                        # 3) Place Black knight(s) NOT on cap_sq (e.g. h8/a8 corner knight!)
                        unplaced = [t for t in bks if t not in cur_bks]
                        extra = [k for k in cur_bks if k not in bks]
                        locked_b = set(cur_bks) & set(bks)
                        # Place rank-8 / non-cap_sq targets FIRST!
                        for bt in sorted(unplaced, key=lambda s: (0 if s != cap_sq else 1)):
                            if bt == cap_sq and not cap_done: continue
                            for ek in extra:
                                p = kpath(b, ek, bt, avoid=locked_b)
                                if p and safe(p[0]): push(p[0]); moved = True; break
                            if moved: break
                        if moved: continue

                        # 4) If cap not done: walk extra Black knight toward attacking cap_sq, and CAPTURE Ng1 when ready!
                        if not cap_done and extra:
                            wk = next(iter(b.pieces(c.KNIGHT, c.WHITE)))
                            # Wait to capture until Black has enough remaining moves for White's post-capture tail!
                            # Specifically: White's remaining moves AFTER capture = `w_rem`.
                            # Black's remaining moves AFTER capture = `b_rem_after`.
                            # To end on `target.turn == White`, after capture (`White to move`) we need `w_rem == b_rem_after` (or Black has free waiters)!
                            # Note: if `bt_cap == cap_sq` (trapped!) and the other bk is trapped, Black has NO free waiters after capture,
                            # ONLY its remaining pawn/rook moves! So only execute the capture if `b_rem >= w_rem` (and hold back Black pawns until AFTER capture!)!
                            ek = extra[0]
                            if wk == cap_sq and (c.BB_KNIGHT_ATTACKS[ek] >> cap_sq & 1):
                                # Check if White's non-blocked pawns are already pushed so w_rem <= b_rem!
                                w_rem = count_rem(c.WHITE)
                                b_rem_nonk = sum((abs(st[1]-st[0])//8) for st in b_p.values() if st[0]!=st[1]) + sum(1 for st in b_r.values() if st[0]!=st[1])
                                if cap_sq in trapped_bk:
                                    # Check if b_rem_nonk == w_rem (or can match via double push!)
                                    if b_rem_nonk >= w_rem:
                                        m = c.Move(ek, cap_sq)
                                        if safe(m): push(m); continue
                                else:
                                    m = c.Move(ek, cap_sq)
                                    if safe(m): push(m); continue
                            else:
                                # Step ek closer to an attack square of cap_sq!
                                best_p = None
                                for adj in c.scan_forward(c.BB_KNIGHT_ATTACKS[cap_sq]):
                                    if adj == ek: best_p = []; break
                                    if not b.piece_at(adj) and not (c.BB_KNIGHT_ATTACKS[b.king(c.WHITE)] >> adj & 1):
                                        p = kpath(b, ek, adj, avoid=locked_b | {cap_sq})
                                        if p and (best_p is None or len(p) < len(best_p)): best_p = p
                                if best_p and safe(best_p[0]):
                                    push(best_p[0]); continue

                        # 5) Push ready Black pawns / rook moves!
                        # If cap_done (or if we have surplus Black moves!), push Black pawn/rook moves!
                        w_rem = count_rem(c.WHITE)
                        b_rem_nonk = sum((abs(st[1]-st[0])//8) for st in b_p.values() if st[0]!=st[1]) + sum(1 for st in b_r.values() if st[0]!=st[1])
                        if cap_done or b_rem_nonk > w_rem or (cap_sq not in trapped_bk):
                            for hc, st in b_r.items():
                                if st[0] != st[1] and safe(c.Move(st[0], st[1])):
                                    push(c.Move(st[0], st[1])); moved = True; break
                            if moved: continue
                            for f, st in b_p.items():
                                if st[0] == st[1]: continue
                                dist = st[0] - st[1]
                                # If cap_done and w_rem == b_rem_nonk - 1 and dist == 16, use double push to match!
                                if dist == 16 and (use_double_b or (cap_done and b_rem_nonk - 1 == w_rem)):
                                    m = c.Move(st[0], st[1]); sqs = [st[0]-8, st[1]]
                                else:
                                    m = c.Move(st[0], st[0]-8); sqs = [st[0]-8]
                                if all(bk_ready_for_sq(s) for s in sqs) and safe(m):
                                    push(m); moved = True; break
                            if moved: continue

                        # 6) Black wait move (move extra knight or unreserved rook!)
                        for ek in extra:
                            for nm in b.generate_legal_moves(from_mask=1 << ek):
                                if not b.is_capture(nm) and safe(nm):
                                    push(nm); moved = True; break
                            if moved: break
                        if not moved:
                            for hc, st in b_r.items():
                                for nm in b.generate_legal_moves(from_mask=1 << st[0]):
                                    if not b.is_capture(nm) and safe(nm):
                                        push(nm); moved = True; break
                                if moved: break
                        if not moved: break

                if ok:
                    return moves
    return None

def main():
    t0 = time.time()
    single = vs.load_all_single_removals()
    uniq = {}
    for f in sorted(LATE_DIR.glob('*.vleft')):
        for line in f.read_text().splitlines():
            t, *w = line.split(); t = t.zfill(2); x, y, d, r, u, v = map(int, w)
            b = decode_late(t, x, y, d, r, u, v)
            for m in b.generate_legal_captures():
                a = b.copy(stack=False); a.push(m)
                if a.castling_rights != b.castling_rights: continue
                if is_8_intact(a):
                    fk = ' '.join(a.fen().split()[:4])
                    uniq.setdefault(fk, (t, a))

    solved = 0
    misses = []
    certs = []
    max_hm = 0
    for fk, (tag, target) in sorted(uniq.items()):
        res_rights = target.castling_rights
        got = None
        for init_turn in (c.WHITE, c.BLACK):
            suf = solve_one_356(target, res_rights, init_turn)
            if suf is not None:
                # Verify BOTH starters from chess.Board()!
                g0 = single[(c.B1, False, init_turn)][0] + suf
                g1 = single[(c.B1, True, init_turn)][0] + suf
                b0, hm0 = vs.replay_full(False, g0)
                b1, hm1 = vs.replay_full(True, g1)
                assert b0.board_fen() == target.board_fen() and b0.turn == target.turn and (b0.castling_rights & res_rights) == res_rights
                assert b1.board_fen() == target.board_fen() and b1.turn == target.turn and (b1.castling_rights & res_rights) == res_rights
                max_hm = max(max_hm, hm0, hm1)
                certs.append((fk, tag, g0, g1))
                got = True
                break
        if got: solved += 1
        else: misses.append((fk, tag))
    print(f"Branch III-postD 8-intact boomerangs solved in {time.time()-t0:.2f}s: {solved} / {len(uniq)} (max FIDE hm={max_hm})")
    if misses:
        print(f"Misses ({len(misses)}):", misses[:10])
    else:
        with OUT_CERT.open('w') as f:
            for fk, tag, g0, g1 in certs:
                f.write(f"{fk} | {tag} | {' '.join(g0)} | {' '.join(g1)}\n")
        print(f"WROTE 100% VERIFIED CERTIFICATE: {OUT_CERT} ({len(certs)} pairs = {len(certs)*2} full games!)")

if __name__ == '__main__':
    main()
