from audit import *
def ra2():
    def seq(w,z):
        p=stripseq(w,'KQkq')
        def inter(x,y):
            assert len(x)==len(y)
            for pair in zip(x,y):
                p.extend(pair if (w^(len(p)%2)) else reversed(pair))
        for s,out,wait in [('d1','b8a6 a6c5 c5e4 e4c3 c3d1','g1f3 f3g1'),('f1','g8f6 f6e4 e4g3 g3f1','b1a3 a3b1'),('f8','g1f3 f3e5 e5g6 g6f8','b8a6 a6b8')]:
            if z.piece_at(c.parse_square(s)):continue
            x=out.split();y=wait.split()*len(x)
            x=x+[u[2:]+u[:2] for u in x[::-1]]
            if s=='f8':inter(x,y)
            else:inter(y,x)
        inter('a2a3 a1a2 b1c3 c3a4 a4b6 b6a8 g1f3 f3e5 e5c4'.split(),'a7a6 a8a7 b8c6 c6a5 a5b3 b3a1 g8f6 f6e4 e4c5'.split())
        for u in ['f7f6','h7h6']:
            if not z.piece_at(c.parse_square(u[:2])):
                p+=['c4e5',u,'e5c4'] if w^(len(p)%2) else [u]
        inter(['c4b6','c2b3'],['c5b3','c7b6'])
        if w^(len(p)%2):p+='h1g1 d8c7 g1h1 c7d6 h1g1 d6e5 g1h1 e5c7 h1g1 c7d8 g1h1'.split()
        return p
    mx=[0,0,0];cnt=0
    with open('ra2.games','w') as log:
        for label,fen,line,goal,flag in csv.reader(open(a05/'a05_ra2.tsv'),delimiter='\t'):
            if flag!='0':continue
            cnt+=1
            z=c.Board(fen);flip=z.turn
            if flip:z=z.mirror()
            for w in [True,False]:
                p=seq(w,z)
                if flip:p=[a.flip(c.Move.from_uci(u)).uci() for u in p]
                p+=line.split()
                y,r,e,_,t=play(p,w^flip,True)
                q=erase(p,w^flip);b,j,h,_,_=play(q,w^flip)
                assert key(b)==key(y) and b.is_checkmate() and not b.castling_rights and b.board_fen()==goal.split()[0] and j==1
                mx=list(map(max,mx,[max(e),r,max(h)]))
                print(cnt,int(w^flip),' '.join(q),b.fen(),sep='\t',file=log)
    print('Ra2',cnt,mx)
def c04():
    counts=Counter();mx=[0]*4
    with open('c04.tsv','w') as log:
        for line in open(next((root/'closure').glob('c04*/certificates.jsonl'))):
            z=json.loads(line);counts['pairs']+=1
            for w in [True,False]:
                line=z['white' if w else 'black'].split()
                b,r,e,cs,t=play(line,w,True)
                if t:counts[t[1]]+=1
                p=erase(line,w);y,j,h,d,_=play(p,w)
                assert key(y)==key(b) and a.key(b)==z['target'] and j==1 and cs==d
                mx=list(map(max,mx,[max(e),r,max(h),h[-1]]))
                print(z['row'],int(w),t,r,max(e),max(h),h[-1],sep='\t',file=log)
    print(counts,mx)
ra2()
c04()
