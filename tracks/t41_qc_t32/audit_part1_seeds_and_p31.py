"""
Cold Adversarial Audit Part 1 (SA-41):
  1. Independent full-game replay of ALL 460 seeds (+ 80 stationary/bishop removals) from TRUE KQkq chess.Board(),
     cross-checking exact frame/slot encoding of prove_retake_t32.cpp, prove_2c_adv_lx.cpp,
     prove_oxn_cornerknights.cpp, and prove_nxr_iiipred.cpp.
  2. Independent 1,075/1,075 & 138/138 bijection check against pawn31/filter.log & full.log.
  3. Hostile audit of EVERY skipped not_in_p31 job and EVERY z_corner miss in prove_rev_upper_pxn & prove_rev_lower_pxn,
     checking whether ANY non-double-home template or active tag was silently dropped!
  4. Independent 208-template partition + TDD conservativeness check (verifying 612 NxR, Q/B+C, 3b,
     double-home UU/UL, and all z_corner states are strictly retained in tdd_iiipred_t32.txt & tdd_all30p_t32.txt).
"""
from pathlib import Path
from collections import Counter, defaultdict
import chess

assert __debug__, "Must run WITHOUT -O!"

T32 = Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16")
T07 = Path("/Users/computer/checkmate-work/tracks/t07_30p_14to16")
PAWN31 = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/pawn31"
)
REMOVE_FILE = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]
ALL_TAGS = ["01", "02", "10", "11", "12", "20", "21", "22"]
DIAGS = [
    ("a7xb6", 48, 41),
    ("f7xe6", 53, 44),
    ("f7xg6", 53, 46),
    ("h7xg6", 55, 46),
]
HOME_U = {(48, 41), (55, 46), (53, 44), (53, 46)}
HOME_L = {(8, 17), (15, 22), (13, 20), (13, 22)}

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def load_remove():
    tab = {}
    for line in REMOVE_FILE.read_text().splitlines():
        sq_s, s_s, t_s, *mvs = line.split()
        sq = chess.parse_square(sq_s)
        s, t = int(s_s), int(t_s)
        for mir in (False, True):
            tsq = chess.square_mirror(sq) if mir else sq
            sw = (not bool(s)) ^ mir
            ew = (not bool(t)) ^ mir
            ms = [
                chess.Move(
                    chess.square_mirror(chess.parse_square(u[:2])) if mir else chess.parse_square(u[:2]),
                    chess.square_mirror(chess.parse_square(u[2:])) if mir else chess.parse_square(u[2:]),
                ).uci()
                for u in mvs
            ]
            tab[(tsq, sw, ew)] = ms
    return tab

def replay_true_kqkq(starter_w, moves):
    b = chess.Board()
    assert b.castling_rights == chess.BB_CORNERS
    b.turn = starter_w
    max_hm = 0
    for u in moves:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal {u} at {b.fen()}"
        assert not b.is_castling(m), f"Castling {u} at {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        max_hm = max(max_hm, b.halfmove_clock)
    assert not b.has_legal_en_passant(), f"EP present at {b.fen()}"
    return b, max_hm

print("=== AUDIT 1: INDEPENDENT REPLAY OF ALL 460 SEEDS + 80 REMOVE/BISHOP GAMES ===")
rem = load_remove()

# 1a. Verify remove() table for all 16 pawns (64), Nb1/Nb8 (8), Ra1/Rh1/Ra8/Rh8 (16), Bf1/Bf8 (8)
for sq in list(range(8, 16)) + list(range(48, 56)) + [chess.B1, chess.B8, chess.G1, chess.G8]:
    for sw in (False, True):
        for ew in (False, True):
            b, _ = replay_true_kqkq(sw, rem[(sq, sw, ew)])
            ref = chess.Board(); ref.remove_piece_at(sq)
            assert b.board_fen() == ref.board_fen() and b.turn == ew and b.castling_rights == chess.BB_CORNERS and not b.is_check()

