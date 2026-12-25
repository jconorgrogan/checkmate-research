#!/usr/bin/env python3
"""Exact clean-room audit & clock-repair of Four-Diagonals/wave4/late/closing.py (all 1,384 Lower-push replies).
Generates temporary pre.bin per tag in tmp_base/global/base/<tag>/pre.bin via rights_bin,
replays EVERY original closing.py witness and checks exact halfmove_clock after D + tail,
and tests Code-3-before-Code-2 + minimal-clock repairs, then deletes each pre.bin immediately!
"""
import os, sys, subprocess, shutil
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

WORK = Path("/Users/computer/checkmate-work/tracks/t51_fide30_close")
BASEFD = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals")
TMP_BASE = WORK / "tmp_closing_base"
RIGHTS_BIN = WORK / "rights_bin"

sys.path.insert(0, str(BASEFD / "sol44"))
import discover
discover.BASE = TMP_BASE  # redirect pre.bin lookup to our temp dir!

sys.path.insert(0, str(BASEFD / "wave4/late"))
sys.argv = ["closing.py", "01"]
os.chdir(BASEFD / "wave4/late")
import runner

def verify_tail(t, b, d, tail, p):
    """Exact closing.py check_seq, returning (ok, end_clock, D, orig, pre_dist) if valid."""
    s = 8 + d % 8
    origs = [s, (s + d) // 2] if abs(s - d) == 16 and (s % 8 in (0, 7) or (s % 8 == 5 and t[1] != '0')) else [s]
    best = None
    for orig in origs:
        if b.piece_at(orig): continue
        g = runner.stage(b, d, orig); g.turn = True; D = c.Move(orig, d)
        pre_d = discover.distance(g)
        if pre_d == 255: continue
        q = g.copy(stack=False)
        q.halfmove_clock = 0
        if not q.is_legal(D): continue
        q.push(D)
        assert q.halfmove_clock == 0  # D is a pawn push!
        if (t[::-1], q.mirror().board_fen()) in discover.forced: continue
        ok = True
        for w in tail:
            if not q.is_legal(w): ok = False; break
            q.push(w)
        if ok and runner.key(q) == runner.key(p) and not q.has_legal_en_passant():
            cand = (q.halfmove_clock, pre_d, orig, D)
            if best is None or cand < best:
                best = cand
    return best

def eval_orig_closing(t, x, y, d, b, m):
    p = runner.step(b, m)
    assert p is not None
    # Code 1
    if m.from_square == y and b.piece_at(x - 8) == c.Piece(2, True):
        h = x + 8; z = y - 8
        for prev in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~p.occupied & ~(1 << y)):
            q = runner.stage(p, x - 8, prev); q = runner.stage(q, h, y)
            q = runner.stage(q, z, x - 8); q.set_piece_at(z, c.Piece(2, True))
            res = verify_tail(t, q, d, [c.Move(x - 8, z), c.Move(prev, x - 8), c.Move(y, h)], p)
            if res is not None: return (1, res[0], res[1])
    # Code 2
    if p.piece_at(x) == c.Piece(2, False):
        for w in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~p.occupied):
            for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[w] & ~p.occupied):
                a = runner.stage(p, x, z)
                if m.from_square == y: continue
                q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                for f in a.generate_legal_moves():
                    if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                    res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, w), runner.rev(f), c.Move(w, x)], p)
                    if res is not None: return (2, res[0], res[1])
    # Code 3
    if b.piece_at(x) == c.Piece(2, False):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
            a = runner.stage(b, x, z)
            q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
            for f in a.generate_legal_moves():
                if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, x), runner.rev(f), m], p)
                if res is not None: return (3, res[0], res[1])
    # Code 4
    if m.from_square == y and b.piece_at(x - 8) == c.Piece(2, False):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~b.occupied):
            a = runner.stage(b, x - 8, z); q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
            for f in a.generate_legal_moves():
                if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, x - 8), runner.rev(f), m], p)
                if res is not None: return (4, res[0], res[1])
    return (0, -1, -1)

