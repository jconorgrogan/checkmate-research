"""Independent python-chess replay and exact ledger audit for C3."""
import chess
import csv
import json
from collections import Counter
from pathlib import Path
import struct
import sys

if not __debug__:
    raise RuntimeError("Assertions must be enabled")
out = Path("out")


def records(file):
    with file.open(newline="") as f:
        yield from csv.reader(f, delimiter="\t")


def rows(file):
    with file.open(newline="") as f:
        data = list(csv.DictReader(f, delimiter="\t"))
        assert len(data) == 2
        return {int(r["cr"]): r for r in data}


def fen(b):
    return " ".join(b.fen(en_passant="legal").split()[:4])


def play(p, uci):
    t = p.mirror()
    for token in uci.split():
        m = chess.Move.from_uci(token)
        n = chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion)
        assert p.is_legal(m) and t.is_legal(n), (fen(p), token)
        p.push(m)
        t.push(n)
        assert p.is_valid() and t.is_valid()
        assert fen(p.mirror()) == fen(t) and t.ep_square == p.mirror().ep_square
    return p


def load(f):
    p = chess.Board(f)
    assert p.is_valid() and fen(p) == f, f
    return p


def witnesses():
    games = set()
    loops = set()
    for s, f, moves in records(out / "games.tsv"):
        p = chess.Board()
        p.turn = not int(s)
        assert fen(play(p, moves)) == f
        games.add((int(s), f))
        if p.board_fen() == chess.Board().board_fen() and p.turn == (not int(s)) and not p.ep_square:
            loops.add((int(s), p.castling_rights))
    assert len(loops) == 32
    print("Verified all 32 stripping prefixes and", len(games), "unique endpoints")
    walks = Counter()
    for label, src, uci, dst in records(out / "walks.tsv"):
        assert fen(play(load(src), uci)) == dst
        walks[label] += 1
    cert = Counter()
    for s, kind, parent, child, base, uci in records(out / "certificates.tsv"):
        p = load(parent)
        assert p.turn and p.castling_rights == chess.BB_H1
        assert p.is_castling(chess.Move.from_uci("e1g1"))
        assert fen(play(p, "e1g1")) == child and not p.castling_rights
        assert fen(play(load(base), uci)) == child
        if kind != "exterior":
            assert (int(s), parent) in games and (1 - int(s), base) in games
        cert[kind] += 1
    print("Replayed saturation paths", walks, "and castling certificates", cert)
    return walks, cert


def ledger_audit(controls=False):
    binary, tsv = ("controls.bin", "controls.tsv") if controls else ("exterior.bin", "exterior_castles.tsv")
    oo_rows = records(out / tsv)
    totals = Counter()
    seen = set()
    block = struct.Struct("<5Q")
    prior = -1
    with (out / binary).open("rb") as f:
        while raw := f.read(block.size * 8192):
            for a, b, c, w, flags in block.iter_unpack(raw):
                ep = (flags & 255) - 1
                s, castle, mate, depth = (flags >> 8) & 1, (flags >> 9) & 1, (flags >> 10) & 1, flags >> 11
                assert prior <= depth <= prior + 1 and -1 <= ep < 64
                prior = depth
                turn = int(not (w & chess.BB_E1))
                white = w | chess.BB_E1
                occ = a | b | c
                black = occ ^ white
                kings = b & c
                rooks = c & ~(a | b)
                assert not (a & b & c or white & ~occ)
                assert kings & white == chess.BB_E1 and (kings & black).bit_count() == 1
                assert rooks & white & chess.BB_H1
                key = block.pack(a, b, c, w, ep+1+(256*s if controls else 0))
                assert key not in seen
                index = len(seen)
                seen.add(key)
                totals[s, turn ^ s] += 1
                totals[s, "castle"] += castle
                totals[s, "mate"] += mate
                totals["ep"] += ep >= 0
                p = chess.Board(None)
                p.pawns = a & ~(b | c)
                p.knights = b & ~(a | c)
                p.bishops = a & b
                p.rooks = rooks
                p.queens = a & c
                p.kings = kings
                p.occupied = occ
                p.occupied_co[chess.WHITE] = white
                p.occupied_co[chess.BLACK] = black
                p.turn = not turn
                p.castling_rights = chess.BB_H1
                p.ep_square = None if ep < 0 else ep
                assert p.is_valid() and p.has_legal_en_passant() == (ep >= 0), fen(p)
                assert p.is_checkmate() == bool(mate)
                assert bool(any(p.generate_castling_moves())) == bool(castle)
                if castle or mate or ep >= 0 or controls or index % 2048 == 0:
                    t = p.mirror()
                    assert t.castling_rights == chess.BB_H8 and t.is_valid()
                    assert t.is_checkmate() == bool(mate)
                    assert bool(any(t.generate_castling_moves())) == bool(castle)
                    totals["mirror"] += 1
                if castle:
                    i, mask, uci, src, target = next(oo_rows)
                    assert int(i) == index and int(mask) == (4 if s else 1)
                    assert uci == ("e8g8" if s else "e1g1")
                    actual = t if s else p
                    assert fen(actual) == src
                    actual.push_uci(uci)
                    assert not actual.castling_rights and fen(actual) == target
    assert next(oo_rows, None) is None
    totals["count"], totals["depth"] = len(seen), prior
    if controls:
        assert totals["count"] == 8 and totals["ep"] == 2
        for s in (0, 1):
            assert totals[s, "castle"] == 2 and totals[s, "mate"] == 1
    return totals


