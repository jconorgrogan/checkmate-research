"""Replay all explicit C6 pairs and keep diagnostic probes separate."""
from audit_common import *
p=out(6)
rest=set(map(tuple,rows(p/'rest.tsv',2)))
require(len(rest)==31144,'rest')
families=Counter()
frontier=set()
delta=set()
for file,n in [('delta.final',120),('ext.final',75155),('dense.final',31784),('beyond',4724),('branch.final',184),('roots2',16)]:
    seen=set()
    for g,t,s,u,d,rule,f,line in rows(p/(file+'.tsv'),8):
        bit(t)
        require((t,s,u) not in seen and rule!='open' and f and line,(s,rule))
        seen.add((t,s,u))
        edge(s,u,d,castle=True,mode='legal')
        a=segment(f,line,d)
        require(not a.is_checkmate() and a.castling_rights.bit_count()==1 and a.ep_square is None and key(a)==d,(file,d))
        if g=='EP':require(board(s).has_legal_en_passant(),s)
        if g=='rest':rest.remove((t,s))
        if g=='frontier':frontier.add((t,s,u,d))
        if g=='delta':delta.add((t,s,u,d))
        families[file,g,t,u]+=1
    require(len(seen)==n,file)
    print(file,len(seen))
require(len(frontier)==16 and frontier<=delta and not rest,'frontier')
print(families)
for name,n in [('seeds',16),('six',3)]:
    targets=Counter()
    for t,s,line,d in rows(p/(name+'.tsv'),4):
        segment(s,line,d)
        targets[d,int(t)]+=1
    require(targets.total()==n,name)
    if name=='seeds':require(all(targets[k,3-t]==v==1 for (k,t),v in targets.items()),name)
long=Counter()
for t,index,step,s,u,d,f,line in rows(p/'long.tsv',8):
    edge(s,u,d,castle=True)
    segment(f,line,d)
    long[d,int(t)]+=1
require(len(long)==1024 and all(long[k,3-t]==v==1 for (k,t),v in long.items()),'long')
samples=Counter()
for t,s,d,j in rows(p/'sample.tsv',4):
    edge(s,'e1g1',d,castle=True)
    samples[t]+=1
require(samples=={'0':367,'1':367},samples)
table=Counter()
for mask,g,w,b,u,n,direct,rem in rows(p/'core.tsv','cr group W B uci legal table rest'):
    require(int(n)==int(direct)+int(rem),g)
    table[mask]+=int(direct)
tot=Counter()
for mask,t,uci in [('9','0','e1g1'),('6','1','e8g8')]:
    tot[uci]=table[mask]
    for (file,g,flag,m),v in families.items():
        if file in ('ext.final','delta.final','dense.final') and g!='frontier' and t==flag:
            tot[m if t=='0' else flip(move(m)).uci()]+=v
print('direct table',table,'total effective',tot,tot.total())
require(tot=={'e1g1':242176682,'e8g8':242177209,'e8c8':52,'e1c1':52},tot)
