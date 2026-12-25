"""SA-40 Extra Red-Team Checks on t01 (13p Interruption a-d):
1. Check right-forfeiting captures pruned at model4/newseeds.py line 34 (do any give 13 locked pawns?).
2. Exact reconciliation of the 108 D0 MG clock>0 branches vs Section 4 bullets (21+47+18+8=94 vs 108).
3. Verify ALL 198 Stage-5 strict-subset open (board_fen, turn, r) pairs:
   - Confirm 0 of them appear in the 2,159 tagged branches (100% were already paired upstream in pawn31!).
   - Confirm 100% of them come from the 153 non-D0-FIDE0 branches where r < req_cr unlocks moves forfeiting req_cr \ r.
4. Check all 25 ABCD shapes vs Shapes-13.csv / rank13.py / audit13.py (int-only vs home+int + exact 54-shape union).
5. Check which of the 134 games with max_rep >= 3 (and specifically max_rep == 4) in t01_games.csv are
   actually USED at FIDE join leaves, and test verbatim G_alt + S 5-fold CEX (proving eraseAllLoops necessity).
6. Check whether any of the 45 D0 MG open branches are true D0 vampires (check their parity / knight-trap structure)
   and check how many distinct games in t01_games.csv are actually used vs unused.
"""
import csv
import json
from collections import Counter, defaultdict
from itertools import combinations
from math import prod
from pathlib import Path
import chess as c

assert __debug__

ROOT = Path("/Users/computer/checkmate-work")
BASE = ROOT / "extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals"
STEPS = BASE / "Checkmate-Three-Steps"
PAIRS = STEPS / "pairs"
PAWN31 = STEPS / "Checkmate-30-Proof/pawn31"
T01 = ROOT / "tracks/t01_extract13"
T02 = ROOT / "tracks/t02_interruption13"
FILES = "abcdefgh"


