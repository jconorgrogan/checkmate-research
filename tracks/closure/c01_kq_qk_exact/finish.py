"""Join the clean pass and exact continuation. Do not accept a missing child."""
import struct,sys,csv,shutil
from collections import Counter,defaultdict
from pathlib import Path
import chess as C
from verify_branches import O,key,rows
from verify_ledger import planes,records,summary
S=Path('clean/out')
def build():
    original=list(records(S/'mixed.bin'))
    assert (S/'mixed.bin').read_bytes()[:585942*40]==Path('trial/partial.bin').read_bytes()[:585942*40]
    print('original and enhanced first 585942 records byte-identical')
    for name in ('walks.tsv','raw-seeds.txt','paired-candidates.txt','solve.log'):
        shutil.copyfile(S/name,O/name)
    pending={}
    for d,b,n,f in csv.reader((S/'open.tsv').open(),delimiter='\t'):
        assert int(n)==3000000 and int(d)==3 and f not in pending
        pending[f]=int(b)
    assert len(pending)==int((S/'solve.log').read_text().split('DONE open ')[1].split()[0])
    seen=set(original);assert len(seen)==len(original)
    added=[]
    for r in rows('branches.tsv'):
        if r['child'] in pending:
            f=r['child'];b=pending.pop(f);assert r['bit']==r['mask']==str(b) and r['depth']=='2'
            new=planes(C.Board(f),3,b-1)
            assert new not in seen;seen.add(new);added.append(new)
    assert not pending
    print('closed depth 3',len(added))
    extra=set()
    for r in rows('branches.tsv'):
        b=int(r['bit']);assert r['mask'] in ('3',r['bit'])
        f=r['source'];p=C.Board(f);d=int(r['depth'])
        assert planes(p,d,b-1) in seen
        if planes(p,d,b-1) in added:
            assert r['mask']=='3'
            q=C.Board(r['child'])
            if q.ep_square is None:extra.add(r['child'])
    with (O/'raw-all.txt').open('w') as out:
        for name in ('raw-seeds.txt','paired-candidates.txt'):
            with (O/name).open() as f:shutil.copyfileobj(f,out)
        for f in sorted(extra):print(f,file=out)
    print('additional non-EP raw candidates',len(extra))
    ledger=sorted(original+added,key=lambda x:x[-1]>>9)
    with (O/'mixed.bin').open('wb') as out:
        for row in ledger:out.write(struct.pack('<5Q',*row))
    print('closed effective ledger',len(ledger))
    shutil.copyfile(S/'open.tsv',O/'solved-depth3.tsv')
def finish():
    table=summary('../clean/out/summary.tsv')
    recount=summary('recount.tsv')
    counts=Counter();dp=Counter();n=Counter()
    for a,b,c,w,t in records(O/'mixed.bin'):
        s=t>>8&1;cr=6 if s else 9;turn=int(not(w&16))^s
        counts[cr,'depth'+str(t>>9),turn]+=1
        if t&255:counts[cr,'active',turn]+=1
        n[cr,turn]+=1
    with open('out/raw-edits.tsv','w') as target:
        for bit,f in csv.reader(open('out/raw-results.tsv'),delimiter='\t'):
            assert bit in ('0','1','2')
            if bit=='0':continue
            s=int(bit)-1;turn=int(' b ' in f)^s
            counts[6 if s else 9,'A+',turn]+=1
            print(bit,f,sep='\t',file=target)
    with (O/'summary.tsv').open('w') as f:
        f.write('cr\tgroup\tW\tB\tT\tparity\n')
        for g in ['v4','patch','v5','historical_s0','active','mates',*['depth'+str(i) for i in range(8)],'core','LEGAL','D','A+','A-','RAW']:
            for cr in (9,6):
                if g in ('v4','patch','v5','historical_s0','core'):v=table[cr,g][:2]
                elif g in ('D','A-'):v=recount[cr,g][:2]
                elif g=='LEGAL':v=[n[cr,t]+table[cr,'core'][t]-table[cr,'historical_s0'][t] for t in range(2)]
                elif g=='RAW':v=[sum(dp[cr,x,t]*s for x,s in [('LEGAL',1),('D',1),('A+',1),('A-',-1),('active',-1)]) for t in range(2)]
                elif g=='mates':
                    assert table[cr,g]==(0,0,0) and 'double mates 0' in (O/'export.log').read_text()
                    v=[0,0]
                else:v=[counts[cr,g,t] for t in range(2)]
                for t in range(2):dp[cr,g,t]=v[t]
                print(cr,g,*v,sum(v),sum(v)%2,sep='\t',file=f)
    assert 'open 0' in (O/'raw.log').read_text().splitlines()[-1]
    (O/'open.tsv').write_bytes(b'')
    print((O/'summary.tsv').read_text())
if __name__=='__main__':
    assert __debug__
    {'build':build,'finish':finish}[sys.argv[1]]()
