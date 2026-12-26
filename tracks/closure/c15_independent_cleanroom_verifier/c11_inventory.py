"""Check a separately regenerated C11 slice, never substitute it for the S4 checkpoint."""
from verify_closure_master import ROOT, Counter, rows, digest, require, chess, key, unique, reference


def audit():
    require(chess.__version__=='2.0.0',chess.__version__)
    directory=ROOT/'tracks/closure/c11_cr0_exterior_closure/out'
    ref=reference()
    counts=Counter()
    turns=set()
    for line in rows(directory/'slice.tsv','job id mirror st boards reached edges dp merge ret split prepay flood seeds open'):
        job,i,j,b,boards,reached,edges,dp,merge,ret,split,prepay,flood,seeds,opened=map(int,line)
        require(b in (0,1) and (i,b) not in turns and edges==split+prepay+flood+seeds+opened,line)
        turns.add((i,b))
        v=ref[j if b else i]
        require((reached,edges,dp)==(v[2+b],v[4+b],v[6+b]),(line,v))
        counts[str(i),str(b)]=opened
    require(turns=={(i,b) for i in range(9504,10233) for b in (0,1)},'slice')
    original=directory/'open.tsv'
    audit=directory/'audit_open.tsv'
    print('C11 regenerated slice',len(turns)//2,digest(original),digest(audit))
    obligations=Counter(tuple(r) for r in rows(original,5))
    require(obligations==Counter(tuple(r) for r in rows(audit,5)),'unequal rerun')
    require(Counter((i,b) for i,b,s,m,d in obligations)==counts,'slice counts')
    hist=Counter()
    seen=set()
    for i,flag,src,m,dst in obligations:
        b=chess.Board(src)
        move=chess.Move.from_uci(m)
        require(b.turn and not b.castling_rights and b.is_valid() and key(b)==src and b.is_legal(move),src)
        b.push(move)
        require(b.is_valid() and key(b)==dst and not b.is_checkmate() and dst not in seen,dst)
        seen.add(dst)
        hist[m]+=1
    require(len(seen)==obligations.total()==178268,'size')
    print('C11 legal edges and distinct nonmate targets',len(seen),hist,'independent of S4 identities')


if __name__=='__main__':
    audit()
