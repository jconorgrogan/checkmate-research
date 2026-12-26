from pathlib import Path
from collections import Counter
import csv,hashlib,struct
import chess as C
from verify_branches import rows,key,play,O
from verify_ledger import summary
assert __debug__
# A single legal castling destination is insufficient if the transit square is attacked.
for arr,accepted in [('k7',True),('k3r3',False),('k4r2',False),('k5r1',False)]:
    b=C.Board(arr+'/8/8/8/8/8/8/4K2R w K - 0 1')
    assert b.is_valid() and b.is_legal(C.Move.from_uci('e1g1'))==accepted
    assert b.mirror().is_legal(C.Move.from_uci('e8g8'))==accepted
p=C.Board('7k/8/8/8/8/8/8/R3K3 w Q - 0 1')
assert p.is_legal(C.Move.from_uci('e1c1'))
assert p.mirror().is_legal(C.Move.from_uci('e8c8'))
p.castling_rights=0
assert not p.is_legal(C.Move.from_uci('e1c1'))
for file,legal in [('k3r3',False),('k7',True)]:
    p=C.Board(file+'/3p4/8/4P3/8/8/8/4K3 b - - 0 1')
    q=play(p,'d7d5')
    assert q.has_pseudo_legal_en_passant() and q.has_legal_en_passant()==legal
    assert q.ep_square==C.D6 and q.mirror().ep_square==C.D3
    assert key(q).endswith('d6' if legal else '-')
    if legal:assert play(q,'e5d6').piece_at(C.D5) is None
print('python-chess',C.__version__,'castling through check, missing rights, EP pin and legal capture, both orientations PASS')
s=summary('summary.tsv')
for c,label in [(9,'Kq'),(6,'Qk')]:
    h=Counter()
    for r in rows(label+'.tsv'):
        m=r['uci']
        if m[0]==m[2] and m[1:4:2] in ('24','75'):
            assert r['fen'].split()[-1]!='-'
            h[r['fen'].split()[-1]]+=1
    assert sum(h.values())==s[c,'active'][2]==640
    print(label,'all empty-EP sparse rows have non-double witnesses. Active targets',sorted(h.items()))
for group in ('core','LEGAL','RAW'):
    w,b,total=(s[9,group][i]+s[6,group][i] for i in range(3))
    assert w+b==total
    print(group,'union WTM',w,'BTM',b,'total',total,'parity',total%2)
assert not (O/'open.tsv').stat().st_size
for name in ('verify.log','verify_branches.log','integrity.log'):
    assert (O/name).read_text().strip().endswith('failures=0')
print('consolidated C1 closure open=0 mates=0 failures=0')
