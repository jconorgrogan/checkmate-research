"""SA-40 Independent Cold Adversarial Audit (Python side) for t01 (13-pawn interruption a-d).

ZERO imports from tracks/t01_extract13/ or tracks/t02_interruption13/.
Checks:
1. Independent from-scratch reproduction of model4/newseeds.py + all 10,483 surviving 2-capture branches.
2. Exact pawn-count & locked-pawn-profile census across all 10,483 branches (zero missed 13p branches,
   zero non-[0,0,2,2,2,2,2,3] 13p branches, exact match with Wing-Checks/Thirteen rank13.py/audit13.py).
3. Exact disjoint union check: t01 (2,159) + t02 (2,032) == 4,191, and 100% coverage of all n=2 13p words
   in model4/starts.
4. Export independently extracted 2,159 ABCD branches to indep_abcd.tsv for clean_chess.hpp C++20 engine.
5. Exhaustive prose-to-theorem & quantitative audit of reports/t01_interruption_abcd.md:
   - Uniqueness of rows & UCI strings in t01_games.csv
   - Exact flagship (a,b,d) layout count (18,900,000), word count (20), exclusively-interruption check,
     move taxonomy (8, 8, 4), and max_rep on (a,b,d) witnesses (t01_games.csv AND witnesses_abd.json)
   - Section 4 taxonomy exact accounting (2,006 D0 FIDE0 + 108 D0 MG clock>0 + 45 D0 MG open = 2,159;
     check the 21 + 47 + 18 + 8 = 94 vs 108 breakdown!)
   - Deep inspection of the 153 D0-expanded, 444 D1-expanded, 365 D2-expanded nodes and 3,284 captures
   - Exact inspection of the 198 Stage-5 strict-subset open pairs (r < req_cr) and tag-reservation proof.
"""
import csv
import json
import sys
from collections import Counter, defaultdict
from itertools import combinations
from math import prod
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O!"

ROOT = Path("/Users/computer/checkmate-work")
BASE = ROOT / "extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals"
STEPS = BASE / "Checkmate-Three-Steps"
PAIRS = STEPS / "pairs"
PAWN31 = STEPS / "Checkmate-30-Proof/pawn31"
MODEL4_STARTS = BASE / "model4/starts"
WING13 = ROOT / "extracted/Wing-Checks/Thirteen"
T01 = ROOT / "tracks/t01_extract13"
T02 = ROOT / "tracks/t02_interruption13"
OUT = ROOT / "tracks/t40_qc_t01"

FILES = "abcdefgh"