def eval_repaired_closing(t, x, y, d, b, m):
    """Try zero-clock/minimal-clock branches FIRST:
       - Code 1 (ends on pawn move y->h => clock=0!)
       - Code 4 (ends on pawn move m => clock=0!)
       - Code 3 BEFORE Code 2! (ends on m => clock=0 if m is pawn, else 4; wait: can we get clock<=2 for non-pawn m too? Check!)
       - Code 2B (for non-pawn m moving Black knight TO x, or pawn m): try direct 1-hop `z->x` if possible, else Code 2 (`clock=4`)!
    """
    p = runner.step(b, m)
    c_orig = 0 if b.piece_type_at(m.from_square) == c.PAWN else 1
    # 1. Code 1 (m is pawn y->h => clock=0!)
    if m.from_square == y and b.piece_at(x - 8) == c.Piece(2, True):
        h = x + 8; z = y - 8
        for prev in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~p.occupied & ~(1 << y)):
            q = runner.stage(p, x - 8, prev); q = runner.stage(q, h, y)
            q = runner.stage(q, z, x - 8); q.set_piece_at(z, c.Piece(2, True))
            res = verify_tail(t, q, d, [c.Move(x - 8, z), c.Move(prev, x - 8), c.Move(y, h)], p)
            if res is not None: return ('R1', res[0], res[1])
    # 2. Code 4 (m is pawn y->h => clock=0!)
    if m.from_square == y and b.piece_at(x - 8) == c.Piece(2, False):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x - 8] & ~b.occupied):
            a = runner.stage(b, x - 8, z); q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
            for f in a.generate_legal_moves():
                if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, x - 8), runner.rev(f), m], p)
                if res is not None: return ('R4', res[0], res[1])
    # 3. Code 3 BEFORE Code 2!! (ends on m => clock == 0 whenever m is a pawn move!)
    if b.piece_at(x) == c.Piece(2, False):
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~b.occupied):
            a = runner.stage(b, x, z)
            q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
            for f in a.generate_legal_moves():
                if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, x), runner.rev(f), m], p)
                if res is not None: return ('R3', res[0], res[1])
    # 3b. NEW! For non-pawn m (c_orig == 1) when b.piece_at(x) == Black Knight or p.piece_at(x) == Black Knight:
    # Can we do a 2-ply post-capture tail `[D, x->y (cap), W_undo, B_step]` (`clock = 2` instead of `4`!)?
    # Specifically, if `m` moved a Black knight `m.from_square -> x` (so `p.piece_at(x) == bN` and `b.piece_at(x) is None`),
    # look at `[D, x->y (cap)]`: before `x->y`, Black has NO knight on `x`, wait `x->y` IS the pawn capture `x->y`!
    # Wait: after `x->y`, it's White's turn, then Black's turn: so 2 plies after capture is `[W_move, B_move]`!
    # If White plays a reversible wait `f`? No, White can't undo `f` in 1 move!
    # UNLESS White starts 1 ply away (`a` has a White knight or unreserved rook 1 step from its home square!)
    # and plays `W_back` (`1` ply), then Black plays `m` (`m.from_square -> x`, `1` ply) => **CLOCK == 2!!**
    if p.piece_at(x) == c.Piece(2, False) and m.from_square != y and b.piece_at(x) is None:
        # m moved a Black knight `m.from_square -> x`!
        # Start from `b` (with `y->x` pawn restored and White knight on `y`), step ONE White piece (knight or unreserved rook) to a neighbor `u`,
        # then `[D, x->y (cap!), u->orig, m]` => **CLOCK == 2 (excess = 1 instead of 3!!)**
        q0 = runner.stage(b, y, x); q0.set_piece_at(y, c.Piece(2, True))
        # Try stepping a White knight (from `k` to `u`) or unreserved White rook (from `r` to `r^1`) in `q0`!
        # Wait: `q0` has `y` occupied by a White knight (the victim), so don't move `y`!
        for k in q0.pieces(c.KNIGHT, True):
            if k == y: continue
            for u in c.scan_forward(c.BB_KNIGHT_ATTACKS[k] & ~q0.occupied):
                q = runner.stage(q0, k, u)
                res = verify_tail(t, q, d, [c.Move(x, y), c.Move(u, k), m], p)
                if res is not None: return ('R2_clk2', res[0], res[1])
        for rk in q0.pieces(c.ROOK, True):
            if q0.castling_rights & (1 << rk): continue
            u = rk ^ 1
            if not q0.piece_at(u):
                q = runner.stage(q0, rk, u)
                res = verify_tail(t, q, d, [c.Move(x, y), c.Move(u, rk), m], p)
                if res is not None: return ('R2_clk2', res[0], res[1])
    # Also try `R3_clk2` for non-pawn `m` when `b.piece_at(x) == bN` (Wait: `b` has `bN` on `x`, so `x` can't hold the pawn `x->y` AND `bN` at the same time — `bN` MUST step back to `x` AND `m` must happen, so 2 Black moves after capture -> `clock=4`, UNLESS `m` happens BEFORE `D` -> `[D, x->y, W_back, z->x]` => **CLOCK == 2!!**):
    if p.piece_at(x) == c.Piece(2, False) and m.from_square != y and c_orig == 1:
        # Wait: `m` already happened in `p`! Move `bN` at `x` to neighbor `z` (1 hop!), AND move one White knight/rook 1 step to `u`!
        # Then `[D, x->y (cap!), u->k, z->x]` => **CLOCK == 2!!**
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~p.occupied):
            a = runner.stage(p, x, z)
            q0 = runner.stage(a, y, x); q0.set_piece_at(y, c.Piece(2, True))
            for k in q0.pieces(c.KNIGHT, True):
                if k == y: continue
                for u in c.scan_forward(c.BB_KNIGHT_ATTACKS[k] & ~q0.occupied):
                    q = runner.stage(q0, k, u)
                    res = verify_tail(t, q, d, [c.Move(x, y), c.Move(u, k), c.Move(z, x)], p)
                    if res is not None: return ('R3_clk2', res[0], res[1])
            for rk in q0.pieces(c.ROOK, True):
                if q0.castling_rights & (1 << rk): continue
                u = rk ^ 1
                if not q0.piece_at(u):
                    q = runner.stage(q0, rk, u)
                    res = verify_tail(t, q, d, [c.Move(x, y), c.Move(u, rk), c.Move(z, x)], p)
                    if res is not None: return ('R3_clk2', res[0], res[1])
    # Fallback: original Code 2 (`clock == 4`)
    if p.piece_at(x) == c.Piece(2, False):
        for w in c.scan_forward(c.BB_KNIGHT_ATTACKS[x] & ~p.occupied):
            for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[w] & ~p.occupied):
                a = runner.stage(p, x, z)
                if m.from_square == y: continue
                q = runner.stage(a, y, x); q.set_piece_at(y, c.Piece(2, True)); a.turn = True
                for f in a.generate_legal_moves():
                    if a.is_capture(f) or a.piece_type_at(f.from_square) == 1: continue
                    res = verify_tail(t, q, d, [c.Move(x, y), f, c.Move(z, w), runner.rev(f), c.Move(w, x)], p)
                    if res is not None: return ('R2_fb', res[0], res[1])
    return ('FAIL', -1, -1)

