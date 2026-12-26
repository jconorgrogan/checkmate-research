"""C1 checkpoint graph, counts, A7 meetings and raw additions."""
from audit_common import *
from collections import defaultdict
p=out(1)
v=p.parent/'input'
q=out(6)
for i,line in enumerate((p/'SHA256SUMS').read_text().splitlines(),1):
    sha,f=line.split()
    require(sha==digest(p/f),f)
print('C1 digests',i)
require((p/'open.tsv').stat().st_size==(p/'raw-minus.tsv').stat().st_size==0,'open or minus')
for fen,u,d in rows(p/'depth6-arrivals.tsv',3):
    segment(fen,u,d)
    arrival=key(board(d).mirror())
roots={(depth,t,s) for depth,t,cap,s in rows(v/'checkpoint_open.tsv',4)}
for depth,t,s,mask,a,b,f,line in rows(p/'recheck.tsv','depth bit fen mask dequeued queued base line'):
    roots.remove((depth,t,s))
    if depth=='6':
        require(s==arrival and mask=='3' and 'g2g1n' in line,s)
        segment(f,line,s)
    else:require(depth=='2' and mask==t and a==b and not f and not line,s)
require(not roots,'roots')
targets=defaultdict(set)
for f,line,d in rows(p/'routes.tsv',3):
    segment(f,line,d)
    targets[d].add(f)
require(len(targets)==136 and all(len(v)==2 for v in targets.values()),'routes')
for j,(_,f,line,d) in enumerate(rows(p/'walks.tsv',4),1):
    segment(f,line,d)
print('walks',j)
sources=defaultdict(set)
children=set()
paired=set()
for depth,t,s,u,d,mask,core,visits,f,line in rows(p/'branches.tsv','depth bit source uci child mask core visits base line'):
    a=segment(s,u,d)
    require(a.castling_xfen()=='Kq' and u not in sources[t,s],s)
    sources[t,s].add(u)
    if mask=='3':
        segment(f,line,d)
        paired.add(d)
    else:
        require(t==mask and depth=='2',d)
        children.add((t,d))
require(len(children)==104 and children<=sources.keys() and targets.keys()<=paired,'child coverage')
lost=0
for (t,s),moves in sources.items():
    b=board(s)
    for m in list(b.legal_moves):
        b.push(m)
        if b.castling_xfen()=='Kq':moves.remove(m.uci())
        else:lost+=1
        b.pop()
    require(not moves,s)
require(len(sources)==136 and lost==888,lost)
require({(t,s) for _,t,_,s in rows(p/'solved-depth3.tsv',4)}<=children,'final 32')
print('roots and branches',len(sources),len(children),len(paired),lost)
literal=set()
for t,s in sources:
    literal.add(s if t=='1' else key(board(s).mirror()))
require(len(literal)==136,'literal')
for name in ['Kq','Qk']:
    for dd,s,f,u in rows(p/(name+'.tsv'),'depth fen parent uci'):
        literal.discard(s)
require(not literal,'supplemental keys missing')
# Restore full array with just the two retained rights before playing reduced games.
strip='b1a3 g8h6 a1b1 h8g8 b1a1 g8h8 a3b1 h6g8'
strips={'9':strip,'6':'g1h3 b8a6 h1g1 a8b8 g1h1 b8a8 h3g1 a6b8'}
meet={}
for cr,t,phi,old,mask,op,fen,line in rows(v/'r2_full.tsv','cr turn phi old_mask mask open fen game0'):
    if cr not in strips:continue
    s=' '.join(fen.split()[:4])
    b=board(s)
    require(op==str(int(mask=='3')) and s not in meet and not b.is_checkmate(),s)
    meet[s]=int(mask)
    if int(mask)&1:
        game(True,strips[cr]+' '+line,s,mode='legal')
for s,t in meet.items():
    require(meet[key(board(s).mirror())]=={1:2,2:1,3:3}[t],s)
print('meetings',len(meet),Counter(meet.values()))
require(len(meet)==12800,'meetings')
actual={(t,s) for g,t,s,*_ in rows(q/'dense.final.tsv',8) if g=='V5'}
want={(str(t-1),s) for s,t in meet.items() if t!=3 and ' Kq ' in s and any(board(s).generate_castling_moves())}
require(want==actual and len(want)==640,'V5')
z=read(p/'verified.json')
tab={}
for mask,g,w,b,total,par in rows(p/'summary.tsv','cr group W B T parity'):
    require(int(w)+int(b)==int(total) and int(total)%2==int(par) and (mask,g) not in tab,g)
    tab[mask,g]=[int(w),int(b)]
raw=set()
counts=Counter()
candidates=set((p/'raw-all.txt').read_text().splitlines())
require(len(candidates)==758370,'raw candidates')
for t,s in rows(p/'raw-edits.tsv',2):
    b=board(s,'raw')
    require(t in ('1','2') and s in candidates and s not in raw and not b.is_checkmate() and s.endswith(' Kq -'),s)
    raw.add(s)
    counts['9' if t=='1' else '6',int(b.turn==(t=='2'))]+=1
print('raw additions',counts)
for mask in ('9','6'):
    for j in (0,1):
        def n(k):return tab[mask,k][j]
        require(n('core')==sum(n(k) for k in ('v4','patch','v5','historical_s0')),mask)
        require(n('LEGAL')==n('core')-n('historical_s0')+sum(n('depth'+str(i)) for i in range(8)),mask)
        require(n('A+')==counts[mask,j] and n('A-')==n('mates')==0,mask)
        require(n('RAW')==n('LEGAL')+n('D')-n('active')+n('A+')-n('A-'),mask)
    for k in ('core','LEGAL','RAW'):
        require(z[k][mask]==tab[mask,k]+[sum(tab[mask,k])],mask)
for k,want in [('LEGAL',[1477078276,1477078098]),('RAW',[8372102351,8372099975])]:
    require([sum(tab[m,k]) for m in ('9','6')]==want,k)
    print(k,want,sum(want),sum(want)%2)

