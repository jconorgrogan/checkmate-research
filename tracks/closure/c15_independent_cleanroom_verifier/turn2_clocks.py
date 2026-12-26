"""Clock stress checks are separate from unclocked reachability."""
from audit_common import *
import ast
p=folder(14)
def k(b):
    return (b.occupied_co[1],b.pawns,b.knights,b.bishops,b.rooks,b.queens,b.kings,b.turn,b.castling_rights,b.ep_square if b.has_legal_en_passant() else None)
def check(white,line,erase=False):
    b=start(white)
    occ=Counter([k(b)])
    hm=0
    stop=None
    epochs=[0]
    castle=''
    path=[k(b)]
    rev={k(b):0}
    moves=[]
    for i,s in enumerate(line.split(),1):
        m=move(s)
        if b.is_castling(m):
            c='K' if b.is_kingside_castling(m) else 'Q'
            castle+=c if b.turn else c.lower()
        if b.is_zeroing(m):epochs.append(0)
        else:epochs[-1]+=1
        push(b,s)
        require(b.halfmove_clock==epochs[-1],s)
        hm=max(hm,b.halfmove_clock)
        x=k(b)
        occ[x]+=1
        if stop is None and (b.is_check() or occ[x]>=5 or b.halfmove_clock>=150):
            if b.is_checkmate():stop=(i,'CHECKMATE')
            elif b.halfmove_clock>=150:stop=(i,'SEVENTYFIVE_MOVES')
            elif occ[x]>=5:stop=(i,'FIVEFOLD_REPETITION')
        if erase:
            if x in rev:
                while path[-1]!=x:
                    rev.pop(path.pop())
                    moves.pop()
            else:
                rev[x]=len(path)
                path.append(x)
                moves.append(s)
    if erase:
        other,oh,orep,oend,*_=check(white,' '.join(moves))
        require(k(other)==k(b) and orep==1 and oh<=hm and (not oend or oend==(len(moves),'CHECKMATE')),oend)
    else:
        oh=None
        other=b
    return b,hm,max(occ.values()),stop,epochs,castle,oh,other.halfmove_clock

src=next(ROOT.glob('tracks/phase3/a05*/a05_witnesses.txt'))
log=list(rows(p/'ledger.tsv','label starter mate n p hm_max rep_max epochs castles first_stop erased_hm erased_rep reduced_hm reduced_rep reduced_plies'))
tally=Counter()
j=0
mx=[0,0,0]
for label,fen,*fields,w,z in rows(src,9):
    for white,line in [(True,w),(False,z)]:
        b,h,r,s,e,c,eh,end=check(white,line,True)
        require(key(b,'legal')==fen,label)
        actual=list(map(str,[label,int(white),int(b.is_checkmate()),b.occupied.bit_count(),b.pawns.bit_count(),h,r,','.join(map(str,e)),c or '-',s,eh,1]))
        require(actual==log[j][:12],j)
        j+=1
        mx=list(map(max,mx,[h,r,eh]))
        if r>=5:
            tally['fivefold']+=1
            tally['intended mates']+=b.is_checkmate()
        tally['mates']+=b.is_checkmate()
require(j==len(log)==5762,j)
print('A05',j,tally,mx)
audit=unique(((int(i),int(w)),(s,int(r),int(h),int(e),int(o))) for i,w,s,r,h,e,o in rows(p/'c04.tsv',7))
mx=Counter()
seen=set()
for line in (folder(4)/'certificates.jsonl').open():
    rec=load(line)
    for w in [1,0]:
        i=(rec['row'],w)
        b,h,r,s,ep,c,eh,ee=check(bool(w),rec['white' if w else 'black'],True)
        require(key(b)==rec['target'] and i not in seen and audit[i]==(str(s),r,h,eh,ee),i)
        seen.add(i)
        for name,v in zip(['hm','rep','erasedmax','erasedend'],[h,r,eh,ee]):mx[name]=max(mx[name],v)
require(seen==audit.keys() and len(seen)==6876,'ledger')
print('C04',len(seen),mx)
lines=(p/'stress.log').read_text().splitlines()
hist=Counter()
for j,line in enumerate(lines):
    m=re.match(r'(.+) ([WB]) (\d+) (.+) mate (True|False) epochs (\[.*\]) rep (\d+) stop (.+)',line)
    if not m:continue
    tag,side,n,fen,mate,epochs,r,stop=m.groups()
    b,hm,rep,st,e,*_=check(side=='W',lines[j+1])
    require((b.fen(),str(b.is_checkmate()),e,rep,st)==(fen,mate,ast.literal_eval(epochs),int(r),ast.literal_eval(stop)),j)
    hist[str(st)]+=1
print('stress',hist.total(),hist)
for file in ['ra2.games','proofs.tsv']:
    counts=Counter()
    mx=[0,0,0]
    forced=(p/'forced.tsv').read_text().splitlines()
    for j,(label,t,line,dst) in enumerate(rows(p/file,4),1):
        b,hm,rep,st,*_=check(t in ['1','W'],line)
        require(b.fen()==dst,(file,j,b.fen(),dst))
        require(not st or st==(len(line.split()),'CHECKMATE'),(file,j,st))
        if file=='ra2.games':require(b.is_checkmate(),j)
        else:
            r=forced[j-1].split()
            a=replay(chess.Board(' '.join(r[2:8])),' '.join(r[8:r.index('->')]))
            require(k(b)==k(a) and r[0]==label and t!=r[1] and k(b)==k(chess.Board(' '.join(r[-6:]))),j)
        mx=list(map(max,mx,[hm,rep,b.halfmove_clock]))
        counts[label if file=='proofs.tsv' else t]+=1
    print(file,j,mx,counts)
    require(j==(704 if file=='ra2.games' else 3072),file)
