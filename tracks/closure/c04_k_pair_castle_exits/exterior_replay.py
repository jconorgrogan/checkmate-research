"""Independent full replay of the C3 five-column ledger against C4's JSONL."""
import hashlib
import json
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from pathlib import Path

import chess

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent / "c03_k_pair_exact/out/exterior_castles.tsv"
CERTS = HERE / "exterior_certificates.jsonl"
LOG = HERE / "exterior_replay.log"
EXPECTED = "6de41c1b75f32422bfa06250596bba3836de4ebd0a565ffbf2250bd0c507ec64"


def key(b):
    return " ".join(b.fen(en_passant="legal").split()[:4])


@lru_cache(None)
def move(u, flip):
    m = chess.Move.from_uci(u)
    return chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion) if flip else m


def rep(b):
    return (b.pawns, b.knights, b.bishops, b.rooks, b.queens, b.kings,
            b.occupied_co[chess.WHITE], b.turn, b.castling_rights,
            b.ep_square if b.has_legal_en_passant() else None)


def play(seq, starter, s, flip, p, z):
    tokens = seq.split()
    assert 0 < len(tokens) < 150
    b = chess.Board()
    b.turn = (starter == 0) ^ flip
    counts = Counter([rep(b)])
    castle = 0
    for j, u in enumerate(tokens):
        m = move(u, flip)
        assert b.is_legal(m), (j, u, key(b))
        if starter == s and j == len(tokens)-1:
            assert key(b) == p and u == "e1g1" and b.is_kingside_castling(m)
        if b.is_castling(m):
            assert b.is_kingside_castling(m) and u == "e1g1"
            castle += 1
        b.push(m)
        assert b.is_valid() and not b.is_insufficient_material()
        k = rep(b)
        counts[k] += 1
        assert counts[k] < 5
    assert castle == 1 and key(b) == z and b.ep_square is None and not b.castling_rights
    assert not b.is_checkmate()
    return len(tokens), max(counts.values())


def check(line, d):
    ident, cr, m, p, z = line.split("\t")
    assert (int(ident), int(cr), m, p, z) == (d["id"], d["cr"], d["move"], d["parent"], d["target"])
    assert (cr, m) in [("1", "e1g1"), ("4", "e8g8")]
    s = int(cr == "4")
    assert s == d["starter"]
    a, b = chess.Board(p), chess.Board(z)
    assert key(a) == p and a.is_valid() and a.turn == bool(1-s)
    assert a.castling_rights == (chess.BB_H8 if s else chess.BB_H1)
    assert key(b) == z and b.is_valid() and not b.castling_rights and not b.is_checkmate()
    np, nz = (key(a.mirror()), key(b.mirror())) if s else (p, z)
    for src, dst, u in [(p, z, m), (np, nz, "e1g1")]:
        t = chess.Board(src)
        c = move(u, False)
        assert t.is_valid() and t.is_legal(c) and t.is_kingside_castling(c)
        t.push(c)
        assert t.is_valid() and not t.castling_rights and t.ep_square is None and key(t) == dst

    # Check where the extra moves sit relative to the six white circuit moves.
    alt = d["white" if s else "black"].split()
    tail = d["inserted_plies"]
    assert 0 <= tail <= len(alt)-12 and tail % 2 == 0
    if d["strategy"] == "delayed-return":
        assert 4 <= tail <= 38
        loop = alt[-12-tail:-1-tail] + alt[-1:]
    else:
        assert d["strategy"] == "exterior-loop" and tail in (0, 2)
        loop = alt[-12-tail:len(alt)-tail]
    assert loop[1::2] == "e1g1 g1h1 f1e1 e1g1 g1f1 h1g1".split()
    assert loop[::2] == [loop[0], loop[0][2:]+loop[0][:2]] * 3
    lens = []
    mx = 0
    for starter, seq in enumerate([d["white"], d["black"]]):
        size, n = play(seq, starter, s, False, np, nz)
        lens.append(size)
        mx = max(mx, n)
        if s:
            assert play(seq, starter, s, True, p, z) == (size, n)
    return lens, mx


def worker():
    for raw in sys.stdin:
        n, line, record = json.loads(raw)
        try:
            d = json.loads(record)
            assert d["row"] == n
            lens, mx = check(line, d)
            print(n, "PASS", d["id"], d["cr"], d["strategy"], d["inserted_plies"], *lens, mx)
        except Exception as e:
            print(n, "FAIL", repr(e))


def audit(lines, records, log):
    def verify(group):
        data = "".join(json.dumps([n, lines[n-1], records[n-1]])+"\n" for n in group)
        return subprocess.run([sys.executable, "-B", __file__, "--worker"], input=data,
                              text=True, capture_output=True, check=True).stdout

    assert len(lines) == len(records) == 79804
    tally = Counter()
    games = plies = extra = mirrored = maxlen = repeat = failed = checked = 0
    log("python="+sys.version.split()[0]+" chess="+chess.__version__+" assertions=on")
    log("row status id cr strategy inserted_plies white_plies black_plies max_repetition")
    groups = [range(i, min(i+1000, len(lines)+1)) for i in range(1, len(lines)+1, 1000)]
    with ThreadPoolExecutor(8) as pool:
        for batch in pool.map(verify, groups):
            for line in batch.splitlines():
                checked += 1
                log(line)
                if " FAIL " in line:
                    failed += 1
                    continue
                n, status, ident, cr, kind, tail, w, b, mx = line.split()
                assert int(n) == checked and status == "PASS"
                tally[cr, kind] += 1
                tally[cr, kind, int(tail)] += 1
                games += 2
                plies += int(w)+int(b)
                if cr == "4":
                    extra += 2
                    mirrored += int(w)+int(b)
                maxlen = max(maxlen, int(w), int(b))
                repeat = max(repeat, int(mx))
            if checked % 10000 == 0:
                print("replayed", checked, "failures", failed, flush=True)
    for cr in ("1", "4"):
        log(f"cr={cr} loop0={tally[cr,'exterior-loop',0]} loop2={tally[cr,'exterior-loop',2]} delayed={tally[cr,'delayed-return']} paired={tally[cr,'exterior-loop']+tally[cr,'delayed-return']}")
    log(f"normalized_games={games} normalized_plies={plies} additional_native_k_games={extra} native_k_plies={mirrored}")
    log(f"max_plies={maxlen} max_repetition={repeat} rows={checked} passed={games//2} failures={failed}")
    assert checked == 79804 and failed == 0 and games == 159608 and extra == 79804
    log("PASS exterior paired=79804 open=0 failures=0 mates=0 genuine_vampires=0")


def main():
    lines = SOURCE.read_text().splitlines()
    for col in (0, 3, 4):
        assert len({line.split("\t")[col] for line in lines}) == len(lines)
    cert = CERTS.read_bytes()
    print(CERTS.name, hashlib.sha256(cert).hexdigest())
    tmp = LOG.with_suffix(".log.part")
    with tmp.open("w") as out:
        def log(line):
            print(line, file=out)
            if " PASS " not in line:
                print(line, flush=True)
        audit(lines, cert.decode().splitlines(), log)
    digest = hashlib.sha256(tmp.read_bytes()).hexdigest()
    print(LOG.name, digest)
    assert digest == EXPECTED
    tmp.replace(LOG)


if __name__ == "__main__":
    if not __debug__:
        sys.exit("Assertions required")
    if sys.argv[1:] == ["--worker"]:
        worker()
    else:
        main()
