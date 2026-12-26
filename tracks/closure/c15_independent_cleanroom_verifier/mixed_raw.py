"""Count castling replies to every nondense double. Check final C6 hashes."""
from audit_common import *
q=out(6)
p=out(1)
for j,line in enumerate((q/'SHA256SUMS').read_text().splitlines(),1):
    h,name=line.split(maxsplit=1)
    require(digest(q.parent/name)==h,name)
print('C6 SHA256SUMS',j)
def generate():
    for mask,t,phi,old,who,op,fen,line in rows(p.parent/'input/r2_full.tsv','cr turn phi old_mask mask open fen game0'):
        if mask in ('9','6') and who=='1':
            yield mask,chess.Board(fen)
    for mask,name in [('9','Kq'),('6','Qk')]:
        for depth,s,*_ in rows(p/(name+'.tsv'),'depth fen parent uci'):
            yield mask,chess.Board(s)

all_dp=Counter()
exclusive=Counter()
castle=Counter()
a_plus=Counter()
for mask,b in generate():
    # A pawn double cannot be a knight-check evasion. Use the full legal
    # pawn generator anyway, including any possible slider interposition.
    overlap=b.has_legal_en_passant()
    for u in list(b.generate_legal_moves(from_mask=b.pawns)):
        if abs(u.to_square-u.from_square)!=16:continue
        b.push(u)
        require(b.ep_square is not None and not b.is_checkmate(),u)
        all_dp[mask]+=1
        if not overlap:
            exclusive[mask,int(not b.turn)]+=1
            for m in list(b.generate_castling_moves()):
                castle[m.uci()]+=1
                b.push(m)
                require(not b.is_checkmate() and b.ep_square is None and b.castling_rights.bit_count()==1,m)
                b.pop()
        b.pop()
for t,s in rows(p/'raw-edits.tsv',2):
    b=chess.Board(s)
    for m in list(b.generate_castling_moves()):
        b.push(m)
        require(b.ep_square is None and not b.is_checkmate(),s)
        a_plus[m.uci() if t=='1' else flip(m).uci()]+=1
        b.pop()
print('all DP',all_dp,'exclusive',exclusive,'replies',castle,'dash',a_plus)
require(all_dp.total()==3168712 and exclusive.total()==3160392,'double census')
dense=[list(map(int,x)) for x in rows(q/'raw_dense.tsv',4)]
for mask,g,w,b,*_ in rows(p/'summary.tsv','cr group W B T parity'):
    if g!='D':continue
    j=int(mask=='6')
    require([exclusive[mask,t]+dense[j][1^t^j] for t in (0,1)]==[int(w),int(b)],mask)
effective=unique((u,int(count)) for mask,u,target,v4,patch,v5,ep,core,ext,count,paired,op in rows(q/'totals.tsv','cr uci target V4 patch V5 EP core exterior_ex_EP legal paired open') if int(count)==int(core)+int(ext)==int(paired) and op=='0')
tot=0
for mask,u,target,L,D,active,plus,minus,R,paired,op in rows(q/'raw_totals.tsv','cr uci target LEGAL D active A+ A- RAW paired open'):
    short=u[2]=='g'
    n=castle[u]+(dense[int(mask=='6')][2] if short else 0)
    require(int(L)==effective.pop(u) and int(D)==n and int(active)==160*short and int(plus)==a_plus[u] and minus==op=='0',u)
    require(int(R)==int(paired)==int(L)+n-int(active)+int(plus),u)
    tot+=int(R)
require(tot==2879311458 and not effective,tot)
print('raw total',tot)
