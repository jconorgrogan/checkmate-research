"""Streaming integrity audit of all three binaries and both literal exports."""
import csv,struct,hashlib
from collections import Counter
from pathlib import Path
import chess as C
from verify_branches import rows,key,O
fmt=struct.Struct('<5Q')
def planes(p,d,s):
    return (p.pawns|p.bishops|p.queens,p.knights|p.bishops|p.kings,p.rooks|p.queens|p.kings,
            p.occupied_co[True]^(0 if p.turn else C.BB_E1),d*512+s*256+((p.ep_square+1) if p.has_legal_en_passant() else 0))
def records(path):
    with path.open('rb') as f:
        while buf:=f.read(40*8192):yield from fmt.iter_unpack(buf)
def summary(file):
    ans={}
    for r in rows(file):
        c=int(r['cr']);g=r['group'];assert (c,g) not in ans
        w,b,t,par=map(int,(r[x] for x in ('W','B','T','parity')))
        assert t==w+b and par==t%2
        ans[c,g]=(w,b,t)
    return ans
def main():
    assert __debug__ and (O/'open.tsv').read_bytes()==b''
    print('python-chess',C.__version__,'full literal and normalized ledger audit')
    for file in ['master_exact.tsv','r2_full.tsv']:
        assert Path('input',file).read_bytes()==Path('../../phase3/a07_v7_goe_and_h4h5_fix',file).read_bytes()
    print('A7 master_exact.tsv and r2_full.tsv byte-identical')
    table=summary('summary.tsv')
    for k,v in summary('recount.tsv').items():assert v==table[k],(k,v,table[k])
    active=Counter();counts=Counter();n=Counter();cast=Counter();seen={};checks=Counter()
    edges={(int(r['cr']),r['fen'],r['uci'],r['child']) for r in rows('castle_sources.tsv')}
    assert len(edges)==sum(1 for r in rows('castle_sources.tsv'))
    pair=[(records(O/(name+'.bin')),rows(name+'.tsv')) for name in ('Kq','Qk')]
    prior=-1
    for row in records(O/'mixed.bin'):
        tag=row[-1];d=tag>>9;s=(tag>>8)&1;cr=(9,6)[s]
        assert prior<=d<=prior+1
        prior=d
        binary,tsv=pair[s];literal=next(binary);r=next(tsv)
        assert d==int(r['depth'])
        src=r['parent'];p=C.Board(src);assert p.is_valid()
        if d:assert seen[src]==d-1
        else:assert src not in seen and p.pawns.bit_count() in (15,16)
        m=C.Move.from_uci(r['uci']);assert p.is_legal(m)
        p.push(m);f=r['fen']
        assert key(p)==f and f not in seen and p.is_valid() and not p.is_checkmate()
        assert p.castling_xfen()==('Qk' if s else 'Kq') and planes(p,d,0)==literal
        assert planes(p.mirror() if s else p,d,s)==row
        seen[f]=d
        n[cr,p.turn]+=1;counts[cr,d,p.turn]+=1
        if p.is_check():checks[cr]+=1
        if p.has_legal_en_passant():active[cr,p.turn]+=1
        for u in list(p.generate_castling_moves()):
            p.push(u);edges.remove((cr,f,u.uci(),key(p)));p.pop();cast[cr,u.uci()]+=1
        if len(seen)%100000==0:print('replayed',len(seen))
    assert not edges
    for binary,tsv in pair:assert next(binary,None)==next(tsv,None)==None
    for cr in [9,6]:
        for i,t in enumerate([True,False]):
            for d in range(prior+1):assert counts[cr,d,t]==table[cr,'depth'+str(d)][i]
            assert active[cr,t]==table[cr,'active'][i]
            assert n[cr,t]==table[cr,'LEGAL'][i]-table[cr,'core'][i]+table[cr,'historical_s0'][i]
    print('unique records',len(seen),'replayed parents',len(seen),'duplicate, malformed, invalid, mate, mismatch counts all 0')
    print('WTM/BTM',sorted(n.items()),'effective EP',sorted(active.items()),'checks',sorted(checks.items()))
    print('castle source reconciliation',sorted(cast.items()))
    # Recover the original bit-2 edge independently in literal Qk.
    target=C.Board(list(rows('recheck.tsv'))[-1]['fen']).mirror()
    witnesses=[]
    for f,d in seen.items():
        if d!=5 or ' Qk ' not in f:continue
        p=C.Board(f)
        for m in list(p.legal_moves):
            p.push(m)
            if p.occupied==target.occupied and key(p)==key(target):witnesses.append((f,m.uci(),key(target)))
            p.pop()
    assert witnesses
    (O/'depth6-arrivals.tsv').write_text(''.join('\t'.join(x)+'\n' for x in witnesses))
    print('depth 6 original arrival witnesses',len(witnesses))
    for r in rows('recheck.tsv'):
        p=C.Board(r['fen']);f=key(p.mirror() if r['bit']=='2' else p)
        if r['mask']=='3':assert f not in seen and key(p) not in seen
        else:assert seen[f]==2
    for r in rows('branches.tsv'):
        p=C.Board(r['child']);f=key(p.mirror() if r['bit']=='2' else p)
        if r['mask']=='3':assert key(p) not in seen and key(p.mirror()) not in seen
        elif r['core']=='0':assert r['mask']==r['bit'] and f in seen
    print('checkpoint roots and branch membership match')
    for name,g in [('raw-minus.tsv','A-'),('raw-edits.tsv','A+')]:
        edits=set();cnt=Counter()
        for line in (O/name).read_text().splitlines():
            if g=='A+':
                bit,f=line.split('\t');assert bit in ['1','2']
                p=C.Board(f);p=p if bit=='1' else p.mirror()
            else:p=C.Board(line)
            f=key(p);assert p.is_valid() and p.ep_square is None and not p.is_checkmate()
            assert f not in edits and (f in seen)==(g=='A-')
            edits.add(f);cnt[p.castling_xfen(),p.turn]+=1
        for cr,label in [(9,'Kq'),(6,'Qk')]:
            for i,t in enumerate([True,False]):assert cnt[label,t]==table[cr,g][i]
        print(name,len(edits),'valid, unique, mates 0')
    print('D and A- recount matched, raw arithmetic checked by verify.py')
    print('all depths, both turns, both masks PASS, failures=0')
if __name__=='__main__':main()
