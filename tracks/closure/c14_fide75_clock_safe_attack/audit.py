import chess as c, sys,inspect,csv,json
from pathlib import Path
from collections import Counter,defaultdict
assert __debug__ and c.__version__=='2.0.0'
root=Path('/Users/computer/checkmate-work/tracks')
a05=next((root/'phase3').glob('a05*'))
sys.path.insert(0,str(a05))
import a05_python_crosscheck as a
def key(b):return b._transposition_key()
def initial(w):
    b=c.Board();b.turn=w;return b
def play(line,w=True,allow=False,strip=frozenset()):
    b=initial(w);reps=Counter([key(b)]);stats=Counter();castle=[];epochs=[0];first=None
    if isinstance(line,str):line=line.split()
    for t,u in enumerate(line,1):
        m=c.Move.from_uci(u)
        assert b.is_legal(m),(t,b.fen(),u)
        if b.is_castling(m):castle.append(b.castling_xfen() and ('K' if b.is_kingside_castling(m) else 'Q').lower() if not b.turn else 'K' if b.is_kingside_castling(m) else 'Q')
        if b.is_zeroing(m):epochs.append(0)
        else:epochs[-1]+=1
        b.push(m);assert b.is_valid()
        assert b.halfmove_clock==epochs[-1]
        reps[key(b)]+=1
        if first is None and (v:=b.outcome(claim_draw=False)):
            first=(t,v.termination.name)
            if not allow:assert t==len(line) and v.termination==c.Termination.CHECKMATE,(first,line)
    return b,max(reps.values()),epochs,castle,first
def erase(line,w):
    b=initial(w);pos={key(b):0};keys=list(pos);out=[]
    for u in line:
        b.push_uci(u)
        k=key(b)
        if k in pos:
            i=pos[k]
            for j in keys[i+1:]:del pos[j]
            keys=keys[:i+1];out=out[:i]
        else:
            pos[k]=len(keys);keys.append(k);out.append(u)
    return out
def stripseq(w,delete):
    return [u if w else a.flip(c.Move.from_uci(u)).uci() for i,k in enumerate('KQkq') if k in delete for u in a.STRIP[i if w else i^2].split()]
def test():
    print(c.__version__,sys.version)
    Path('engine.txt').write_text('\n'.join(inspect.getsource(getattr(c.Board,n)) for n in ['outcome','_transposition_key','_effective_promoted','is_repetition','is_seventyfive_moves','is_fivefold_repetition','is_zeroing','is_irreversible']))
    a.strippers()
    groups=defaultdict(Counter);allstats=Counter()
    with open(a05/'a05_witnesses.txt') as f,open('ledger.tsv','w') as log:
        print('label starter mate n p hm_max rep_max epochs castles first_stop erased_hm erased_rep reduced_hm reduced_rep reduced_plies'.replace(' ','\t'),file=log)
        for label,fen,mate,wc,bc,wl,bl,white,black in csv.reader(f,delimiter='\t'):
            allstats['pairs']+=1;allstats['mate']+=int(mate)
            for w,line,cc,last in [(True,white,wc,wl),(False,black,bc,bl)]:
                line=line.split()
                b,r,e,cs,stop=play(line,w,True)
                assert a.key(b)==fen and b.is_checkmate()==bool(int(mate)) and len(cs)==int(cc)
                end=b.copy();m=end.pop();assert end.is_castling(m)==bool(int(last))
                g=groups[''.join(cs) or '-'];g['games']+=1;g['mates']+=int(mate)
                if stop and stop!=(len(line),'CHECKMATE'):g['stopped']+=1
                g['last_castle_mate']+=int(last)*int(mate)
                g['hm']=max(g['hm'],max(e));g['rep']=max(g['rep'],r)
                p=erase(line,w);x,j,h,cx,_=play(p,w)
                assert key(b)==key(x) and j==1 and cx==cs
                # Strip only unused rights and erase, no BFS needed on these short witnesses.
                q=erase(stripseq(w,set('KQkq')-set(cs))+line,w)
                y,k,l,cy,_=play(q,w)
                assert not y.castling_rights and y.board_fen()==b.board_fen() and y.turn==b.turn and y.ep_square==b.ep_square and y.is_checkmate()==b.is_checkmate() and k==1 and cy==cs
                for name,val in [('rep',r),('hm',max(e)),('erased',max(h)),('reduced',max(l)),('reduced_rep',k),('post',max(e[1:] or [0]))]:
                    allstats[name]=max(allstats[name],val)
                print(label,int(w),mate,b.occupied.bit_count(),b.pawns.bit_count(),max(e),r,','.join(map(str,e)),''.join(cs) or '-',stop,max(h),j,max(l),k,len(q),sep='\t',file=log)
    for group,s in groups.items():print(group,s)
    print(allstats)
if __name__=='__main__':test()
