"""C1 branch-table interface, usable before its full mixed.bin is ready."""
from verify import *
import subprocess
def pack(p,s,d):
    assert cr(p)==9
    w=p.occupied_co[True]^(16 if not p.turn else 0)
    return struct.pack('<5Q',p.pawns|p.bishops|p.queens,p.knights|p.bishops|p.kings,p.rooks|p.queens|p.kings,w,(p.ep_square+1 if p.ep_square!=None else 0)|(s<<8)|(d<<9))
def main(path):
    frontier={r[3]:(int(r[1])-1,2) for r in rows(S/'out/open.tsv') if r[0]=='2'}
    assert len(frontier)==32
    pending={};children={};moves=defaultdict(set);n=Counter()
    for d,b,k,x,y,v,inside,*rest in list(rows(path))[1:]:
        s=int(b)-1;d=int(d)
        assert frontier[k]==(s,d) and x not in moves[k]
        p=board(k);play(p,x);assert cr(p)==9 and key(p)==y
        moves[k].add(x);n[d,v]+=1
        if v==b and inside=='0':assert frontier.setdefault(y,(s,d+1))==(s,d+1)
        elif v=='0':pending[y]=(s,d+1)
        else:assert v=='3' or inside=='1'
        children[y]=(s,d+1)
    assert moves.keys()==frontier.keys()
    for k,v in moves.items():
        p=board(k);legal=set()
        for a in p.legal_moves:
            p.push(a)
            if cr(p)==9:legal.add(a.uci())
            p.pop()
        assert v==legal
    data=(O/'baseline.bin').read_bytes()
    old={data[i:i+33] for i in range(0,len(data),40)}
    fresh=[];counts=Counter();spots=Counter();expected=set()
    for k,(s,d) in sorted((frontier|children).items()):
        p=board(k);raw=pack(p,s,d)
        if k in frontier:
            counts[d,s,raw[:33] in old]+=1
            if raw[:33] not in old:fresh.append(raw)
        for a in list(p.generate_castling_moves()):
            group='retained' if k in frontier else 'pending' if k in pending else 'paired-parent'
            spots[group,d,s]+=1
            p.push(a);z=key(p);p.pop()
            castle(k,a.uci(),z,s)
            if group!='paired-parent':expected.add((group,s,k,a.uci(),z))
    print('branch edges',n,'unresolved keys',len(pending),'sources by depth,starter,overlap',counts,'events',spots,flush=True)
    (O/'branch.bin').write_bytes(b''.join(sorted(fresh)))
    with open(O/'branch.tsv','w') as o:
        for row in sorted(expected):print(*row,'open','','',file=o,sep='\t')
    subprocess.run(['./improve','out/branch.tsv','out/branch.improved.tsv','1'],check=True)
    subprocess.run([sys.executable,'-B','finish.py','branch'],check=True)
    events(O/'branch.final.tsv',{r[:4] for r in expected})
    subprocess.run(['./check','out/branch.final.tsv'],check=True)
    if pending:print('PROVISIONAL, incomplete branch coverage')
    else:print('covered all supplied branch edges, compare to final C1 before counting')
if __name__=='__main__':main(Path(sys.argv[1]))