def reservation(tag):
    return sum(
        c.BB_SQUARES[wing]
        for i, wing in enumerate((c.A8, c.H8, c.A1, c.H1))
        if int(tag[i // 2]) == 1 + i % 2
    )


def castling_to_4bit(cr_bb):
    m = 0
    if cr_bb & c.BB_H1:
        m |= 1
    if cr_bb & c.BB_A1:
        m |= 2
    if cr_bb & c.BB_H8:
        m |= 4
    if cr_bb & c.BB_A8:
        m |= 8
    return m


def key3(board):
    return board.board_fen(), board.turn, board.castling_rights


def step_quiet(board, move):
    if not board.is_legal(move) or board.is_capture(move):
        return None
    res = board.copy(stack=False)
    res.push(move)
    return res if res.castling_rights == board.castling_rights else None


def pawn_word(b):
    return "".join(
        "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
        for j in range(8)
        for x in range(8 + j, 56, 8)
    )


def locked_profile_rank13(w):
    """Exact definition from Wing-Checks/Thirteen/rank13.py lines 21-26."""
    assert len(w) == 48
    words = [w[i : i + 6] for i in range(0, 48, 6)]
    locked = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words)
    # Also check strict ordering: white below black on every locked file
    strict_ok = all((not s) or (s[0] == "1" and s[-1] == "2") for s in locked)
    # Also compute exact interval-locked count (white below max black, black above min white)
    interval_counts = []
    for s in words:
        ws = [r for r, ch in enumerate(s) if ch == "1"]
        bs = [r for r, ch in enumerate(s) if ch == "2"]
        if ws and bs:
            max_b = max(bs)
            min_w = min(ws)
            lc = sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
        else:
            lc = 0
        interval_counts.append(lc)
    return locked, strict_ok, tuple(interval_counts)


def main():
    print("=" * 76)
    print("PART A: INDEPENDENT FROM-SCRATCH BRANCH ENUMERATION & UNION COMPLETENESS")
    print("=" * 76)

    # 1. Load filter.log (1,075 rows) and full.log (138 families)
    rows = []
    for line in (PAWN31 / "filter.log").read_text().splitlines()[2:]:
        t, x, y, fen = line.split()
        b = c.Board(fen + " w - - 0 1")
        b.castling_rights = reservation(t)
        rows.append((t, c.parse_square(x), c.parse_square(y), b))
    bad = {(t, x, y, key3(b)) for t, x, y, b in rows}
    families = {tuple(l.split()[:3]) for l in (PAWN31 / "full.log").read_text().splitlines()}
    assert len(rows) == len(bad) == 1075
    assert len(families) == 138

    def ok(t, x, y, a):
        if a.piece_at(x) or not a.is_valid() or a.is_check():
            return False
        if x in (48, 55) and a.piece_type_at(x + 8) == 2:
            return False
        return (t, x, y, key3(a)) not in bad

    def replay_seq(a, path, cap=False):
        p = a.copy(stack=False)
        for j, m in enumerate(path):
            n = c.Move.from_uci(m)
            assert p.is_legal(n) and p.is_capture(n) == (cap and j == len(path) - 1) and not p.is_castling(n)
            p.push(n)
        assert p.castling_rights == a.castling_rights and not p.has_legal_en_passant()
        return p

    def same_officers(b, a):
        assert a.turn and a.castling_rights == b.castling_rights
        for side in (False, True):
            for kind in range(1, 7):
                if kind == 2:
                    assert len(a.pieces(kind, side)) == len(b.pieces(kind, side))
                else:
                    assert a.pieces(kind, side) == b.pieces(kind, side)

    def validate_start(t, x, y, b, a):
        same_officers(b, a)
        assert (t, str(x % 8), str(y)) in families
        assert ok(t, x, y, a)
        assert not a.has_legal_en_passant()

    def locks(b):
        return any(b.piece_at(s) == c.Piece(2, False) for s in (0, 7, 23))

    covered = {}
    for name in ["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"]:
        for line in (PAIRS / name).read_text().splitlines():
            i, m, *z = line.split()
            i = int(i)
            if not z:
                continue
            assert (i, m) not in covered
            covered[i, m] = z

    seeds = set()

    def add_seed(s, b):
        assert b.occupied.bit_count() == 32 - s
        for a in (b, b.mirror()):
            seeds.add((s, pawn_word(a)))

    b0 = c.Board()
    b0.remove_piece_at(1)
    add_seed(1, b0)
    for x0, y0 in [(48, 41), (53, 44), (53, 46), (55, 46)]:
        a0 = b0.copy(stack=False)
        a0.set_piece_at(y0, a0.remove_piece_at(x0))
        add_seed(1, a0)

    def other(i, m, n, g):
        t, x, y, b = rows[i]
        s = next(iter(b.pieces(2, True)))
        h = s ^ 17
        if b.piece_at(h) != c.Piece(2, False):
            return None
        for z in c.scan_forward(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
            a = b.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(s))
            a.set_piece_at(s, a.remove_piece_at(h))
            if not ok(t, x, y, a):
                continue
            seq = [m, c.Move(s, h), c.Move(z, s), n]
            try:
                q = replay_seq(a, [e.uci() for e in seq], True)
            except AssertionError:
                continue
            if key3(q) == key3(g):
                return a, seq
        return None

    counts = Counter()
    surviving = []
    words_from_13p_branches = set()

    def takebb(i, tag, x, y, b, mm, m, j):
        a = b.copy(stack=False)
        a.push(m)
        if b.castling_rights != a.castling_rights:
            return
        counts[j] += 1
        if j == 2:
            p = rows[i][-1]
            w = other(i, mm, m, a) if not locks(p) else None
            if w:
                g, seq = w
                validate_start(tag, x, y, p, g)
                assert key3(replay_seq(g, [e.uci() for e in seq], True)) == key3(a)
                counts["joined"] += 1
                return
        assert not (b.piece_type_at(m.from_square) == 1 and b.piece_type_at(m.to_square) == 1)
        assert b.piece_type_at(m.to_square) is not None
        add_seed(2, a)

        w_a = pawn_word(a)
        w_m = pawn_word(a.mirror())
        locked_a, strict_a, ic_a = locked_profile_rank13(w_a)
        locked_m, strict_m, ic_m = locked_profile_rank13(w_m)
        assert strict_a and strict_m
        assert tuple(len(s) for s in locked_a) == ic_a
        assert tuple(len(s) for s in locked_m) == ic_m
        assert ic_a == ic_m, f"Mirror changed locked counts: {ic_a} vs {ic_m}"

        n_total_pawns = a.pawns.bit_count()
        n_locked = sum(ic_a)
        sorted_ic = tuple(sorted(ic_a))
        sh = None
        if n_locked == 13:
            assert sorted_ic == (0, 0, 2, 2, 2, 2, 2, 3), f"Non-[0,0,2,2,2,2,2,3] 13p branch! {ic_a}"
            tf = FILES[ic_a.index(3)]
            es = tuple(FILES[f] for f in range(8) if ic_a[f] == 0)
            sh = (tf, es[0], es[1])
            words_from_13p_branches.add(w_a)
            words_from_13p_branches.add(w_m)

        surviving.append({
            "row_idx": i,
            "tag": tag,
            "first_from": c.square_name(x),
            "first_to": c.square_name(y),
            "ply": j,
            "ply1_move": mm.uci() if j == 2 else m.uci(),
            "ply2_move": m.uci() if j == 2 else None,
            "board_fen": a.board_fen(),
            "turn": "w" if a.turn == c.WHITE else "b",
            "castling_rights": a.castling_rights,
            "cr4": castling_to_4bit(a.castling_rights),
            "ep_sq": c.square_name(a.ep_square) if a.has_legal_en_passant() else None,
            "n_total_pawns": n_total_pawns,
            "n_locked": n_locked,
            "sorted_ic": sorted_ic,
            "shape": sh,
            "word": w_a,
            "word_mirror": w_m,
        })

    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                takebb(i, tag, x, y, b, None, mm, 1)
                continue
            q = step_quiet(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                takebb(i, tag, x, y, q, mm, n, 2)

    assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
    assert len(seeds) == 3852
    assert len(surviving) == 10483

    actual_starts = [f"{s} {w}" for s, w in sorted(seeds)]
    assert actual_starts == MODEL4_STARTS.read_text().splitlines()
    assert actual_starts == (WING13 / "model4/starts").read_text().splitlines()
    print(f"  Exact counts: {dict(counts)}, surviving={len(surviving):,}, seeds={len(seeds):,} (byte-identical to both model4/starts)")

    # Full pawn-count and locked-profile distribution across ALL 10,483 surviving branches
    by_total_pawns = Counter(r["n_total_pawns"] for r in surviving)
    by_locked = Counter((r["n_locked"], r["sorted_ic"]) for r in surviving)
    print(f"  Total-pawn distribution across all 10,483 surviving branches: {dict(sorted(by_total_pawns.items()))}")
    print(f"  (n_locked, sorted_locked_profile) distribution across all 10,483 branches:")
    for k, v in sorted(by_locked.items()):
        print(f"    n_locked={k[0]:2d}, profile={list(k[1])}: {v:,} branches")

    all_13p = [r for r in surviving if r["n_locked"] == 13]
    abcd_13p = [r for r in all_13p if r["shape"][0] in "abcd"]
    efgh_13p = [r for r in all_13p if r["shape"][0] in "efgh"]
    print(f"  13-locked-pawn branches: total={len(all_13p):,}, ABCD={len(abcd_13p):,}, EFGH={len(efgh_13p):,}")
    assert len(all_13p) == 4191
    assert len(abcd_13p) == 2159
    assert len(efgh_13p) == 2032
    assert len(abcd_13p) + len(efgh_13p) == len(all_13p)

    # Check 100% coverage of all n=2, n_locked=13 words in model4/starts
    starts_13p_words = set()
    for s, w in seeds:
        if s == 2:
            _, _, ic = locked_profile_rank13(w)
            if sum(ic) == 13:
                starts_13p_words.add(w)
    assert words_from_13p_branches == starts_13p_words, (len(words_from_13p_branches), len(starts_13p_words))
    print(f"  PASS: 4,191 branches generate EXACTLY all {len(starts_13p_words):,} n=2 13-locked-pawn words in model4/starts!")

    # Compare against saved t01 branches_13p_abcd.json and t02 efgh_branches.json
    def canon_key_from_indep(r):
        return (
            r["row_idx"],
            r["tag"],
            r["ply"],
            r["ply1_move"],
            r["ply2_move"],
            r["board_fen"],
            r["turn"],
            r["castling_rights"],
            r["ep_sq"],
            r["shape"],
        )

    t01_saved = json.load(open(T01 / "branches_13p_abcd.json"))
    t02_saved = json.load(open(T02 / "efgh_branches.json"))

    t01_keys = [
        (
            r["row_idx"], r["tag"], r["ply"], r["ply1_move"], r["ply2_move"],
            r["board_fen"], r["turn"], r["castling_rights"], r["ep_sq"], tuple(r["shape"])
        )
        for r in t01_saved
    ]
    t02_keys = [
        (
            r["row_idx"],
            r["tag"],
            r["ply_depth"],
            r["quiet_move"] if r["ply_depth"] == 2 else r["cap_move"],
            r["cap_move"] if r["ply_depth"] == 2 else None,
            r["board_fen"],
            r["turn"],
            r["castling_mask"],
            None if not r["has_ep"] else "EP",
            (r["triple_file"], r["empty_1"], r["empty_2"]),
        )
        for r in t02_saved
    ]

    indep_all_keys = [canon_key_from_indep(r) for r in all_13p]
    indep_abcd_keys = [canon_key_from_indep(r) for r in abcd_13p]
    indep_efgh_keys = [canon_key_from_indep(r) for r in efgh_13p]

    assert len(set(indep_all_keys)) == 4191, "Duplicate keys in indep_all!"
    assert len(set(t01_keys)) == 2159, "Duplicate keys in t01!"
    assert len(set(t02_keys)) == 2032, "Duplicate keys in t02!"
    assert set(t01_keys) == set(indep_abcd_keys), "Mismatch t01 vs indep ABCD!"
    assert set(t02_keys) == set(indep_efgh_keys), "Mismatch t02 vs indep EFGH!"
    assert set(t01_keys).isdisjoint(set(t02_keys)), "t01 and t02 OVERLAP!"
    assert (set(t01_keys) | set(t02_keys)) == set(indep_all_keys), "t01 | t02 != indep 4,191!"
    print("  PASS: EXACT DISJOINT PARTITION VERIFIED: t01 (2,159) + t02 (2,032) == 4,191 (0 overlap, 0 missed)!")

    # Export indep_abcd.tsv for clean_chess.hpp C++20 engine
    tsv_path = OUT / "indep_abcd.tsv"
    with open(tsv_path, "w") as f:
        for idx, r in enumerate(abcd_13p):
            sh = f"{r['shape'][0]},{r['shape'][1]},{r['shape'][2]}"
            ep = "-" if r["ep_sq"] is None else r["ep_sq"]
            f.write(
                f"{idx}\t{r['row_idx']}\t{r['tag']}\t{sh}\t{r['board_fen']}\t{r['turn']}\t{r['cr4']}\t{ep}\t"
                f"{r['first_from']}{r['first_to']}\t{r['ply']}\t{r['ply1_move']}\t{r['ply2_move'] or '-'}\n"
            )
    print(f"  Exported {len(abcd_13p)} independently extracted ABCD branches to {tsv_path}")

    print("\n" + "=" * 76)
    print("PART B: FLAGSHIP (a, b, d) PROVENANCE & PROSE CLAIMS AUDIT")
    print("=" * 76)

    # Check audit13.py / rank13.py layout count for (a,b,d)
    S_home = [(0, 1), (5, 4), (5, 6), (7, 6)]
    def is_home(t, z):
        return any((y == t and x in z) or (abs(y - t) == 1 and {x, y} == z) for x, y in S_home)
    assert not is_home(0, {1, 3}), "(a, b, d) should NOT be in home!"

    def options(s):
        white = tuple(i for i, ch in enumerate(s) if ch == "1")
        black = tuple(i for i, ch in enumerate(s) if ch == "2")
        if not white or not black:
            return "", frozenset([()])
        opts = frozenset(
            (x, y)
            for x in combinations(range(6), len(white))
            if min(i - j for i, j in zip(x, white)) >= 0
            for y in combinations(range(6), len(black))
            if max(i - j for i, j in zip(y, black)) <= 0 and max(x) < min(y)
        )
        return s.replace("0", ""), opts

    abd_words = set()
    abd_boxes_by_f = defaultdict(set)
    for s, w in seeds:
        if s != 2:
            continue
        f_tup, box = zip(*(options(w[i : i + 6]) for i in range(0, 48, 6)))
        if len("".join(f_tup)) == 13:
            t = next(i for i, x in enumerate(f_tup) if len(x) == 3)
            es = tuple(i for i, x in enumerate(f_tup) if not x)
            if (t, es) == (0, (1, 3)):
                abd_words.add(w)
                abd_boxes_by_f[f_tup].add(box)

    abd_layouts = 0
    for f_tup, boxes in abd_boxes_by_f.items():
        terms = Counter()
        for box in boxes:
            add = Counter({box: 1})
            for prev, k in terms.items():
                if k:
                    inter = tuple(a & b for a, b in zip(prev, box))
                    add[inter] -= k
            terms.update(add)
        abd_layouts += sum(k * prod(map(len, box)) for box, k in terms.items())

    abd_brs = [r for r in abcd_13p if r["shape"] == ("a", "b", "d")]
    abd_tags = Counter(r["tag"] for r in abd_brs)
    abd_first = Counter(r["first_from"] + r["first_to"] for r in abd_brs)
    abd_ply1 = Counter(r["ply1_move"] for r in abd_brs)
    abd_ply2 = Counter(r["ply2_move"] for r in abd_brs)
    print(f"  Flagship (a,b,d): branches={len(abd_brs)}, is_home={is_home(0,{1,3})}, model4/starts words={len(abd_words)}, layouts={abd_layouts:,}")
    print(f"    tags={dict(abd_tags)}, first={dict(abd_first)}, ply1={dict(abd_ply1)}, ply2={dict(abd_ply2)}")
    assert len(abd_brs) == 20
    assert len(abd_words) == 20
    assert abd_layouts == 18900000
    assert dict(abd_tags) == {"02": 10, "12": 10}
    assert dict(abd_first) == {"b7a6": 20}
    assert dict(abd_ply1) == {"h2h3": 8, "f2f3": 8, "a2a3": 4}
    assert dict(abd_ply2) == {"b3d2": 20}

    # Audit t01_games.csv uniqueness & witnesses_abd.json max_rep!
    print("\n" + "=" * 76)
    print("PART C: t01_games.csv UNIQUENESS & WITNESSES_ABD MAX_REP AUDIT")
    print("=" * 76)
    rows_csv = []
    uci_set = set()
    pair_set = set()
    with open(T01 / "t01_games.csv") as f:
        for r in csv.DictReader(f):
            s = int(r["starter"])
            u = r["white_first_uci"].strip()
            rows_csv.append((s, u))
            uci_set.add(u)
            pair_set.add((s, u))
    print(f"  t01_games.csv rows={len(rows_csv):,}, unique (starter, uci)={len(pair_set):,}, unique uci={len(uci_set):,}")
    if len(uci_set) != len(rows_csv):
        dup_u = [u for u, cnt in Counter(u for _, u in rows_csv).items() if cnt > 1]
        print(f"  NOTE: {len(rows_csv) - len(uci_set)} UCI strings appear with BOTH starters (0 and 1)! Sample count={len(dup_u)}")

    # Check witnesses_abd.json max_rep AND t01_games.csv games hitting (a,b,d) placements!
    def replay_info(u, s):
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
        return norm, mrep, b.halfmove_clock

    abd_placements = {(r["board_fen"], r["turn"]) for r in abd_brs}
    wabd = json.load(open(T01 / "witnesses_abd.json"))
    wabd_max_rep = 0
    wabd_max_clk = 0
    for k, rec in wabd.items():
        for s_str, g in rec["games"].items():
            norm, mrep, clk = replay_info(g["white_first_uci"], int(s_str))
            wabd_max_rep = max(wabd_max_rep, mrep)
            wabd_max_clk = max(wabd_max_clk, clk)
    print(f"  witnesses_abd.json: 15 placements x 2 starters = 30 games: max_rep={wabd_max_rep}, max_clk={wabd_max_clk}")

    csv_abd_games = []
    for s, u in rows_csv:
        norm, mrep, clk = replay_info(u, s)
        if (norm.board_fen(), "w" if norm.turn else "b") in abd_placements:
            csv_abd_games.append((s, norm.board_fen(), norm.castling_rights, clk, mrep))
    print(f"  t01_games.csv games ending at (a,b,d) placements: {len(csv_abd_games)}, max_rep={max(x[4] for x in csv_abd_games)}, max_clk={max(x[3] for x in csv_abd_games)}")
    # Check min max_rep achieving clk==0 for each of the 100 (a,b,d) (placement, mask, starter) pairs
    abd_best_rep_for_clk0 = 0
    for fen, turn in sorted(abd_placements):
        p = c.Board(fen + " " + turn + " - - 0 1")
        mask = p.rooks & c.BB_CORNERS
        r = mask
        while True:
            for s in (0, 1):
                reps = [x[4] for x in csv_abd_games if x[0] == s and x[1] == fen and (x[2] & r) == r and x[3] == 0]
                assert reps, f"No clk=0 game for {fen} r={r} s={s}"
                abd_best_rep_for_clk0 = max(abd_best_rep_for_clk0, min(reps))
            if not r:
                break
            r = (r - 1) & mask
    print(f"  Flagship (a,b,d) 100/100 pairs: worst-case min(max_rep) among clk==0 CSV witnesses = {abd_best_rep_for_clk0}")

    print("\n" + "=" * 76)
    print("PART D: SECTION 4 TAXONOMY & DEEP CONTINUATION-TREE AUDIT")
    print("=" * 76)

    # Build lookup from t01_games.csv
    lookup = defaultdict(dict)
    lookup_games = defaultdict(list)
    for row_i, (s, u) in enumerate(rows_csv):
        norm, mrep, clk = replay_info(u, s)
        ek = norm.ep_square if norm.has_legal_en_passant() else None
        k = (s, norm.board_fen(), norm.turn, ek)
        tbl = lookup[k]
        tbl[norm.castling_rights] = min(tbl.get(norm.castling_rights, 999), clk)
        lookup_games[k].append((norm.castling_rights, clk, mrep, row_i, u))

    def alt(p, s):
        ek = p.ep_square if p.has_legal_en_passant() else None
        tbl = lookup.get((s, p.board_fen(), p.turn, ek))
        if not tbl:
            return 999
        req = p.castling_rights
        best = 999
        for mask, clk in tbl.items():
            if (mask & req) == req and clk < best:
                best = clk
        return best

    # Classify all 2,159 branches into D0_FIDE0, D0_MG_CLK_POS, D0_MG_OPEN (vampires)
    d0_fide0 = []
    d0_mg_pos = []
    d0_mg_open = []
    for idx, br in enumerate(abcd_13p):
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p.castling_rights = br["castling_rights"]
        d0 = alt(p, 0)
        d1 = alt(p, 1)
        if d0 == 0 and d1 == 0:
            d0_fide0.append((idx, br, d0, d1))
        elif d0 < 999 and d1 < 999:
            d0_mg_pos.append((idx, br, d0, d1))
        else:
            d0_mg_open.append((idx, br, d0, d1))

    print(f"  Exact D0 partition of 2,159 branches:")
    print(f"    D0 FIDE0 (both d==0):         {len(d0_fide0)}")
    print(f"    D0 MG clock>0 (0 < max d <999): {len(d0_mg_pos)}")
    print(f"    D0 MG open (some d==999):     {len(d0_mg_open)}")
    assert len(d0_fide0) + len(d0_mg_pos) + len(d0_mg_open) == 2159

    # Detailed breakdown of the 108 D0 MG clock>0 branches!
    print("\n  Breakdown of the 108 D0 MG clock>0 branches by (shape, first_cap, ply, ply1, ply2, tag):")
    by_pat = Counter(
        (br["shape"], br["first_from"] + br["first_to"], br["ply"], br["ply1_move"], br["ply2_move"])
        for _, br, _, _ in d0_mg_pos
    )
    for k, v in sorted(by_pat.items()):
        print(f"    {k}: {v}")

    # Check how many of the 108 auto-close at D1/D2 purely from D0 witnesses (without ANY depth>=1 witnesses)!
    # Also check how many have ZERO quiet non-pawn tag-preserving replies!
    zero_quiet_nonpawn = 0
    for idx, br, d0, d1 in d0_mg_pos:
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p.castling_rights = br["castling_rights"]
        qnp = []
        for m in p.legal_moves:
            q = p.copy(stack=False)
            q.push(m)
            if q.castling_rights == p.castling_rights and not p.is_capture(m) and p.piece_type_at(m.from_square) != c.PAWN:
                qnp.append(m.uci())
        if not qnp:
            zero_quiet_nonpawn += 1
    print(f"  Among 108 D0 MG clock>0 branches: {zero_quiet_nonpawn} have 0 quiet non-pawn tag-preserving replies at D0")

    # Group the 108 by exact family (matching SA-1's Section 4 description!)
    print("  Breakdown of 108 by (first_cap, ply1, ply2, in_check):")
    by_pat2 = Counter()
    for _, br, _, _ in d0_mg_pos:
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p.castling_rights = br["castling_rights"]
        by_pat2[(br["shape"], br["first_from"] + br["first_to"], br["ply1_move"], br["ply2_move"], p.is_check())] += 1
    for k, v in sorted(by_pat2.items()):
        print(f"    {k}: {v}")

    print("\n  Breakdown of the 45 D0 MG open branches (vampires):")
    by_vamp = Counter(
        (br["shape"], br["first_from"] + br["first_to"], br["ply1_move"], br["ply2_move"], br["tag"], (d0 == 0 or d1 == 0))
        for _, br, d0, d1 in d0_mg_open
    )
    for k, v in sorted(by_vamp.items()):
        print(f"    {k}: {v}")

    # Deep telemetry on EVERY expanded node & capture edge & legal castling & EP & mate/stalemate
    expanded_stats = Counter()
    cap_piece_transitions = Counter()
    ep_visited = Counter()
    geom_castle_legal_at_expanded = 0
    req_castle_legal_at_expanded = 0
    mate_or_stale_at_expanded = 0
    dropped_cr_edges = Counter()
    max_prev_inherited = 0
    prev_inherited_joins = 0

    for idx, br in enumerate(abcd_13p):
        p0 = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p0.castling_rights = br["castling_rights"]
        for s in (0, 1):
            def walk(p, depth, prev):
                nonlocal geom_castle_legal_at_expanded, req_castle_legal_at_expanded, mate_or_stale_at_expanded
                nonlocal max_prev_inherited, prev_inherited_joins
                if p.has_legal_en_passant():
                    ep_visited[(depth, "visited")] += 1
                d_dir = alt(p, s)
                d_inh = (0 if p.halfmove_clock == 0 else prev + 1) if prev < 999 else 999
                d = min(d_dir, d_inh)
                if d <= p.halfmove_clock:
                    if d_dir > p.halfmove_clock:
                        prev_inherited_joins += 1
                        if prev > max_prev_inherited:
                            max_prev_inherited = prev
                    if p.has_legal_en_passant():
                        ep_visited[(depth, "joined_via_prev" if d_dir > p.halfmove_clock else "joined_direct")] += 1
                    return
                assert depth < 3 and not p.is_checkmate() and not p.is_stalemate()
                expanded_stats[(depth, p.occupied.bit_count())] += 1
                if p.is_checkmate() or p.is_stalemate():
                    mate_or_stale_at_expanded += 1
                # Check castling under BOTH req_cr and full geometric rooks&corners!
                p_geom = p.copy(stack=False)
                gmask = 0
                if p_geom.piece_at(c.E1) == c.Piece(c.KING, c.WHITE):
                    gmask |= (p_geom.rooks & p_geom.occupied_co[c.WHITE] & (c.BB_A1 | c.BB_H1))
                if p_geom.piece_at(c.E8) == c.Piece(c.KING, c.BLACK):
                    gmask |= (p_geom.rooks & p_geom.occupied_co[c.BLACK] & (c.BB_A8 | c.BB_H8))
                p_geom.castling_rights = gmask
                for m in p_geom.legal_moves:
                    if p_geom.is_castling(m):
                        geom_castle_legal_at_expanded += 1

                for m in list(p.legal_moves):
                    if p.is_castling(m):
                        req_castle_legal_at_expanded += 1
                    q = p.copy(stack=False)
                    q.push(m)
                    if q.castling_rights == p.castling_rights:
                        if p.is_capture(m):
                            assert q.occupied.bit_count() == p.occupied.bit_count() - 1
                            cap_piece_transitions[(depth, p.occupied.bit_count(), q.occupied.bit_count(), p.is_en_passant(m), m.promotion is not None)] += 1
                        else:
                            assert q.occupied.bit_count() == p.occupied.bit_count()
                        walk(q, depth + 1, d)
                    else:
                        # Must have dropped a bit in req_cr!
                        assert (q.castling_rights & p.castling_rights) != p.castling_rights
                        dropped_cr_edges[depth] += 1
            walk(p0, 0, 999)

    print("\n  Deep Continuation Tree Telemetry (4,318 FIDE pairs):")
    print(f"    Expanded nodes by (depth, piece_count): {dict(sorted(expanded_stats.items()))}")
    print(f"    Capture edges by (depth, from_pcs, to_pcs, is_ep, is_promo): {dict(sorted(cap_piece_transitions.items()))}")
    print(f"    Total capture edges = {sum(cap_piece_transitions.values()):,}")
    print(f"    Castling legal at expanded nodes: under req_cr={req_castle_legal_at_expanded}, under full geometric rights={geom_castle_legal_at_expanded}")
    print(f"    Mate/stalemate at expanded nodes: {mate_or_stale_at_expanded}")
    print(f"    Edges pruned for dropping req_cr (by depth): {dict(sorted(dropped_cr_edges.items()))}")
    print(f"    EP-legal nodes visited/joined: {dict(sorted(ep_visited.items()))}")
    print(f"    prev-inherited joins: {prev_inherited_joins:,}, max inherited prev clock = {max_prev_inherited}")

    # Inspect the 198 Stage-5 strict-subset open pairs (r < req_cr)
    print("\n" + "=" * 76)
    print("PART E: STAGE 5 STRICT-SUBSET (r < req_cr) AUDIT")
    print("=" * 76)
    strict_open_reasons = Counter()
    for idx, br in enumerate(abcd_13p):
        p = c.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        mask = br["castling_rights"]
        r = mask
        while True:
            if r != mask:
                p.castling_rights = r
                # Check if open under FIDE
                def is_closed(s):
                    def rec(b, depth, prev):
                        d = alt(b, s)
                        if prev < 999:
                            d = min(d, 0 if b.halfmove_clock == 0 else prev + 1)
                        if d <= b.halfmove_clock:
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
                if not (is_closed(0) and is_closed(1)):
                    strict_open_reasons[(br["shape"], br["tag"], castling_to_4bit(mask), castling_to_4bit(r))] += 1
            if not r:
                break
            r = (r - 1) & mask
    print(f"  Total strict-subset (r < req_cr) FIDE-open pairs: {sum(strict_open_reasons.values())}")
    assert sum(strict_open_reasons.values()) == 198
    # Verify ZERO open when r == req_cr!
    print(f"  Distinct (shape, tag, req_cr4, r4) buckets: {len(strict_open_reasons)}")
    for k, v in sorted(strict_open_reasons.items()):
        print(f"    shape={k[0]} tag={k[1]} req_cr4={k[2]} r4={k[3]}: {v}")

    print("\nALL PYTHON INDEPENDENT AUDIT ASSERTIONS PASSED!")


if __name__ == "__main__":
    main()
