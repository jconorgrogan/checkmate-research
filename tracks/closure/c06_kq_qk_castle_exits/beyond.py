from verify import *
from collections import Counter
proof={k:(b,path.split()[:-1]) for g,s,k,m,y,r,b,path in rows(O/'roots2.tsv')}
seen=set();ok=Counter();missing=[]
with (O/'beyond.tsv').open('w') as f:
 for d,v,n,k in rows(S/'out/open.tsv'):
    if d!='2':continue
    p=board(k)
    for a in list(p.legal_moves):
        p.push(a)
        if cr(p)==9:
            for b in list(p.legal_moves):
                p.push(b)
                if cr(p)==9:
                    for m in list(p.generate_castling_moves()):
                        x=key(p);p.push(m);z=key(p);p.pop()
                        if x in seen:continue
                        seen.add(x)
                        castle(x,m.uci(),z,int(v)-1)
                        if k in proof:
                            base,moves=proof[k]
                            seq=' '.join(moves+[a.uci(),b.uci(),'e1f1'])
                            try:valid=key(play(board(base),seq))==z
                            except ValueError:valid=False
                            if valid:
                                print('beyond',int(v)-1,x,m.uci(),z,'lift',base,seq,sep='\t',file=f)
                                ok[int(v)-1]+=1;continue
                        missing.append((k,a.uci(),b.uci(),x,z))
                p.pop()
        p.pop()
print('unique legal exits two plies beyond roots',len(seen),'paired via insertion',ok,'remaining',len(missing),missing[:2])
