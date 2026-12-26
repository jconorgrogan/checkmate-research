"""Independent chess legality, rights, mirror, EP and ledger checks."""
import csv
import json
import sys
from collections import Counter
from pathlib import Path

import chess

def release_gate():
    if not __debug__ or chess.__version__ != "2.1.0":
        raise RuntimeError(f"Release requires assertions and chess 2.1.0. Found {chess.__version__}")
D = Path("results")
A = chess.parse_square
Q = chess.BB_A1
OOO = chess.Move.from_uci("e1c1")
BLACK_OOO = chess.Move.from_uci("e8c8")


def castle_endpoint(b):
    """Test the two orientations independently, including check and transit."""
    t = b.mirror()
    assert b.castling_rights == Q and t.castling_rights == chess.BB_A8
    assert not b.is_checkmate() and not t.is_checkmate()
    assert b.is_legal(OOO) == t.is_legal(BLACK_OOO)
    if not b.is_legal(OOO):
        return None
    b = b.copy(stack=False)
    b.push(OOO)
    t.push(BLACK_OOO)
    assert not (b.castling_rights or t.castling_rights)
    assert b.ep_square is t.ep_square is None and key(b.mirror()) == key(t)
    return key(b)


def key(b, ep="legal"):
    return " ".join(b.fen(en_passant=ep).split()[:4])


def parse(f):
    b = chess.Board(f + " 0 1")
    assert b.is_valid() and key(b) == f, f
    return b


def play(b, token):
    m = chess.Move.from_uci(token)
    assert b.is_legal(m), (b.fen(), token)
    b.push(m)


def strip(starter, mask):
    b = chess.Board()
    b.turn = not starter
    home = b.board_fen()
    for i in range(4):
        if (mask >> i) & 1:
            continue
        color, wing = divmod(i, 2)
        knight, jump, rook, near = ("b1", "c3", "a1", "b1") if wing else ("g1", "f3", "h1", "g1")

        def sq(s, p):
            return chess.square_name(A(s) ^ (56 * p))

        before = b.castling_rights
        for k in range(4):
            for turn in (starter, 1-starter):
                a, z = ((knight, jump), (rook, near), (near, rook), (jump, knight))[k] if turn == color else (
                    (jump, knight) if k % 2 else (knight, jump))
                play(b, sq(a, turn) + sq(z, turn))
        assert b.castling_rights == before ^ (1 << A(sq(rook, color)))
        assert b.board_fen() == home and b.turn == (not starter) and b.ep_square is None
    return b


def smoke():
    for s in (0, 1):
        for mask in range(16):
            b = strip(s, mask)
            assert b.castling_xfen() == ("".join(x for i, x in enumerate("KQkq") if mask >> i & 1) or "-")
        # An actual super-mask castle. Projecting away its used right
        # before the move is illegal. Surviving spare rights may be erased.
        full, partial, reduced = (strip(s, m) for m in (15, 6, 2))
        line = (["g1f3"] if not s else []) + "e7e6 b1c3 f8e7 c3b1 g8f6 b1c3".split()
        for b in (full, partial, reduced):
            for token in line:
                play(b, token)
        m = chess.Move.from_uci("e8g8")
        assert full.is_legal(m) and partial.is_legal(m) and not reduced.is_legal(m)
        partial.push(m)
        assert partial.castling_rights == Q
        # Quiet promotion on every free corner, both orientations.
        for dest in ("a8", "h8", "h1"):
            p = chess.Board(None)
            p.set_piece_at(chess.E1, chess.Piece(chess.KING, True))
            p.set_piece_at(chess.A1, chess.Piece(chess.ROOK, True))
            p.set_piece_at(chess.E8, chess.Piece(chess.KING, False))
            p.castling_rights = Q
            p.turn = dest.endswith("8")
            j = A(dest)
            i = j + (-8 if p.turn else 8)
            p.set_piece_at(i, chess.Piece(chess.PAWN, p.turn))
            m = chess.Move(i, j, promotion=chess.KNIGHT)
            assert p.is_valid() and p.is_legal(m)
            t = p.mirror()
            t.push(chess.Move(i ^ 56, j ^ 56, promotion=chess.KNIGHT))
            p.push(m)
            assert key(t) == key(p.mirror())
    # Open, blocked, in check, through check and into check.
    for rank, back, legal in [("7k", "R3K3", True), ("7k", "R1B1K3", False),
                              ("4r2k", "R3K3", False), ("3r3k", "R3K3", False),
                              ("2r4k", "R3K3", False)]:
        b = parse(f"{rank}/8/8/8/8/8/8/{back} w Q -")
        assert (castle_endpoint(b) is not None) == legal
    # Positive control. The bishop returns in three or four plies.
    # game() independently replays the reflected q histories as well.
    ends = set()
    for s, line in enumerate((
        "d2d4 e7e6 c1f4 f8e7 d1d2 e7d6 b1c3 d6f8",
        "e7e6 d2d4 f8e7 c1f4 e7d6 d1d2 d6e7 b1c3 e7f8",
    )):
        end = castle_endpoint(game(s, line))
        assert end and key(game(s, line + " e1c1")) == end
        ends.add(end)
    assert len(ends) == 1
    print("Dual P0 landing control passed")
    print("White and Black O-O-O transit, destination and blocker controls passed")
    print("Both starters, all 16 masks, castle projection control and free-corner promotions passed")


