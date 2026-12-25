from pathlib import Path
from collections import Counter
import chess as c

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
FILTER_LOG = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/pawn31/filter.log')
WORK = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
H = [56, 63, 0, 7]

# Generate holes in WORK from filter.log (same as Checkmate-47/exchange.py)
with open(WORK / 'holes', 'w') as out:
    for line in FILTER_LOG.read_text().splitlines()[2:]:
        t, x, y, fen = line.split()
        b = c.Board(fen + ' w - - 0 1')
        u = int(b.knights & b.occupied_co[c.BLACK])
        v = int(b.knights & b.occupied_co[c.WHITE])
        print(t, c.parse_square(x), c.parse_square(y), u, v, file=out)
print("Wrote holes")
