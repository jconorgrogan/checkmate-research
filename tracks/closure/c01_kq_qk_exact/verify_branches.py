"""Independent legal-move and reflection checks on the previously open frontier."""
import csv
from collections import Counter, defaultdict
from pathlib import Path
import chess as C
O=Path('out')
def rows(name):
    with (O/name).open() as f:
        yield from csv.DictReader(f,delimiter='\t')
def key(p):return ' '.join(p.fen(en_passant='legal').split()[:4])
def play(p,u):
    m=C.Move.from_uci(u)
    assert m in p.legal_moves
    q=p.copy(stack=False);q.push(m)
    r=p.mirror()
    z=C.Move(m.from_square^56,m.to_square^56,m.promotion)
    assert z in r.legal_moves
    r.push(z)
    assert key(q.mirror())==key(r) and key(r.mirror())==key(q)
    return q
def main():
    assert __debug__
    print('python-chess',C.__version__)
    old={(d,b,fen) for d,b,n,fen in csv.reader(open('input/checkpoint_open.tsv'),delimiter='\t') if n=='500000'}
    data=list(rows('recheck.tsv'))
    assert len(old)==len(data)==33 and old=={(r['depth'],r['bit'],r['fen']) for r in data}
    roots=set()
    for r in data:
        p=C.Board(r['fen']);assert p.is_valid() and key(p)==r['fen'] and p.castling_xfen()=='Kq'
        assert key(p.mirror().mirror())==key(p) and p.mirror().castling_xfen()=='Qk'
        if r['depth']=='2':
            assert r['bit']==r['mask'] and r['dequeued']==r['queued'] and not r['line']
            roots.add((r['bit'],r['fen']))
        else:
            assert r['depth']=='6' and r['bit']=='2' and r['mask']=='3'
            q=C.Board(r['base']);assert q.is_valid()
            # Verify the 16-pawn phase at this exact base (a3, Rb1 and Rg8 displaced).
            assert q.board_fen()=='r1b1kbr1/pppppppp/7N/8/4n3/P3N2n/1PPPPPPP/1RBQKB1R'
            assert (int(not q.turn)+(q.knights&C.BB_LIGHT_SQUARES).bit_count()+1+2)%2==0
            for u in r['line'].split():q=play(q,u)
            assert key(q)==key(p)
            print('depth 6 second starter replayed in both orientations:',r['line'].strip())
    assert len(roots)==32
    print('depth 2 exhausted queues',sorted(Counter(int(r['queued']) for r in data if r['depth']=='2').items()))
    expected=set(roots);found=defaultdict(set);sums=Counter();outside=Counter()
    alt=Counter()
    for f,line,target in csv.reader((O/'routes.tsv').open(),delimiter='\t'):
        p=C.Board(f)
        for u in line.split():p=play(p,u)
        assert key(p)==target
        alt[target]+=1
    assert len(alt)==136 and set(alt.values())=={2}
    print('272 paired g-file continuations replayed for 136 targets, including mirrors')
    suffixes=plies=0
    for r in rows('branches.tsv'):
        b=r['bit'];f=r['source'];u=r['uci'];m=r['mask']
        assert m in ('3',b) and (b,f) in expected and u not in found[b,f]
        found[b,f].add(u)
        p=C.Board(f);q=play(p,u)
        assert q.castling_xfen()=='Kq' and key(q)==r['child']
        if m=='3':
            q=C.Board(r['base']);assert q.is_valid()
            for z in r['line'].split():q=play(q,z);plies+=1
            assert key(q)==r['child']
            suffixes+=1
        if m==b and r['core']=='0':expected.add((b,r['child']))
        sums[int(r['depth']),m=='3']+=1
    for (_,f),got in found.items():
        p=C.Board(f);assert not p.is_checkmate()
        legal=set()
        for m in p.legal_moves:
            p.push(m)
            if p.castling_xfen()=='Kq':legal.add(m.uci())
            else:outside[m.uci()]+=1
            p.pop()
        assert got==legal,(got^legal,f)
    assert set(found)==expected
    print('paired suffixes',suffixes,'plies before reflection',plies)
    print('subtree sources',len(found),'fixed-mask edges',sum(sums.values()),'by (depth, paired)',sorted(sums.items()))
    print('rights-losing moves excluded',sum(outside.values()))
    print('frontier and child replay PASS, failures=0')
if __name__=='__main__':main()
