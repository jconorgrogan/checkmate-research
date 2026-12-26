"""Compare the partial S1 completion log using geometry, not sort ties."""
import csv
import re
import sys
from collections import Counter
from pathlib import Path
import chess

here = Path(__file__).resolve().parent
s1 = here.parents[1] / 'phase5/s01_q_pair/results_partial'
run = Path(sys.argv[1])
# Inferred matching order on the Mac. The original log omits IDs.
# Rows with timeouts are keyed directly by source geometry.
ids = [1,3,2,0,4,6,5,13,14,7,15,17]
with (run/'profile.tsv').open() as f:
    by_id = {int(row['i']):row for row in csv.DictReader(f, delimiter='\t')}
source_frames = {by_id[i]['fen'].split()[0]: i for i in ids}
assert len(source_frames) == 12
pending = Counter()
if (run/"boundary.tsv").exists():
    with (run/"boundary.tsv").open() as f:
        boundary = {r[3] for r in csv.reader(f,delimiter="\t")}
with (s1/'deferred.tsv').open() as f:
    for reason, s, depth, tag, src, move, dst in csv.reader(f, delimiter='\t'):
        b = chess.Board(src+' 0 1')
        assert reason=='node_limit' and depth=='0' and b.is_valid()
        p = b.copy()
        for j in chess.scan_forward(b.knights | b.kings | b.rooks):
            p.remove_piece_at(j)
        i = source_frames[p.board_fen()]
        pending[i] += 1
        b.push_uci(move)
        assert ' '.join(b.fen().split()[:4])==dst
        if (run/'boundary.tsv').exists():
            assert dst not in boundary
log=(s1/'run.txt').read_text()
old = re.findall(r'^\d+/1264 roots (\d+) (\d+) deferred (\d+)',log,re.M)
q1=q2=n=t=0
for i,counts in zip(ids,old,strict=True):
    r=by_id[i]
    assert int(r['gaps'])==0
    q1+=int(r['Q'])
    q2+=int(r['q'])
    n+=pending[i]
    t+=int(r['states'])
    assert (q1,q2,n)==tuple(map(int,counts)),(i,counts,q1,q2,n)
    print(i,q1,q2,n,r['fen'])
assert (q1,q2,n)==(567,567,44)
print('Inferred 12-frame match',t,'states, 567/567 roots, 44 S1 moves replayed, 0 pending in matching frames')