def rows(name):
    with (D / (name + ".tsv")).open() as f:
        yield from csv.reader(f, delimiter="\t")


def game(s, text):
    b = strip(s, 2)
    t = strip(1-s, 8)
    for token in text.split():
        m = chess.Move.from_uci(token)
        play(b, token)
        play(t, chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion).uci())
        assert key(b.mirror(), "fen") == key(t, "fen")
    return b


def phase(b):
    assert b.castling_rights == Q and b.ep_square is None
    assert b.pawns.bit_count() == 16 and b.rooks.bit_count() == b.bishops.bit_count() == 4
    assert b.bishops & chess.BB_C1 and b.king(False) in (chess.D8, chess.E8)
    p = int(not b.turn) + int(b.king(False) == chess.D8)
    p += (b.knights & chess.BB_LIGHT_SQUARES).bit_count()
    p += (b.rooks & ~chess.BB_CORNERS).bit_count()
    p += (b.pawns & (chess.BB_RANK_3 | chess.BB_RANK_6)).bit_count()
    p += int(bool(b.pawns & chess.BB_B3)) + int(bool(b.pawns & chess.BB_G6))
    return p % 2


def count(a):
    return dict(WTM=a[0], BTM=a[1], total=sum(a), parity=sum(a) % 2)


