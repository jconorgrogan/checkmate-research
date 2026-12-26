"""Adapter for the full normalized S2 residual duel."""
from verify_closure_master import ROOT, records, anchors, require, game, key, digest, bit, chess
from collections import Counter


def verify(path):
    pending={k:v for k,v in anchors().items() if k.startswith('S2/')}
    before=digest(path)
    children=set()
    stats=Counter()
    plies=0
    for r in records(path):
        require(set(r)==set('row starter parent target strategy suffix_plies white black'.split()),'C4 schema')
        require(type(r['row']) is int and type(r['starter']) is int,r['row'])
        flag,src,m,dst=pending.pop('S2/'+str(r['row']))
        require((r['starter'],r['parent'],r['target'])==(int(flag),src,dst) and dst not in children,r['row'])
        children.add(dst)
        for white,name in ((True,'white'),(False,'black')):
            b=game(white,r[name],dst)
            plies+=len(b.move_stack)
            if white==bit(flag):
                require(b.pop().uci()==m and key(b)==src,r['row'])
            else:
                remaining=r['suffix_plies']
                require(type(remaining) is int and remaining in (2,4) and r['strategy']=='early',r['row'])
                for _ in range(remaining):
                    b.pop()
                for _ in range(11):
                    b.pop()
                shuttle=b.pop()
                kind=b.piece_type_at(shuttle.from_square)
                require(kind in (chess.KNIGHT,chess.ROOK),r['row'])
                stats[flag,remaining,chess.piece_name(kind)]+=1
    require(not pending and before==digest(path),f'{len(pending)} missing, or changed file')
    print(before,len(children),'distinct children',plies,'plies + reflected',stats)


if __name__=='__main__':
    require(chess.__version__=='2.0.0',chess.__version__)
    verify(ROOT/'tracks/closure/c04_k_pair_castle_exits/certificates.jsonl')
