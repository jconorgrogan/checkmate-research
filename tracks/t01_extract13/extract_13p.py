"""Reproduce model4/newseeds.py and extract all surviving 2-capture 13-pawn branches."""
import json
import os
import sys
from collections import Counter, defaultdict
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O"

BASE = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals")
STEPS = BASE / "Checkmate-Three-Steps"
PAIRS = STEPS / "pairs"
PAWN31 = STEPS / "Checkmate-30-Proof" / "pawn31"
MODEL4_STARTS = BASE / "model4" / "starts"
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t01_extract13")

# Load filter/replay helpers without mutating extracted/
sys.path.insert(0, str(PAWN31))
from replay import HERE, reservation
from filter import key, step

def load_rows():
    res = []
    for line in (PAWN31 / "filter.log").read_text().splitlines()[2:]:
        t, x, y, fen = line.split()
        b = c.Board(fen + " w - - 0 1")
        b.castling_rights = reservation(t)
        res.append((t, c.parse_square(x), c.parse_square(y), b))
    return res

rows = load_rows()
bad = {(t, x, y, key(b)) for t, x, y, b in rows}
families = {tuple(l.split()[:3]) for l in (PAWN31 / "full.log").read_text().splitlines()}
assert len(rows) == len(bad) == 1075
assert len(families) == 138

def ok(t, x, y, a):
    if a.piece_at(x) or not a.is_valid() or a.is_check():
        return False
    if x in (48, 55) and a.piece_type_at(x + 8) == 2:
        return False
    return (t, x, y, key(a)) not in bad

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

def locks(t, x, y, b):
    return any(b.piece_at(s) == c.Piece(2, False) for s in (0, 7, 23))

def read_covered():
    d = {}
    for name in ["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"]:
        for line in (PAIRS / name).read_text().splitlines():
            i, m, *z = line.split()
            i = int(i)
            if not z:
                continue
            assert (i, m) not in d
            d[i, m] = z
    return d

def word(b):
    return "".join(
        "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
        for j in range(8)
        for x in range(8 + j, 56, 8)
    )

def classify_word(w):
    words = [w[i:i+6].replace("0", "") for i in range(0, 48, 6)]
    locked = [s[s.find("1"):s.rfind("2")+1] if "1" in s and "2" in s else "" for s in words]
    n_locked = sum(map(len, locked))
    if n_locked == 13:
        assert sorted(map(len, locked)) == [0, 0, 2, 2, 2, 2, 2, 3], (w, locked)
        t = next(i for i, s in enumerate(locked) if len(s) == 3)
        empties = tuple(i for i, s in enumerate(locked) if not s)
        return n_locked, (t, empties), locked[t]
    return n_locked, None, None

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
        if key(q) == key(g):
            return a, seq
    return None