def verify():
    mode = sys.argv[1] if len(sys.argv) == 2 else "full"
    assert mode in ("full", "smoke", "core")
    with (out / "status.tsv").open() as f:
        (status,) = csv.DictReader(f, delimiter="\t")
    assert status.pop("mode") == mode
    d = {k: int(v) for k, v in status.items()}
    assert d["queries"] == d["expanded"] + d["open"] + d["paired"]
    assert d["direct"] + d["edges"] == d["queries"] + d["filtered"] + d["duplicates"]
    assert d["singles"] >= d["direct"]
    assert d["retries"] >= d["detours"]
    assert sum(1 for _ in records(out / "open.tsv")) == d["open"] + d["twins"]
    assert sum(1 for _ in records(out / "mates.tsv")) == d["mates"]
    ledger_audit(True)
    walks, cert = witnesses()
    print("Checked ledger controls, including both castle directions, legal EP and checkmate")
    assert not (d["open"] or d["hard"] or d["mates"] or d["twins"]), d
    if mode == "smoke":
        assert (d["layers"], d["jobs"], d["products"]) == (1, 11, 43428528)
        assert walks["king"] and d["singles"] == d["paired"] == d["direct"] == 2
        assert not ledger_audit()["count"] and d["expanded"] == 0
        print("First fringe smoke passed", d)
        return
    ref = rows(Path(__file__).with_name("reference.tsv"))
    core = rows(out / "core.tsv")
    assert set(ref) == set(core) == {1, 4}
    for mask, vals in core.items():
        for part in ["v4", "patch", "core"]:
            for key in "WBT":
                k = part + "_" + key
                assert vals[k] == ref[mask][k], (mask, k, vals[k], ref[mask][k])
        assert int(vals["mates"]) == 0
        assert int(vals["castles"]) == {1: 410680485, 4: 410681658}[mask]
    assert all(cert[k] for k in ("wait", "knight", "retro"))
    pending = Counter()
    seen = set()
    for s, zone, src in records(out / "castle_open.tsv"):
        assert zone == "core" and s in ("0", "1") and src not in seen
        seen.add(src)
        p = load(src)
        assert p.is_legal(chess.Move.from_uci("e1g1"))
        assert p.mirror().is_legal(chess.Move.from_uci("e8g8"))
        pending[int(s)] += 1
    assert pending == {0: 1718, 1: 1720}
    print("Matched A7 Core strata and checked all 3438 outstanding Core castles")
    if mode == "core":
        return
    assert (d["layers"], d["jobs"], d["products"]) == (66, 178736, 190576070340)
    assert walks["king"]
    totals = ledger_audit()
    assert d["expanded"] == totals["count"] and totals["depth"] == d["depth"]
    result = rows(out / "summary.tsv")
    assert set(result) == {1, 4}
    final = {}
    for mask, row in result.items():
        r = {k: int(v) for k, v in row.items()}
        s = int(mask == 4)
        for t, symbol in enumerate("WB"):
            assert r["ext_"+symbol] == totals[s, t]
            assert r["core_"+symbol] == int(core[mask]["core_"+symbol])
            assert r[symbol] == r["core_"+symbol] + r["ext_"+symbol]
        assert r["T"] == r["W"] + r["B"]
        assert r["core_castles"] == int(core[mask]["castles"])
        assert r["core_castle_open"] == pending[s]
        assert r["core_paired"] + pending[s] == r["core_castles"]
        assert r["ext_castles"] == totals[s, "castle"]
        assert r["mates"] == int(core[mask]["mates"]) + totals[s, "mate"] == 0
        assert r["active_ep_both"] == totals["ep"]
        assert r["open"] == r["hard"] == r["twin_flags_both"] == 0
        final[mask] = r
    summary = dict(chess=chess.__version__, fixed_mask_closed=True, no_prior_castle=final,
                   fixed_mask_pair_parity=sum(r["T"] for r in final.values()) % 2,
                   incoming_castles="C5/C6 pending", outgoing_castles="C4 pending",
                   full_standard_parity=None, raw_total=None, status=d,
                   mirror_checks=totals["mirror"], replayed_castles=dict(cert), replayed_walks=dict(walks))
    (out / "result.json.tmp").write_text(json.dumps(summary, indent=2) + "\n")
    (out / "result.json.tmp").replace(out / "result.json")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    verify()