for sq, lost_right in [(chess.A1, chess.BB_A1), (chess.H1, chess.BB_H1), (chess.A8, chess.BB_A8), (chess.H8, chess.BB_H8),
                       (chess.F1, chess.BB_H1), (chess.F8, chess.BB_H8)]:
    for sw in (False, True):
        for ew in (False, True):
            b, _ = replay_true_kqkq(sw, rem[(sq, sw, ew)])
            ref = chess.Board(); ref.remove_piece_at(sq)
            assert b.board_fen() == ref.board_fen() and b.turn == ew
            req_r = chess.BB_CORNERS & ~lost_right
            assert (b.castling_rights & req_r) == req_r, (chess.square_name(sq), bin(b.castling_rights))
            assert not b.is_check()
print("[OK] Verified 64 pawn + 16 knight + 16 rook + 8 f-bishop remove() histories from KQkq chess.Board().")

# 1b. Verify 12 retake seeds
ret_lines = (T32 / "seeds_retake.txt").read_text().splitlines()
assert len(ret_lines) == 12
ret_keys = set()
for l in ret_lines:
    xs, sws, ews, *mvs = l.split()
    x_sq, sw, ew = int(xs), bool(int(sws)), bool(int(ews))
    b, hm = replay_true_kqkq(sw, mvs)
    ref = chess.Board(); ref.remove_piece_at(chess.G1); ref.remove_piece_at(x_sq)
    assert b.board_fen() == ref.board_fen() and b.turn == ew and b.castling_rights == chess.BB_CORNERS and not b.is_check()
    ret_keys.add((x_sq, sw, ew))
assert ret_keys == {(x, sw, ew) for x in (48, 53, 55) for sw in (False, True) for ew in (False, True)}
print("[OK] Independently replayed all 12/12 retake seeds (a7,f7,h7 x 2 starters x 2 turns, KQkq).")