def main():
    covered = read_covered()
    seeds = set()
    def add_seed(s, b):
        assert b.occupied.bit_count() == 32 - s
        for a in (b, b.mirror()):
            seeds.add((s, word(a)))

    b0 = c.Board()
    b0.remove_piece_at(1)
    add_seed(1, b0)
    for x0, y0 in [(48, 41), (53, 44), (53, 46), (55, 46)]:
        a0 = b0.copy(stack=False)
        a0.set_piece_at(y0, a0.remove_piece_at(x0))
        add_seed(1, a0)

    counts = Counter()
    z = Counter()
    surviving_branches = []

    def takebb(i, tag, x, y, b, mm, m, j):
        a = b.copy(stack=False)
        a.push(m)
        if b.castling_rights != a.castling_rights:
            return
        counts[j] += 1
        if j == 2:
            p = rows[i][-1]
            w = other(i, mm, m, a) if not locks(tag, x, y, p) else None
            if w:
                g, seq = w
                validate_start(tag, x, y, p, g)
                assert key(replay_seq(g, [e.uci() for e in seq], True)) == key(a)
                counts["joined"] += 1
                return
        kind = (j, b.piece_type_at(m.from_square), b.piece_type_at(m.to_square))
        z[kind] += 1
        assert kind[1:] != (1, 1) and kind[2] is not None
        add_seed(2, a)

        w_a = word(a)
        w_m = word(a.mirror())
        nl_a, sh_a, tr_a = classify_word(w_a)
        nl_m, sh_m, tr_m = classify_word(w_m)
        assert nl_a == nl_m and sh_a == sh_m

        surviving_branches.append({
            "row_idx": i,
            "tag": tag,
            "first_from": c.square_name(x),
            "first_to": c.square_name(y),
            "ply": j,
            "ply1_move": mm.uci() if j == 2 else m.uci(),
            "ply2_move": m.uci() if j == 2 else None,
            "mover_type": c.piece_name(kind[1]),
            "victim_type": c.piece_name(kind[2]),
            "board_fen": a.board_fen(),
            "turn": "w" if a.turn else "b",
            "castling_rights": a.castling_rights,
            "castling_xfen": a.castling_xfen(),
            "has_ep": a.has_legal_en_passant(),
            "ep_sq": c.square_name(a.ep_square) if a.has_legal_en_passant() else None,
            "word": w_a,
            "word_mirror": w_m,
            "n_locked": nl_a,
            "shape": (c.FILE_NAMES[sh_a[0]], c.FILE_NAMES[sh_a[1][0]], c.FILE_NAMES[sh_a[1][1]]) if sh_a else None,
            "triple_pattern": tr_a,
            "parent_fen": rows[i][3].board_fen(),
        })

    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                takebb(i, tag, x, y, b, None, mm, 1)
                continue
            q = step(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                takebb(i, tag, x, y, q, mm, n, 2)

    assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
    assert len(seeds) == 3852, len(seeds)
    assert len(surviving_branches) == 4513 + 22552 - 16582 == 10483

    # Verify exact match with model4/starts
    expected = [tuple(line.split()) for line in MODEL4_STARTS.read_text().splitlines()]
    actual = [(str(s), w) for s, w in sorted(seeds)]
    assert expected == actual, "Mismatch with model4/starts!"
    print("EXACT REPRODUCTION OF model4/starts VERIFIED!")
    print("Counts:", dict(counts), "Surviving branches:", len(surviving_branches))
    print("Kinds (ply, mover, victim):", dict(z))

    # Breakdown by n_locked
    by_nl = Counter(br["n_locked"] for br in surviving_branches)
    print("Surviving branches by n_locked:", sorted(by_nl.items()))

    # Filter 13-pawn branches
    b13 = [br for br in surviving_branches if br["n_locked"] == 13]
    print("Total 13-pawn surviving branches:", len(b13))

    by_shape = defaultdict(list)
    for br in b13:
        by_shape[br["shape"]].append(br)

    print(f"Total distinct 13-pawn shapes from interruptions: {len(by_shape)}")
    print("\nBreakdown by shape (triple, e1, e2):")
    for sh in sorted(by_shape):
        brs = by_shape[sh]
        distinct_pos = len({(br["board_fen"], br["turn"], br["castling_rights"], br["ep_sq"]) for br in brs})
        distinct_board_turn = len({(br["board_fen"], br["turn"]) for br in brs})
        distinct_words = len({w for br in brs for w in (br["word"], br["word_mirror"])})
        cap_types = Counter((br["ply"], br["mover_type"], br["victim_type"]) for br in brs)
        first_caps = Counter((br["first_from"] + br["first_to"]) for br in brs)
        tags = Counter(br["tag"] for br in brs)
        in_abcd = "ABCD" if sh[0] in "abcd" else "EFGH"
        print(f"  [{in_abcd}] {sh}: branches={len(brs):4d}, uniq(fen,turn,cr,ep)={distinct_pos:4d}, uniq(fen,turn)={distinct_board_turn:3d}, words={distinct_words:3d}, first={dict(first_caps)}, cap={dict(cap_types)}")

    # Save ALL 13-pawn branches and specifically ABCD branches
    abcd_branches = [br for br in b13 if br["shape"][0] in "abcd"]
    print(f"\nTOTAL ABCD 13-pawn branches: {len(abcd_branches)}")
    abcd_unique_full = {(br["board_fen"], br["turn"], br["castling_rights"], br["ep_sq"]) for br in abcd_branches}
    abcd_unique_bt = {(br["board_fen"], br["turn"]) for br in abcd_branches}
    print(f"TOTAL ABCD unique (fen, turn, castling_rights, ep): {len(abcd_unique_full)}")
    print(f"TOTAL ABCD unique (fen, turn): {len(abcd_unique_bt)}")

    with open(OUT_DIR / "branches_13p_all.json", "w") as f:
        json.dump(b13, f, indent=1)
    with open(OUT_DIR / "branches_13p_abcd.json", "w") as f:
        json.dump(abcd_branches, f, indent=1)

    # Detailed inspection of (a, b, d)
    abd = by_shape[("a", "b", "d")]
    print(f"\n=== FLAGSHIP TARGET (a, b, d): {len(abd)} branches ===")
    for br in abd[:30]:
        print(" ", br["row_idx"], br["tag"], br["first_from"]+br["first_to"], br["ply"], br["ply1_move"], br["ply2_move"], br["mover_type"]+"x"+br["victim_type"], br["castling_xfen"], br["board_fen"], br["turn"])

if __name__ == "__main__":
    main()
