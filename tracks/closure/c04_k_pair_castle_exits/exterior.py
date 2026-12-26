"""Construct normalized dual games for C3's five-column native ledger."""
import hashlib
import json
import subprocess
import sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from itertools import chain
from pathlib import Path

import chess

HERE = Path(__file__).resolve().parent
C3 = HERE.parent / "c03_k_pair_exact/out"
CERT_HASH = "990a7858a7f781cec35fa7a69f5a8c82f2a8a8b16735e5f719ea9599c2586197"


def fen(b):
    return " ".join(b.fen(en_passant="legal").split()[:4])


def ledger():
    rows = []
    with (C3 / "exterior_castles.tsv").open() as f:
        for n, line in enumerate(f, 1):
            ident, cr, move, p, z = line.rstrip("\n").split("\t")
            assert (cr, move) in (("1", "e1g1"), ("4", "e8g8"))
            s = int(cr == "4")
            board = chess.Board(p)
            assert board.is_valid() and fen(board) == p
            assert board.castling_rights == (chess.BB_H8 if s else chess.BB_H1)
            a = fen(board.mirror()) if s else p
            board.push_uci(move)
            assert board.is_valid() and not board.castling_rights and fen(board) == z
            b = fen(board.mirror()) if s else z
            rows.append((n, int(ident), s, move, p, z, a, b))
    assert len(rows) == 79804
    assert Counter(r[2] for r in rows) == {0: 39902, 1: 39902}
    for column in (1, 4, 5, 6, 7):
        assert len({r[column] for r in rows}) == len(rows)
    return rows


def solve(items, budget, size=2500):
    # Cache sharing within a process changes path selection, so keep batches fixed.
    def run(batch):
        data = "".join(f"{s}\t{parent}\n" for s, parent in batch)
        result = subprocess.run([str(HERE / "exterior_solver"), str(budget)],
                                input=data, text=True, capture_output=True, check=True)
        replies = [line.split("\t") for line in result.stdout.splitlines()]
        assert len(replies) == len(batch)
        return replies

    batches = (items[i:i+size] for i in range(0, len(items), size))
    with ThreadPoolExecutor(6) as pool:
        return list(chain.from_iterable(pool.map(run, batches)))


def delay_return(rows, answers):
    """Move the last Kg1 past an even suffix of an earlier castling opportunity."""
    candidates = defaultdict(list)
    for i, (row, answer) in enumerate(zip(rows, answers, strict=True)):
        if answer[0] != "open":
            continue
        s = row[2]
        b = chess.Board()
        b.turn = not s
        direct = answer[3+s].split()
        for j, u in enumerate(direct[:-1]):
            if j >= 24 and b.turn and any(b.generate_castling_moves()):
                candidates[s, fen(b)].append((i, direct[j:-1]))
            b.push_uci(u)
    results = solve(list(candidates), 5000)
    for ((s, _), cases), out in zip(candidates.items(), results, strict=True):
        alt = out[4-s].split()
        if not alt:
            continue
        for i, tail in cases:
            if answers[i][0] != "open":
                continue
            b = chess.Board()
            b.turn = bool(s)
            for u in alt[:-1]:
                b.push_uci(u)
            try:
                for u in tail + alt[-1:]:
                    b.push_uci(u)
            except ValueError:
                continue
            if fen(b) == rows[i][-1]:
                assert alt[-1] == "h1g1" and len(tail) % 2 == 0
                answers[i][4-s] = " ".join(alt[:-1] + tail + alt[-1:])
                answers[i][:2] = ["delayed-return", str(len(tail))]


def main():
    if not __debug__:
        sys.exit("Assertions required")
    rows = ledger()
    print("Verified native O-O and exact targets for", len(rows), "unique rows")
    items = [(r[2], r[6]) for r in rows]
    answers = solve(items, 300)
    print("300", Counter(a[0] for a in answers))
    for budget in (7000, 40000):
        idx = [i for i, a in enumerate(answers) if a[0] == "no-parent"]
        if idx:
            recovered = solve([items[i] for i in idx], budget, 128)
            for i, a in zip(idx, recovered, strict=True):
                answers[i] = a
            print(budget, Counter(a[0] for a in answers))
    delay_return(rows, answers)
    print("final", Counter(a[0] for a in answers))
    dest = HERE / "exterior_certificates.jsonl"
    tmp = dest.with_suffix(".jsonl.part")
    with tmp.open("w") as out:
        for row, answer in zip(rows, answers, strict=True):
            n, i, s, m, p, z, _, _ = row
            method, t, j, w, h = answer
            assert int(j) == s and w and h, (n, i, method)
            record = dict(row=n, id=i, cr=4 if s else 1, move=m, parent=p, target=z,
                          starter=s, strategy=method, inserted_plies=int(t), white=w, black=h)
            print(json.dumps(record, separators=(",", ":")), file=out)
    digest = hashlib.sha256(tmp.read_bytes()).hexdigest()
    print(dest.name, digest)
    assert digest == CERT_HASH
    tmp.replace(dest)


if __name__ == "__main__":
    main()
