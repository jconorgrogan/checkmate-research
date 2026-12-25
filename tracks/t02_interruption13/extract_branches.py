"""Exact reproduction of model4/newseeds.py and full inventory of 13-pawn interruption branches."""
import os
import sys
import json
from pathlib import Path
from collections import Counter, defaultdict
import chess as c

assert __debug__

PAIRS_DIR = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/pairs")
PAWN31_DIR = PAIRS_DIR.parent / "Checkmate-30-Proof" / "pawn31"
STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t02_interruption13")

sys.path.insert(0, str(PAWN31_DIR))
sys.path.insert(0, str(PAIRS_DIR))
os.chdir(PAIRS_DIR)
from proof import rows, read, ok, locks, validate_start, replay, key, step  # noqa: E402

FILES = "abcdefgh"

def word(b):
    return "".join(
        "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
        for j in range(8)
        for x in range(8 + j, 56, 8)
    )

def locked_shape(b):
    w = word(b)
    words = [w[i:i+6] for i in range(0, 48, 6)]
    locked = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words)
    assert all(not s or (s[0] == "1" and s[-1] == "2") for s in locked), (w, locked)
    tot = sum(len(s) for s in locked)
    if tot != 13:
        return None
    assert sorted(len(s) for s in locked) == [0, 0, 2, 2, 2, 2, 2, 3], locked
    t = next(i for i, s in enumerate(locked) if len(s) == 3)
    empties = tuple(i for i, s in enumerate(locked) if not s)
    return (FILES[t], FILES[empties[0]], FILES[empties[1]], locked[t])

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
            q = replay(a, [e.uci() for e in seq], True)
        except AssertionError:
            continue
        if key(q) == key(g):
            return a, seq
    return None