orig_stats = Counter()
rep_stats = Counter()
max_pre_orig = 0
max_pre_rep = 0

try:
    for tag in ("01", "02", "10", "11", "12", "20", "21", "22"):
        tag_dir = TMP_BASE / "global/base" / tag
        tag_dir.mkdir(parents=True, exist_ok=True)
        pre_path = tag_dir / "pre.bin"
        subprocess.run([str(RIGHTS_BIN), "0", tag], cwd=str(tag_dir), check=True, stdout=subprocess.DEVNULL)
        discover.table.cache_clear()
        rows = []
        for l in open(BASEFD / f"wave4/late/{tag}.vleft"):
            t, *w = l.split()
            rows.append((t.zfill(2), *map(int, w[:3]), runner.decode(t.zfill(2), *map(int, w))))
        tag_orig = Counter(); tag_rep = Counter()
        for l in open(BASEFD / f"wave4/late/{tag}.alt"):
            j, m_s, *_ = l.split(); i = int(j); mv = c.Move.from_uci(m_s)
            t, x, y, d, b = rows[i]
            if d >= 32: continue
            c_orig = 0 if b.piece_type_at(mv.from_square) == c.PAWN else 1
            oc, oclk, opre = eval_orig_closing(t, x, y, d, b, mv)
            assert oc != 0, f"orig failed on {tag} {i} {m_s}"
            orig_stats[(oc, c_orig, oclk)] += 1; tag_orig[(c_orig, oclk)] += 1
            max_pre_orig = max(max_pre_orig, opre)

            rc, rclk, rpre = eval_repaired_closing(t, x, y, d, b, mv)
            assert rc != 'FAIL', f"repaired failed on {tag} {i} {m_s}"
            rep_stats[(rc, c_orig, rclk)] += 1; tag_rep[(c_orig, rclk)] += 1
            max_pre_rep = max(max_pre_rep, rpre)
        discover.table.cache_clear()
        pre_path.unlink()
        print(f"tag={tag}: orig={dict(sorted(tag_orig.items()))} -> rep={dict(sorted(tag_rep.items()))}", flush=True)
finally:
    if TMP_BASE.exists():
        shutil.rmtree(TMP_BASE)

print("\n=== SUMMARY (ALL 1,384 LOWER-PUSH REPLIES IN wave4/late/closing.py) ===")
print(f"Total audited: {sum(orig_stats.values())} (expected 1384)")
print(f"ORIGINAL closing.py (code, c_orig, actual_clk) [max_pre={max_pre_orig}]:")
for k, v in sorted(orig_stats.items()): print(f"  {k}: {v}")
print(f"REPAIRED closing.py (code, c_orig, actual_clk) [max_pre={max_pre_rep}]:")
for k, v in sorted(rep_stats.items()): print(f"  {k}: {v}")
orig_zero_ex = sum(v for (code, co, cl), v in orig_stats.items() if cl <= co)
rep_zero_ex = sum(v for (code, co, cl), v in rep_stats.items() if cl <= co)
rep_max_clk = max(cl for (code, co, cl) in rep_stats)
print(f"Zero-excess (clk <= c_orig): ORIG {orig_zero_ex}/1384 -> REPAIRED {rep_zero_ex}/1384 (max_clk={rep_max_clk})")