def main():
    raw, done, frames, unresolved, seconds = (D / "status.txt").read_text().split()
    assert done == frames == "1264" and raw in ("0", "1") and int(unresolved) == 0
    profile = list(rows("profile"))[1:]
    assert sorted(int(row[0]) for row in profile) == list(range(1264))
    assert not list(rows("open"))
    cells = {k: list(map(int, v)) for k, *v in rows("counts")}
    assert cells["core/I"] == [592626757, 611153286, 611155528, 592624264]
    assert cells["core/H4"] == [450949, 503799, 503801, 450971]
    core = [sum(t) for t in zip(cells["core/I"], cells["core/H4"])]
    assert core == [593077706, 611657085, 611659329, 593075235]
    assert cells["blocked_by_c_bishop"] == core
    assert sum(int(row[2]) for row in profile) == sum(core)
    for row in profile:
        fixed = chess.Board(row[-1] + " 0 1")
        assert fixed.piece_at(chess.C1) == chess.Piece(chess.BISHOP, True)
        assert fixed.mirror().piece_at(chess.C8) == chess.Piece(chess.BISHOP, False)
    assert [sum(core[i:i+2]) for i in (0, 2)] == [1204734791, 1204734564]
    assert not any(cells.get("mate", [])) and not any(cells["exit/X3b_EP"])
    assert [sum(cells["seals/"+str(k)][i] for k in range(4)) for i in range(4)] == core
    for tag, f in rows("controls"):
        b = parse(f)
        if tag.startswith("core_"):
            assert phase(b) == int(tag.split("_")[1]) and not b.is_legal(OOO) and not b.mirror().is_legal(BLACK_OOO)
    boundary = {k: list(map(int, v)) for k,*v in rows("boundary_counts")}
    doubles = [0]*4
    live = [0]*4
    ledgers = {}
    ready = {}
    nums = {}
    for name in ("exterior", "plus", "minus"):
        ledger = {}
        nums[name] = [0] * 4
        for starter, d, label, f, source, move in rows(name):
            s = int(starter)
            assert f not in ledger
            ledger[f] = s, int(d), label, source, move
        ledgers[name] = ledger
        for f, (s, d, label, source, move) in ledger.items():
            b = parse(source)
            if d:
                p = ledgers["exterior"][source]
                assert p[0] == s and p[1]+1 == d
            else:
                assert phase(b) == s
            play(b, move)
            assert key(b) == f and b.castling_rights == Q
            nums[name][2*s + (s ^ int(not b.turn))] += 1
            if name == "exterior":
                end = castle_endpoint(b)
                if end is not None:
                    ready[f] = s, end
                if int(raw):
                    # Check raw-only arrivals even where the effective
                    # endpoint is paired and absent from the exterior.
                    for m in list(b.generate_legal_moves(from_mask=b.pawns)):
                        if abs(m.from_square - m.to_square) != 16:
                            continue
                        b.push(m)
                        idx = 2*s + (s ^ int(not b.turn))
                        assert b.ep_square is not None and castle_endpoint(b) is None
                        doubles[idx] += 1
                        live[idx] += int(b.has_legal_en_passant())
                        b.pop()
            elif name == "plus":
                assert castle_endpoint(b) is None
                assert f not in ledgers["exterior"] and b.ep_square is None
            else:
                assert f in ledgers["exterior"] and b.ep_square is not None and not b.has_legal_en_passant()
    assert {f for f, v in ledgers["exterior"].items() if v[1] == 0} == {r[3] for r in rows("boundary")}
    assert [sum(v[i] for k,v in cells.items() if k.startswith("outside/")) for i in range(4)] == nums["exterior"]
    if int(raw):
        assert [a+b for a,b in zip(boundary["raw_double"],doubles)] == cells["raw_double"]
        assert live == cells.get("live_double", [0]*4)
    for s, f, moves in rows("games"):
        assert key(game(int(s), moves)) == f
    paired = Counter()
    for s, f, end, line, alt in rows("castles"):
        s = int(s)
        assert ready.pop(f) == (s, end)
        prefix, last = line.rsplit(None, 1) if len(line.split()) > 1 else ("", line.strip())
        assert last == "e1c1" and alt.strip()
        source = game(s, prefix)
        assert key(source) == f and castle_endpoint(source) == end
        land = game(1-s, alt)
        assert not land.castling_rights and key(land) == end
        # game() checks every ply of the reflected history too.
        assert key(land.mirror()) == key(parse(end).mirror())
        paired[s] += 1
    assert not ready
    assert cells.get("castle", [0]*4) == [paired[0], 0, 0, paired[1]]
    report = {"scope": "Fixed-mask closure. Full upper bound requires paired incoming Qk/Qq castles and reflections.",
              "python_chess": chess.__version__, "frames": int(done), "seconds_cpp": float(seconds), "open": 0, "mates": 0}
    if int(raw):
        report["exterior_double_pushes"] = sum(doubles)
        report["exterior_live_ep"] = sum(live)
        report["plus"] = nums["plus"]
        report["minus"] = nums["minus"]
    for s, name in enumerate(("Q","q")):
        ids = range(2*s, 2*s+2)
        legal = [core[i] + nums["exterior"][i] for i in ids]
        row = {"legal": count(legal), "core": count(core[2*s:2*s+2]),
               "outer": count(nums["exterior"][2*s:2*s+2]), "castling_ready": paired[s],
               "core_castles": 0, "castle_paired": paired[s], "castle_open": 0}
        if int(raw):
            assert "raw_source_review" not in cells
            row["raw"] = count([legal[i%2] + cells["raw_double"][i] - cells.get("live_double", [0]*4)[i]
                                + nums["plus"][i] - nums["minus"][i] for i in ids])
        report[name] = row
    for mode in ("legal","raw") if int(raw) else ("legal",):
        report[mode+"_pair_parity"] = (report["Q"][mode]["total"] + report["q"][mode]["total"]) % 2
    text = json.dumps(report, indent=2)
    return text


if __name__ == "__main__":
    release_gate()
    smoke()
    if "--early" not in sys.argv:
        summary = main()
        (D / "summary.json").write_text(summary+"\n")
        print(summary)
