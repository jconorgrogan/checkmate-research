"""Check all S3 Qq obligations and the limited Kk games already emitted."""
from verify_closure_master import ROOT,S3,rows,game,edge,key,require,Counter,digest,chess


def run():
    require(chess.__version__=='2.0.0',chess.__version__)
    folder=ROOT/'tracks/closure/c05_kk_qq_castle_exits/out'
    expected=Counter((src,m,dst) for _,_,src,m,dst in rows(S3/'out/castle_open.tsv',5))
    require(Counter(map(tuple,rows(folder/'qq.tsv',3)))==expected,'Qq table')
    for s,d,w,b in rows(folder/'qgames.tsv',4):
        x=game(True,w,d)
        game(False,b,d)
        m=x.pop().uci()
        require(key(x)==s,'Qq parent')
        edge(s,m,d,castle=True)
        expected[s,m,d]-=1
    require(not any(expected.values()),'Qq missing')
    print('All 20 S3 Qq pairs',digest(folder/'qgames.tsv'))
    seen=Counter()
    for flag,d,moves in rows(folder/'kgames.tsv',3):
        require(flag in ('1','2'),flag)
        game(flag=='1',moves,d)
        seen[flag]+=1
    print('Kk full games by bit',seen)
    for i,(s,m,d,w,b) in enumerate(rows(folder/'examples.tsv',5),1):
        edge(s,m,d,castle=True)
        game(True,w,d)
        game(False,b,d)
    require(i==4,i)
    print('paired destination examples including Qq',i)


if __name__=='__main__':
    run()