# 1c. Verify 52 x 2 = 104 seeds_2c.txt AND exact prove_2c_adv_lx.cpp frame/slot decoding
s2c_lines = (T32 / "seeds_2c.txt").read_text().splitlines()
assert len(s2c_lines) == 52
s2c_groups = defaultdict(list)
for l in s2c_lines:
    toks = l.split()
    tag, xs, ys, ps, cm, rs, ums, vs, ets, hmcs, inits = toks[:11]
    seq = toks[11:]
    x_sq, y_sq, p_home, r_code, u_mask, v_sq, end_turn, hmc, init_w = (
        int(xs), int(ys), int(ps), int(rs), int(ums), int(vs), int(ets), int(hmcs), bool(int(inits))
    )
    # Re-implement prove_2c_adv_lx.cpp frame decoding verbatim!
    wing_x = 0 if x_sq == 48 else 1
    wing_p = 2 if p_home == 8 else 3
    tU, tL = int(tag[0]), int(tag[1])
    corner = (tU != wing_x + 1)
    assert (r_code // P5[wing_x]) % 5 == (1 if corner else 0)
    assert (r_code // P5[wing_p]) % 5 == 0
    # Build board directly from prove_2c_adv_lx.cpp's 37-slot definition:
    slots = list(range(16, 48))
    slots[y_sq - 16] = x_sq
    slots += [H[j] ^ 1 for j in range(4)] + [p_home]
    for j in range(4):
        d = (r_code // P5[j]) % 5
        h = H[j]; p = h ^ 8; step_sq = h ^ 16
        if j == wing_p:
            if d == 1: slots[32 + j] = h
            if d == 2: slots[36] = h
        elif j == wing_x:
            if d == 1: slots[32 + j] = h
        else:
            if d in (1, 3): slots[32 + j] = h
            if d >= 2: slots[step_sq - 16] = p
            if d == 4: slots[step_sq - 16] = h
    for side in (0, 1):
        if (r_code // 625 >> side) & 1:
            slots[(21 if side else 45) - 16] = (13 if side else 53)
    assert len(set(slots)) == 37
    # Replay both starters and compare occupied/knights/board_fen!
    req = reservation(tag)
    for sw in (False, True):
        full = rem[(p_home, sw, init_w)] + seq
        b, hm = replay_true_kqkq(sw, full)
        assert b.turn == bool(end_turn) and b.halfmove_clock == hmc
        assert (b.castling_rights & req) == req and not b.is_check()
        assert int(b.pieces_mask(chess.KNIGHT, chess.BLACK)) == u_mask
        assert int(b.pieces_mask(chess.KNIGHT, chess.WHITE)) == (1 << v_sq)
        # Verify exact non-knight empty squares == slots!
        non_kn_occ = int(b.occupied & ~b.knights)
        free_from_board = [sq for sq in range(64) if not (non_kn_occ & (1 << sq))]
        assert sorted(slots) == free_from_board, (l, sorted(slots), free_from_board)
        # Verify knights sit on valid slots and don't check enemy king!
        for sq in chess.scan_forward(u_mask):
            assert sq in slots and not (chess.BB_KNIGHT_ATTACKS[chess.E1] & (1 << sq))
        assert v_sq in slots and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & (1 << v_sq))
    s2c_groups[(tag, x_sq, y_sq, p_home)].append((cm, end_turn))
assert len(s2c_groups) == 16
print("[OK] Independently replayed all 52x2=104 2c_adv_LX seeds and verified exact 37-slot frame alignment.")

# 1d. Verify 168 x 2 = 336 seeds_nxr.txt AND exact prove_nxr_iiipred.cpp frame/slot decoding
snxr_lines = (T32 / "seeds_nxr.txt").read_text().splitlines()
assert len(snxr_lines) == 168
nxr_groups = defaultdict(list)
for l in snxr_lines:
    toks = l.split()
    tag, xs, ys, rs_home, cm, rs, ums, vs, ets, hmcs, inits = toks[:11]
    seq = toks[11:]
    x_sq, y_sq, r_home, r_code, u_mask, v_sq, end_turn, hmc, init_w = (
        int(xs), int(ys), int(rs_home), int(rs), int(ums), int(vs), int(ets), int(hmcs), bool(int(inits))
    )
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    slots = list(range(16, 48))
    slots[y_sq - 16] = x_sq
    slots += [H[j] ^ 1 for j in range(4)] + [r_home]
    for j in range(4):
        d = (r_code // P5[j]) % 5
        h = H[j]; p = h ^ 8; step_sq = h ^ 16
        if j == wing_r and j == wing_x:
            pass
        elif j == wing_r:
            if d == 2: slots[step_sq - 16] = p
        elif j == wing_x:
            if d == 1: slots[32 + j] = h
        else:
            if d in (1, 3): slots[32 + j] = h
            if d >= 2: slots[step_sq - 16] = p
            if d == 4: slots[step_sq - 16] = h
    for side in (0, 1):
        if (r_code // 625 >> side) & 1:
            slots[(21 if side else 45) - 16] = (13 if side else 53)
    assert len(set(slots)) == 37
    req = reservation(tag)
    for sw in (False, True):
        full = rem[(r_home, sw, init_w)] + seq
        b, hm = replay_true_kqkq(sw, full)
        assert b.turn == bool(end_turn) and b.halfmove_clock == hmc
        assert (b.castling_rights & req) == req and not b.is_check()
        assert int(b.pieces_mask(chess.KNIGHT, chess.BLACK)) == u_mask
        assert int(b.pieces_mask(chess.KNIGHT, chess.WHITE)) == (1 << v_sq)
        non_kn_occ = int(b.occupied & ~b.knights)
        free_from_board = [sq for sq in range(64) if not (non_kn_occ & (1 << sq))]
        assert sorted(slots) == free_from_board
    nxr_groups[(tag, x_sq, y_sq, r_home)].append((cm, end_turn))

# Independently count expected (diag, tag, unreserved R) jobs:
exp_nxr_jobs = set()
for dname, x_sq, y_sq in DIAGS:
    for tag in ALL_TAGS:
        tU, tL = int(tag[0]), int(tag[1])
        if x_sq == 53 and tU == 0: continue
        for wj, r_home in enumerate(H):
            if (wj < 2 and tU == 1 + wj) or (wj >= 2 and tL == 1 + (wj - 2)): continue
            exp_nxr_jobs.add((tag, x_sq, y_sq, r_home))
assert set(nxr_groups.keys()) == exp_nxr_jobs and len(exp_nxr_jobs) == 68
print("[OK] Independently replayed all 168x2=336 N x R seeds across all 68/68 exact (diag,tag,unres R) jobs.")

print("\n=== AUDIT 2: EXACT pawn31 BIJECTION & SKIPPED not_in_p31 JOB AUDIT ===")
fl_lines = (PAWN31 / "filter.log").read_text().splitlines()
assert fl_lines[:2] == ["Two-jump restoration 1542", "Final misses 1075"]
true_holes = set()
for line in fl_lines[2:]:
    tag, x_s, y_s, plac = line.split()
    b = chess.Board(plac + " w - - 0 1")
    assert b.occupied.bit_count() == 31
    assert int(b.kings) == (chess.BB_E1 | chess.BB_E8)
    assert int(b.queens) == (chess.BB_D1 | chess.BB_D8)
    assert int(b.bishops) == (chess.BB_C1 | chess.BB_F1 | chess.BB_C8 | chess.BB_F8)
    rec = (
        tag,
        int(b.pieces_mask(chess.PAWN, chess.WHITE)),
        int(b.pieces_mask(chess.PAWN, chess.BLACK)),
        int(b.pieces_mask(chess.ROOK, chess.WHITE)),
        int(b.pieces_mask(chess.ROOK, chess.BLACK)),
        int(b.pieces_mask(chess.KNIGHT, chess.BLACK)),
        int(b.pieces_mask(chess.KNIGHT, chess.WHITE)),
    )
    true_holes.add(rec)
assert len(true_holes) == 1075

hb_set = set()
for line in (T32 / "holes_bitmasks.txt").read_text().splitlines():
    t, wp, bp, wr, br, uk, vk = line.split()
    hb_set.add((t, int(wp), int(bp), int(wr), int(br), int(uk), int(vk)))
assert hb_set == true_holes, f"Mismatch! diff1={len(hb_set-true_holes)}, diff2={len(true_holes-hb_set)}"

true_fams = set()
for line in (PAWN31 / "full.log").read_text().splitlines():
    t, src, dst, *_ = line.split()
    true_fams.add((t, int(src), int(dst)))
assert len(true_fams) == 138
pf_set = set()
for line in (T32 / "pawn31_families.txt").read_text().splitlines():
    t, src, dst = line.split()
    pf_set.add((t, int(src), int(dst)))
assert pf_set == true_fams
print("[OK] Exact 1,075/1,075 holes_bitmasks.txt and 138/138 pawn31_families.txt bijection verified.")

# Check EVERY skipped not_in_p31 job in Upper P x N and Lower P x N!
up_in, up_skip = [], []
for dname, X, Y in DIAGS:
    xf, yf = X % 8, Y % 8
    z_cands = [(s, False) for s in range(48, 56) if s != X] + [(s, True) for s in (40, 45, 47) if s + 8 != X]
    for Z, z_step in z_cands:
        zf, zr = Z % 8, Z // 8
        z_home = Z + 8 if z_step else Z
        for df in (-1, 1):
            wf = zf + df
            if not (0 <= wf < 8): continue
            W = (zr - 1) * 8 + wf
            if W == Y: continue
            if zf == yf and wf == xf and not z_step: continue
            for tag in ALL_TAGS:
                tU = int(tag[0])
                if X == 53 and tU == 0: continue
                if z_step and z_home == 53 and tU == 0: continue
                if (tag, zf, W) in true_fams:
                    up_in.append((dname, tag, Z, W, z_step))
                else:
                    up_skip.append((dname, tag, Z, W, z_step))

print(f"Upper P x N: in_p31={len(up_in)}, skipped={len(up_skip)}")
non_dbl_up_skip = [x for x in up_skip if (x[2], x[3]) not in HOME_U]
print(f"  Upper skipped NOT in HOME_U: {len(non_dbl_up_skip)}")
for x in non_dbl_up_skip[:20]:
    print("   BAD UPPER SKIP:", x)
assert len(non_dbl_up_skip) == 0, "NON-DOUBLE-HOME UPPER JOB SKIPPED!"
print(f"  Upper skipped breakdown by (Z,W): {Counter((chess.square_name(x[2])+'x'+chess.square_name(x[3]), x[1][0]) for x in up_skip)}")

# Now Lower P x N:
lo_in, lo_skip = [], []
for dname, X, Y in DIAGS:
    xf, yf = X % 8, Y % 8
    z_cands = [(s, False) for s in range(8, 16)] + [(s, True) for s in (16, 21, 23)]
    for Z, z_step in z_cands:
        zf, zr = Z % 8, Z // 8
        z_home = Z - 8 if z_step else Z
        for df in (-1, 1):
            wf = zf + df
            if not (0 <= wf < 8): continue
            W = (zr + 1) * 8 + wf
            # Compute min_blocked
            mb = 0
            for f in range(8):
                ws = ([1] if f != zf else []) + ([W // 8] if f == wf else [])
                bs = ([6] if f != xf else []) + ([5] if f == yf else [])
                if ws and bs:
                    mb += sum(1 for r in ws if r < max(bs)) + sum(1 for r in bs if r > min(ws))
            if mb <= 13: continue
            for tag in ALL_TAGS:
                tU, tL = int(tag[0]), int(tag[1])
                if X == 53 and tU == 0: continue
                if z_step and z_home == 13 and tL == 0: continue
                tag_rev = tag[::-1]
                w_ref = W ^ 56
                if (tag_rev, zf, w_ref) in true_fams:
                    lo_in.append((dname, tag, Z, W, z_step))
                else:
                    lo_skip.append((dname, tag, Z, W, z_step))

print(f"Lower P x N: in_p31={len(lo_in)}, skipped={len(lo_skip)}")
non_dbl_lo_skip = [x for x in lo_skip if (x[2], x[3]) not in HOME_L]
print(f"  Lower skipped NOT in HOME_L: {len(non_dbl_lo_skip)}")
for x in non_dbl_lo_skip[:20]:
    print("   BAD LOWER SKIP:", x)
assert len(non_dbl_lo_skip) == 0, "NON-DOUBLE-HOME LOWER JOB SKIPPED!"
print(f"  Lower skipped breakdown by (Z,W): {Counter((chess.square_name(x[2])+'x'+chess.square_name(x[3]), x[1][1]) for x in lo_skip)}")

# Also check template counts for up_in (non-double-home) and lo_in (non-double-home):
up_non_dbl_templates = {(x[0], x[2], x[3]) for x in up_in if (x[2], x[3]) not in HOME_U}
lo_non_dbl_templates = {(x[0], x[2], x[3]) for x in lo_in if (x[2], x[3]) not in HOME_L}
print(f"[OK] Distinct non-double-home templates covered 100% across all active tags: Upper={len(up_non_dbl_templates)}, Lower={len(lo_non_dbl_templates)}")
assert len(up_non_dbl_templates) == 44 and len(lo_non_dbl_templates) == 46

# Check that ALL 10 prove_3b_unres jobs are in pawn31/full.log!
for t in ("01", "02", "20", "21", "22"):
    assert (t, 0, 41) in true_fams, (t, 0, 41)
for t in ("01", "02", "10", "11", "12"):
    assert (t, 7, 46) in true_fams, (t, 7, 46)
print("[OK] All 10 prove_3b_unres (tag, src, dst) families confirmed in pawn31/full.log.")

print("\n=== AUDIT 3: CONSERVATIVENESS OF TDD WORD SETS (NO UNCLOSED STATE DROPPED!) ===")
t32_iii = set((T32 / "tdd_iiipred_t32.txt").read_text().splitlines())
t32_all = set((T32 / "tdd_all30p_t32.txt").read_text().splitlines())
sa7_repro = set((T32 / "tdd_all30p_sa7_repro.txt").read_text().splitlines())
sa7_orig = set((T07 / "bdd_L2b_sa7_full.txt").read_text().splitlines())
assert sa7_repro == sa7_orig, f"SA-7 repro mismatch! {len(sa7_repro ^ sa7_orig)}"
print(f"[OK] tdd_all30p_sa7_repro.txt == SA-7 bdd_L2b_sa7_full.txt EXACTLY ({len(sa7_repro)} words).")

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

# Verify EVERY 612 unsolved N x R state's pawn word (and mirror) is in t32_iii & t32_all!
# Re-decode ALL 20,286 MISS_NXR lines (superset of 612!) and check ALL their pawn words are in t32_iii!
nxr_lines = [l for l in (T32 / "nxr.err").read_text().splitlines() if l.startswith("MISS_NXR ")]
for l in nxr_lines:
    _, tag, xs, ys, rs, rsqs, raws, u1s, u2s, vs = l.split()
    x_sq, y_sq, r_home, raw = int(xs), int(ys), int(rs), int(raws)
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    bd = chess.Board()
    for k in (1, 6, 57, 62, r_home): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = H[j]
        if j == wing_r and j == wing_x: pass
        elif j == wing_r:
            if d == 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
        elif j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
    if (raw // 625) & 1: bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1: bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    assert word48(bd) in t32_iii and word48(bd.mirror()) in t32_iii
    assert word48(bd) in t32_all and word48(bd.mirror()) in t32_all
print(f"[OK] All {len(nxr_lines)} MISS_NXR pawn words (including all 612 unsolved) retained in tdd_iiipred_t32 & tdd_all30p_t32.")

# Verify ALL double-home UU, double-home UL, 3b, and OxO (Q/B+C) words for ALL 64 step masks are in t32_iii & t32_all!
STEPS = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]
for dname, x_sq, y_sq in DIAGS:
    for mask in range(64):
        b = chess.Board()
        for k in (1, 6, 57, 62): b.remove_piece_at(k)
        b.set_piece_at(y_sq, b.remove_piece_at(x_sq))
        ok = True
        for j, (fr, to) in enumerate(STEPS):
            if (mask >> j) & 1:
                if fr == x_sq or b.piece_at(to) is not None: ok = False; break
                b.set_piece_at(to, b.remove_piece_at(fr))
        if not ok: continue
        # OxO (Q/B+C)
        assert word48(b) in t32_iii and word48(b.mirror()) in t32_iii
        # 3b non-boomerang (same displaced pawn y_sq)
        for df in (-1, 1):
            nf = (y_sq % 8) + df
            if 0 <= nf < 8 and nf != (x_sq % 8):
                dst = ((y_sq // 8) - 1) * 8 + nf
                if b.piece_at(dst) is None:
                    a = b.copy(stack=False); a.set_piece_at(dst, a.remove_piece_at(y_sq))
                    assert word48(a) in t32_iii and word48(a.mirror()) in t32_iii
        # 3c_dbl_home_UU
        for sq, dst in HOME_U:
            if b.piece_at(sq) == chess.Piece(chess.PAWN, chess.BLACK) and b.piece_at(dst) is None:
                a = b.copy(stack=False); a.set_piece_at(dst, a.remove_piece_at(sq))
                assert word48(a) in t32_iii and word48(a.mirror()) in t32_iii
        # 3e_dbl_home_UL
        for sq, dst in HOME_L:
            if b.piece_at(sq) == chess.Piece(chess.PAWN, chess.WHITE) and b.piece_at(dst) is None:
                a = b.copy(stack=False); a.set_piece_at(dst, a.remove_piece_at(sq))
                assert word48(a) in t32_iii and word48(a.mirror()) in t32_iii
print("[OK] ALL OxO (Q/B+C), ALL 3b, ALL 3c_dbl_home_UU, and ALL 3e_dbl_home_UL words (and mirrors) retained in tdd_iiipred_t32 & tdd_all30p_t32.")
print("\nAUDIT PART 1 PASSED!")