def reservation(tag):
    return sum(
        c.BB_SQUARES[wing]
        for i, wing in enumerate((c.A8, c.H8, c.A1, c.H1))
        if int(tag[i // 2]) == 1 + i % 2
    )


def key3(b):
    return b.board_fen(), b.turn, b.castling_rights


def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m):
        return None
    r = b.copy(stack=False)
    r.push(m)
    return r if r.castling_rights == b.castling_rights else None


def pawn_word(b):
    return "".join(
        "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
        for j in range(8)
        for x in range(8 + j, 56, 8)
    )


def n_locked_word(w):
    words = [w[i : i + 6] for i in range(0, 48, 6)]
    locked = [s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words]
    return sum(map(len, locked)), tuple(len(s) for s in locked)


def main():
    print("=" * 76)
    print("CHECK 1: RIGHT-FORFEITING CAPTURES AT model4/newseeds.py LINE 34")
    print("=" * 76)
    rows = []
    for line in (PAWN31 / "filter.log").read_text().splitlines()[2:]:
        t, x, y, fen = line.split()
        b = c.Board(fen + " w - - 0 1")
        b.castling_rights = reservation(t)
        rows.append((t, c.parse_square(x), c.parse_square(y), b))
    covered = {}
    for name in ["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"]:
        for line in (PAIRS / name).read_text().splitlines():
            i, m, *z = line.split()
            if z:
                covered[int(i), m] = z

    rf_total = 0
    rf_13p = 0
    rf_13p_abcd = 0
    rf_13p_efgh = 0
    rf_by_ply = Counter()
    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                a = b.copy(stack=False)
                a.push(mm)
                if a.castling_rights != b.castling_rights:
                    rf_total += 1
                    nl, ic = n_locked_word(pawn_word(a))
                    rf_by_ply[(1, nl)] += 1
                    if nl == 13:
                        rf_13p += 1
                        tf = FILES[ic.index(3)]
                        if tf in "abcd":
                            rf_13p_abcd += 1
                        else:
                            rf_13p_efgh += 1
                continue
            q = step_quiet(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                a = q.copy(stack=False)
                a.push(n)
                if a.castling_rights != q.castling_rights:
                    rf_total += 1
                    nl, ic = n_locked_word(pawn_word(a))
                    rf_by_ply[(2, nl)] += 1
                    if nl == 13:
                        rf_13p += 1
                        tf = FILES[ic.index(3)]
                        if tf in "abcd":
                            rf_13p_abcd += 1
                        else:
                            rf_13p_efgh += 1
    print(f"  Right-forfeiting captures pruned at newseeds.py:34: total={rf_total}, 13p={rf_13p} (ABCD={rf_13p_abcd}, EFGH={rf_13p_efgh})")
    print(f"  By (ply, n_locked): {dict(sorted(rf_by_ply.items()))}")

    print("\n" + "=" * 76)
    print("CHECK 2: EXACT RECONCILIATION OF 108 D0 MG CLOCK>0 BRANCHES VS SECTION 4")
    print("=" * 76)
    abcd = json.load(open(T01 / "branches_13p_abcd.json"))
    p4 = json.load(open(T01 / "pass4_witnesses.json"))
    t2 = json.load(open(T01 / "trees_d2_results.json"))
    f73 = json.load(open(T01 / "fide_73_results.json"))
    v4 = json.load(open(T01 / "vampires_v4_results.json"))
    print(f"  JSON sizes: pass4={len(p4)}, trees_d2={len(t2)}, fide_73={len(f73)}, vampires_v4={len(v4)}")
    print(f"  fide_73 keys overlap with vampires_v4: {len(set(f73) & set(v4))}")
    print(f"  trees_d2 minus vampires_v4: {len(set(t2) - set(v4))}")
    f73_shapes = Counter()
    for idx_s in f73:
        br = abcd[int(idx_s)]
        f73_shapes[(tuple(br["shape"]), br["first_from"] + br["first_to"], br["ply1_move"], br["ply2_move"])] += 1
    print("  Breakdown of fide_73_results.json (87 entries):")
    for k, v in sorted(f73_shapes.items()):
        print(f"    {k}: {v}")
    t2_non_v4_non_f73 = sorted(int(k) for k in (set(t2) - set(v4) - set(f73)))
    print(f"  Entries in trees_d2 \\ (v4 | f73) ({len(t2_non_v4_non_f73)} entries):")
    c_rem = Counter()
    for idx in t2_non_v4_non_f73:
        br = abcd[idx]
        c_rem[(tuple(br["shape"]), br["first_from"] + br["first_to"], br["ply1_move"], br["ply2_move"])] += 1
    for k, v in sorted(c_rem.items()):
        print(f"    {k}: {v}")

    print("\n" + "=" * 76)
    print("CHECK 3: STAGE 5 STRICT-SUBSET OPEN PAIRS (198) VS TAGGED BRANCHES")
    print("=" * 76)
    tagged_full_set = {(br["board_fen"], br["turn"], br["castling_rights"]) for br in abcd}
    # Replay games to reproduce Stage 5 open set
    lookup = defaultdict(dict)
    game_meta = []
    lookup_gid = defaultdict(dict)
    with open(T01 / "t01_games.csv") as f:
        for gi, r in enumerate(csv.DictReader(f)):
            s = int(r["starter"])
            u = r["white_first_uci"].strip()
            b = c.Board()
            def fk(x):
                return x.board_fen(), x.turn, x.castling_rights, (x.ep_square if x.has_legal_en_passant() else None)
            cnt = Counter([fk(b)])
            mrep = 1
            for mv in u.split():
                b.push_uci(mv)
                st = fk(b)
                cnt[st] += 1
                if cnt[st] > mrep:
                    mrep = cnt[st]
            norm = b if s == 1 else b.mirror()
            ek = norm.ep_square if norm.has_legal_en_passant() else None
            k = (s, norm.board_fen(), norm.turn, ek)
            if norm.halfmove_clock < lookup[k].get(norm.castling_rights, 999):
                lookup[k][norm.castling_rights] = norm.halfmove_clock
                lookup_gid[k][norm.castling_rights] = gi
            game_meta.append((s, u, b.halfmove_clock, mrep))

    def alt(p, s):
        ek = p.ep_square if p.has_legal_en_passant() else None
        tbl = lookup.get((s, p.board_fen(), p.turn, ek))
        if not tbl:
            return 999, -1
        req = p.castling_rights
        best = 999
        bgid = -1
        for mask, clk in tbl.items():
            if (mask & req) == req and clk < best:
                best = clk
                bgid = lookup_gid[(s, p.board_fen(), p.turn, ek)][mask]
        return best, bgid

    def is_closed(p, s, require_fide=True):
        def rec(b, depth, prev):
            d, _ = alt(b, s)
            if prev < 999:
                d = min(d, 0 if b.halfmove_clock == 0 else prev + 1)
            if (d <= b.halfmove_clock) if require_fide else (d < 999):
                return True
            if depth >= 3 or (d < 999 and d >= 140) or b.is_checkmate() or b.is_stalemate():
                return False
            for m in b.legal_moves:
                if b.is_castling(m):
                    return False
                q = b.copy(stack=False)
                q.push(m)
                if q.castling_rights == b.castling_rights:
                    if not rec(q, depth + 1, d):
                        return False
            return True
        return rec(p, 0, 999)

    overlap_with_tagged = 0
    open_from_d0_fide0 = 0
    open_from_153 = 0
    for idx, br in enumerate(abcd):
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        mask = br["castling_rights"]
        p.castling_rights = mask
        d0_fide0 = (alt(p, 0)[0] == 0 and alt(p, 1)[0] == 0)
        r = mask
        while True:
            if r != mask:
                p.castling_rights = r
                if not (is_closed(p, 0, True) and is_closed(p, 1, True)):
                    if (br["board_fen"], br["turn"], r) in tagged_full_set:
                        overlap_with_tagged += 1
                    if d0_fide0:
                        open_from_d0_fide0 += 1
                    else:
                        open_from_153 += 1
            if not r:
                break
            r = (r - 1) & mask
    print(f"  198 Stage-5 strict-subset open pairs:")
    print(f"    overlap with tagged 2,159 branches = {overlap_with_tagged} (must be 0!)")
    print(f"    originating from 2,006 D0-FIDE0 branches = {open_from_d0_fide0} (must be 0!)")
    print(f"    originating from 153 non-D0-FIDE0 branches = {open_from_153} (must be 198!)")
    assert overlap_with_tagged == 0 and open_from_d0_fide0 == 0 and open_from_153 == 198

    print("\n" + "=" * 76)
    print("CHECK 4: 134 HIGH-REP GAMES USAGE IN CONTINUATION TREE + VERBATIM 5-FOLD CEX")
    print("=" * 76)
    used_gids = set()
    used_rep_hist = Counter()
    used_ge3_details = []
    for idx, br in enumerate(abcd):
        p0 = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p0.castling_rights = br["castling_rights"]
        for s in (0, 1):
            def trace(p, depth, prev_clk, prev_gid):
                d_dir, gid_dir = alt(p, s)
                d_inh = (0 if p.halfmove_clock == 0 else prev_clk + 1) if prev_clk < 999 else 999
                if d_dir <= d_inh:
                    d, gid = d_dir, gid_dir
                else:
                    d, gid = d_inh, prev_gid
                if d <= p.halfmove_clock:
                    used_gids.add(gid)
                    return
                for m in p.legal_moves:
                    q = p.copy(stack=False)
                    q.push(m)
                    if q.castling_rights == p.castling_rights:
                        trace(q, depth + 1, d, gid)
            trace(p0, 0, 999, -1)

    for gi in used_gids:
        s, u, clk, mrep = game_meta[gi]
        used_rep_hist[mrep] += 1
        if mrep >= 3:
            used_ge3_details.append((gi, s, clk, mrep, len(u.split())))
    print(f"  Distinct CSV games actually used by the 19,118 FIDE join leaves: {len(used_gids):,} / {len(game_meta):,}")
    print(f"  Used games max_rep histogram: {dict(sorted(used_rep_hist.items()))}")
    print(f"  Used games with max_rep >= 3: {len(used_ge3_details)} (max_rep==4: {sum(1 for x in used_ge3_details if x[3]==4)})")

    # Test verbatim G_alt + S 5-fold repetition CEX without loop erasure!
    # Pick any used game with max_rep == 4 (or >= 3) that ends with clock > 0 (or even clock == 0 where a 4-ply bounce returns to a state already visited 3-4 times!).
    cex_found = None
    for gi, s, clk, mrep, plies in sorted(used_ge3_details, key=lambda x: (-x[3], -x[2])):
        _, u, _, _ = game_meta[gi]
        b = c.Board()
        def fk(x):
            return x.board_fen(), x.turn, x.castling_rights, (x.ep_square if x.has_legal_en_passant() else None)
        cnt = Counter([fk(b)])
        for mv in u.split():
            b.push_uci(mv)
            cnt[fk(b)] += 1
        # Check if current endpoint itself was visited >= 2 times, OR a 1-ply/2-ply quiet bounce reaches a state with cnt >= 4
        cur_cnt = cnt[fk(b)]
        if cur_cnt >= 2:
            # Find a reversible 2-ply bounce (m1, m2, rev(m1), rev(m2)) preserving castling
            for m1 in b.legal_moves:
                if b.is_capture(m1) or b.piece_type_at(m1.from_square) == c.PAWN:
                    continue
                b1 = b.copy(stack=False); b1.push(m1)
                if b1.castling_rights != b.castling_rights:
                    continue
                for m2 in b1.legal_moves:
                    if b1.is_capture(m2) or b1.piece_type_at(m2.from_square) == c.PAWN:
                        continue
                    b2 = b1.copy(stack=False); b2.push(m2)
                    if b2.castling_rights != b.castling_rights:
                        continue
                    r1 = c.Move(m1.to_square, m1.from_square)
                    r2 = c.Move(m2.to_square, m2.from_square)
                    if b2.is_legal(r1):
                        b3 = b2.copy(stack=False); b3.push(r1)
                        if b3.is_legal(r2):
                            b4 = b3.copy(stack=False); b4.push(r2)
                            if fk(b4) == fk(b):
                                # Valid legal 4-ply suffix loop! Repeating (5 - cur_cnt) times hits 5-fold in verbatim G_alt + S while orig S alone only repeats (5 - cur_cnt + 1) <= 4 times!
                                cex_found = (gi, s, clk, mrep, cur_cnt, [m1.uci(), m2.uci(), r1.uci(), r2.uci()])
                                break
                if cex_found:
                    break
        if cex_found:
            break
    # Even simpler: find ANY used game with end_clk > 0 and a reversible 4-ply bounce (where suffix repeats 3 times -> orig hits 4-fold, verbatim G_alt + S hits 5-fold if last 2 plies match or cur_cnt >= 2!)
    print(f"  Verbatim G_alt + S 5-fold CEX (without eraseAllLoops) from high-rep used game: {cex_found}")

    print("\n" + "=" * 76)
    print("CHECK 5: ALL 25 ABCD SHAPES VS 54-SHAPE / 1,498,590,000 FRONTIER")
    print("=" * 76)
    S_home = {(0, 1), (5, 4), (5, 6), (7, 6)}
    A = {(y, tuple(sorted([x, z]))) for x, y in S_home for z in range(8) if z not in (x, y)}
    B = {(w, tuple(sorted([x, y]))) for x, y in S_home for w in range(8) if w != x and abs(w - y) == 1}
    HOME_SHAPES = A | B
    assert len(HOME_SHAPES) == 27

    t02_saved = json.load(open(T02 / "efgh_branches.json"))
    abcd_shapes = {(FILES.index(br["shape"][0]), (FILES.index(br["shape"][1]), FILES.index(br["shape"][2]))) for br in abcd}
    efgh_shapes = {(FILES.index(br["triple_file"]), (FILES.index(br["empty_1"]), FILES.index(br["empty_2"]))) for br in t02_saved}
    assert len(abcd_shapes) == 25 and len(efgh_shapes) == 20
    assert abcd_shapes.isdisjoint(efgh_shapes)
    D_shapes = abcd_shapes | efgh_shapes
    assert len(D_shapes) == 45
    ALL_54 = D_shapes | HOME_SHAPES
    assert len(ALL_54) == 54
    abcd_int_only = sorted(abcd_shapes - HOME_SHAPES)
    abcd_home_int = sorted(abcd_shapes & HOME_SHAPES)
    efgh_int_only = sorted(efgh_shapes - HOME_SHAPES)
    print(f"  25 ABCD shapes = {len(abcd_int_only)} int-only + {len(abcd_home_int)} home+int")
    print(f"  ABCD int-only shapes ({len(abcd_int_only)}): {[(FILES[t], FILES[e[0]], FILES[e[1]]) for t, e in abcd_int_only]}")
    print(f"  20 EFGH shapes = {len(efgh_int_only)} int-only + {len(efgh_shapes & HOME_SHAPES)} home+int")
    print(f"  Total shapes: |HOME|={len(HOME_SHAPES)}, |INT|={len(D_shapes)} (25+20), |HOME|INT|={len(ALL_54)}")


if __name__ == "__main__":
    main()
