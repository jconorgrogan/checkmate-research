import chess
from pathlib import Path
cases = Path('six.txt').read_text().splitlines()
rows = Path('proofs.tsv').read_text().splitlines()
assert len(rows) == len(cases) == 6
for i, (case, row) in enumerate(zip(cases, rows), 1):
    s, target = case.split(' ', 1)
    source, mask, line, end = row.split('\t')
    assert mask == '3' and end == target
    board = chess.Board(source)
    assert board.is_valid()
    for move in line.split():
        m = chess.Move.from_uci(move)
        assert m in board.legal_moves
        board.push(m)
        assert board.is_valid()
    assert ' '.join(board.fen().split()[:4]) == target
    print(i, len(line.split()), 'plies verified')