def main():
    covered = read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])
    counts = Counter()
    seeds = set()
    # Add initial 1-capture seeds just like newseeds.py to verify exact len(seeds)==3852
    b0 = c.Board()
    b0.remove_piece_at(1)
    for a in (b0, b0.mirror()):
        seeds.add((1, word(a)))
    for x0, y0 in [(48, 41), (53, 44), (53, 46), (55, 46)]:
        a0 = b0.copy(stack=False)
        a0.set_piece_at(y0, a0.remove_piece_at(x0))
        for a in (a0, a0.mirror()):
            seeds.add((1, word(a)))

    all_branches_13 = []
    by_shape = defaultdict(list)

    def handle_cap(i, tag, x, y, b_root, mm, cap_move, b_pre, j):
        a = b_pre.copy(stack=False)
        a.push(cap_move)
        if b_pre.castling_rights != a.castling_rights:
            return
        counts[j] += 1
        if j == 2:
            w = other(i, mm, cap_move, a) if not locks(tag, x, y, b_root) else None
            if w:
                g, seq = w
                validate_start(tag, x, y, b_root, g)
                assert key(replay(g, [e.uci() for e in seq], True)) == key(a)
                counts["joined"] += 1
                return
        assert b_pre.piece_type_at(cap_move.from_square) != 1 or b_pre.piece_type_at(cap_move.to_square) != 1
        assert b_pre.piece_type_at(cap_move.to_square) is not None
        assert a.occupied.bit_count() == 30
        for board_v in (a, a.mirror()):
            seeds.add((2, word(board_v)))
        sh = locked_shape(a)
        if sh is not None:
            t_f, e1_f, e2_f, triple_pat = sh
            rec = {
                "row_idx": i,
                "tag": tag,
                "first_from": c.square_name(x),
                "first_to": c.square_name(y),
                "ply_depth": j,
                "quiet_move": None if j == 1 else mm.uci(),
                "cap_move": cap_move.uci(),
                "cap_piece": c.piece_name(b_pre.piece_type_at(cap_move.from_square)),
                "vic_piece": c.piece_name(b_pre.piece_type_at(cap_move.to_square)),
                "triple_file": t_f,
                "empty_1": e1_f,
                "empty_2": e2_f,
                "triple_pat": triple_pat,
                "root_fen": b_root.board_fen(),
                "fen": a.fen(),
                "board_fen": a.board_fen(),
                "turn": "w" if a.turn else "b",
                "castling_xfen": a.castling_xfen(),
                "castling_mask": int(a.castling_rights),
                "possible_mask": int(a.rooks & c.BB_CORNERS),
                "in_check": a.is_check(),
                "is_mate": a.is_checkmate(),
                "has_ep": a.has_legal_en_passant(),
                "pawns": a.pawns.bit_count(),
                "locks": locks(tag, x, y, b_root),
            }
            all_branches_13.append(rec)
            by_shape[(t_f, e1_f, e2_f)].append(rec)

    for i, (tag, x, y, b) in enumerate(rows):
        for mm in b.legal_moves:
            if b.is_capture(mm):
                handle_cap(i, tag, x, y, b, None, mm, b, 1)
                continue
            q = step(b, mm)
            if not q or (i, mm.uci()) in covered:
                continue
            for n in q.generate_legal_captures():
                handle_cap(i, tag, x, y, b, mm, n, q, 2)

    assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
    assert len(seeds) == 3852, len(seeds)

    # Cross-check exact equality against model4/starts!
    starts_disk = set()
    for line in STARTS_FILE.read_text().splitlines():
        s_s, w_s = line.split()
        starts_disk.add((int(s_s), w_s))
    assert seeds == starts_disk, (len(seeds - starts_disk), len(starts_disk - seeds))
    print("EXACT MATCH with model4/starts: 3852 seeds verified!")
    print(f"Total 13-pawn surviving branches (all 8 files): {len(all_branches_13)}")
    print(f"Total distinct 13-pawn shapes in interruptions: {len(by_shape)}")

    # Print breakdown by triple file and shape
    S_home = {(0, 1), (5, 4), (5, 6), (7, 6)}
    A_home = {(FILES[y], tuple(sorted([FILES[x], FILES[z]]))) for x, y in S_home for z in range(8) if z not in (x, y)}
    B_home = {(FILES[w], tuple(sorted([FILES[x], FILES[y]]))) for x, y in S_home for w in range(8) if w != x and abs(w - y) == 1}
    HOME_SHAPES = {(t, e[0], e[1]) for t, e in (A_home | B_home)}

    efgh_branches = []
    print("\n=== ALL SHAPES WITH TRIPLE IN {e, f, g, h} ===")
    print(f"{'Shape':<10} {'Source':<15} {'Rows':>6} {'UniqBoard':>9} {'UniqB+T':>8} {'UniqFull':>8} {'j=1':>5} {'j=2':>5} {'Check':>5} {'CapTypes'}")
    for sh in sorted(by_shape, key=lambda k: (k[0] not in "efgh", len(by_shape[k]), k)):
        recs = by_shape[sh]
        if sh[0] not in "efgh":
            continue
        efgh_branches.extend(recs)
        src = "home+int" if sh in HOME_SHAPES else "int-only"
        ub = len({r["board_fen"] for r in recs})
        ubt = len({(r["board_fen"], r["turn"]) for r in recs})
        uf = len({(r["board_fen"], r["turn"], r["castling_mask"]) for r in recs})
        j1 = sum(r["ply_depth"] == 1 for r in recs)
        j2 = sum(r["ply_depth"] == 2 for r in recs)
        chk = sum(r["in_check"] for r in recs)
        ct = Counter((r["ply_depth"], r["cap_piece"], r["vic_piece"], r["first_from"] + r["first_to"]) for r in recs)
        ct_str = ", ".join(f"j{k[0]}:{k[1]}x{k[2]}@{k[3]}({v})" for k, v in ct.most_common(4))
        print(f"{str(sh):<10} {src:<15} {len(recs):>6} {ub:>9} {ubt:>8} {uf:>8} {j1:>5} {j2:>5} {chk:>5}   {ct_str}")

    print(f"\nTOTAL {list('efgh')} branches: {len(efgh_branches)}")
    print(f"Distinct (board_fen) in efgh: {len({r['board_fen'] for r in efgh_branches})}")
    print(f"Distinct (board_fen, turn) in efgh: {len({(r['board_fen'], r['turn']) for r in efgh_branches})}")
    print(f"Distinct (board_fen, turn, castling_mask) in efgh: {len({(r['board_fen'], r['turn'], r['castling_mask']) for r in efgh_branches})}")
    print(f"Any has_ep in efgh: {sum(r['has_ep'] for r in efgh_branches)}")
    print(f"Any is_mate in efgh: {sum(r['is_mate'] for r in efgh_branches)}")

    # Also summarize {a,b,c,d} for sanity
    abcd_shapes = [sh for sh in by_shape if sh[0] in "abcd"]
    abcd_branches = [r for sh in abcd_shapes for r in by_shape[sh]]
    efgh_shapes = [sh for sh in by_shape if sh[0] in "efgh"]
    print(f"\nSanity: efgh shapes={len(efgh_shapes)}, abcd shapes={len(abcd_shapes)}, total={len(by_shape)} (expected 45)")
    print(f"Sanity: efgh branches={len(efgh_branches)}, abcd branches={len(abcd_branches)}")

    out_path = OUT_DIR / "efgh_branches.json"
    out_path.write_text(json.dumps(efgh_branches, indent=1))
    print(f"Saved {len(efgh_branches)} records to {out_path}")

if __name__ == "__main__":
    main()
