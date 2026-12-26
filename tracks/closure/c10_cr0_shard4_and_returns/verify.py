"""Independent move and ledger checks. Run locally on the compute host."""
import json
import csv
import collections
from pathlib import Path
import chess

out = Path('out')
def rows(name):
    with open(name) as f:
        yield from csv.reader(f, delimiter='\t')

def key(b):
    return ' '.join(b.fen(en_passant='legal').split()[:4])

def start(side, full=False):
    b = chess.Board()
    b.turn = not int(side)
    if not full:
        b.castling_rights = 0
    return b

def play(b, seq):
    for u in seq.split():
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), (key(b), u)
        b.push(m)
    return b

def check():
    kinds = collections.Counter()
    reg = list(rows(out/'regression.tsv'))
    for i, (name, src, move, target, w, g) in enumerate(rows('cases.tsv')):
        full = name.startswith('G')
        assert reg[i] == [name, 'full' if full else 'pure', target]
        for side, seq in enumerate((w, g)):
            b = start(side, full)
            if not full and side == 0:
                head, last = seq.rsplit(' ', 1)
                assert last == move and key(play(b, head)) == src
                seq = last
            assert key(play(b, seq)) == target and b.is_valid() and not b.castling_rights
        kinds[name[0]] += 1
    assert kinds == {'G':10, 'E':84}
    prefixes = set()
    for f, t, seq in rows(out/'prefixes.tsv'):
        goal = start(1-int(t))
        goal.remove_piece_at(48+int(f))
        assert key(play(start(t), seq)) == key(goal)
        prefixes.add((f,t))
    assert len(prefixes)==16
    print('chess', chess.__version__, kinds, 'prefixes', len(prefixes), flush=True)
    assert len(reg)==94
    return dict(regressions=dict(kinds),prefixes=len(prefixes),chess=chess.__version__)

def raw(b):
    return ' '.join(b.fen(en_passant='fen').split()[:4])

eden = set(Path('eden.txt').read_text().splitlines())
eden.update([key(chess.Board(f).mirror()) for f in eden])
assert len(eden)==1860

def cage(fen, st):
    b=chess.Board(fen)
    assert b.is_valid() and not b.castling_rights and b.ep_square is None
    assert len(b.checkers()) < 2 and fen not in eden
    phi=int(not b.turn) ^ ((b.knights & chess.BB_LIGHT_SQUARES).bit_count() & 1)
    for col, flip in ((True,0),(False,56)):
        def squares(pt):
            return {x^flip for x in b.pieces(pt,col)}
        k=b.king(col)^flip
        assert k in (3,4) and (not squares(chess.QUEEN) or (squares(chess.QUEEN)=={3} and k==4))
        assert squares(chess.BISHOP)=={2,5}
        phi ^= int(k==3)
        r=squares(chess.ROOK)
        p=squares(chess.PAWN)
        assert len(r)==2 and len(p)==8 and set(range(9,15))<=p
        seals=0
        for a in (0,7):
            c=a^1
            if a+8 in p:
                assert r & {a,c}
                phi ^= int(c in r)
            elif a+16 in p:
                assert r & {a,c,a+8}
                phi ^= int(a in r)
            else:
                assert c+16 in p and c in r and b.piece_type_at(a^flip)==chess.KNIGHT
                phi ^= int((col and a==0) or (not col and a==7))
                seals+=1
        assert len(b.pieces(chess.KNIGHT,not col))==2-seals
    assert phi==int(st), (fen,st,phi)
    return b

def edge(st,src,move,target):
    b=cage(src,st)
    assert b.turn
    m=chess.Move.from_uci(move)
    assert b.piece_type_at(m.from_square)==chess.PAWN or b.is_capture(m)
    assert key(play(b,move))==target and b.is_valid() and not b.has_legal_en_passant()
    return b

def verify_return(row):
    frame,st,src,m,y,base,line,alt,path,clear=row
    b=edge(st,src,m,y)
    assert m in ('b3a4','g3h4') and b.ep_square is None
    dst=chess.Move.from_uci(m).to_square
    assert not b.piece_at(dst-8) and not b.piece_at(dst-16)
    for side,f,seq in ((int(st),base,line),(1-int(st),alt,path)):
        p=cage(f,side)
        first,wait,cap,*rest=seq.split()
        assert first==('a2b3' if dst==24 else 'h2g3') and cap==m
        assert p.piece_type_at(dst)==p.piece_type_at(dst-8+(1 if dst==24 else -1))==chess.KNIGHT
        play(p,first+' '+wait)
        if side==int(st):
            assert key(p)==src
        assert raw(play(p,' '.join([cap]+rest)))==y
    b.ep_square=dst-8
    assert b.is_valid() and not b.has_legal_en_passant()
    assert len(clear.split())==4 and raw(play(b,clear))==y
    return int(frame),st,src,m

def verify_dp(row):
    frame,st,src,m,tag,y=row
    p=edge(st,src,m,y)
    assert p.ep_square is not None and raw(p)==tag and tag!=y
    return int(frame),int(st)

def verify_raw(row):
    kind,frame,st,src,m,y,f,seq=row
    assert m in ('a3a4','h3h4')
    p=edge(st,src,m,y)
    assert raw(p)==y
    if kind=='cycle':
        q=chess.Board(f)
        assert q.is_valid() and q.ep_square==chess.parse_square(m[:2]) and key(q)==y
        assert len(seq.split())==4 and raw(play(q,seq))==y
    else:
        q=cage(f,1-int(st))
        first,*tail=seq.split()
        assert first==m[0]+'2'+m[2:]
        play(q,first)
        assert q.ep_square is not None and not q.has_legal_en_passant()
        if kind=='delay':
            assert len(tail)==2 and raw(play(q,' '.join(tail)))==y
        else:
            assert kind=='A+' and not tail and key(q)==y and raw(q)!=y
            moves=set(p.legal_moves)
            assert moves==set(q.legal_moves)
            for mv in moves:
                p.push(mv)
                q.push(mv)
                assert raw(p)==raw(q)
                p.pop()
                q.pop()
            return kind,int(frame),key(p.mirror()) if int(st) else y,len(moves)
    return kind,int(frame),y,0

def boundary(pool,ref,only):
    name='returns' if only else 'boundary'
    summary=json.loads((out/(name+'.json')).read_text())
    counts=collections.Counter()
    unique=set()
    for i,st,src,m in pool.imap_unordered(verify_return,rows(out/'returns.tsv'),chunksize=200):
        assert (st,src,m) not in unique
        unique.add((st,src,m))
        counts[i]+=1
    assert len(unique)==summary['returns']==70500 and not summary['leaks']
    assert all(counts[i]==int(v[10]) for i,v in ref.items())
    print('verified return witnesses',len(unique),flush=True)
    if only:
        return summary
    samples=list(pool.imap_unordered(verify_dp,rows(out/'dp.tsv'),chunksize=200))
    expected={(i,s) for i,v in ref.items() for s in (0,1) if int(v[7+s])}
    assert len(samples)==len(expected) and set(samples)==expected
    plus=set()
    replies=0
    methods=collections.Counter()
    for kind,i,y,n in pool.imap_unordered(verify_raw,rows(out/'raw.tsv'),chunksize=100):
        methods[i,kind]+=1
        if kind=='A+':
            plus.add(y)
            replies+=n
    assert plus=={v[0] for v in list(rows('a_plus_r3_cleanroom.tsv'))[1:]}
    assert len(plus)==780 and replies==20278
    totals=collections.Counter()
    seen=set()
    for row in list(rows(out/'boundary_frames.tsv'))[1:]:
        i,w,b,mer,ret,fast,cyc,delay,ap,leaks=map(int,row)
        assert i not in seen and row[1:5]==ref[i][7:11]
        seen.add(i)
        assert mer+ret==fast+cyc+delay+ap and not leaks
        assert (cyc-ret,delay,ap)==tuple(methods[i,k] for k in ('cycle','delay','A+'))
        totals.update(dict(dpW=w,dpB=b,dp=w+b,merge=mer,returns=ret,fast=fast,
                           cycles=cyc,delay=delay,Aplus=ap))
    assert seen==ref.keys() and all(summary[k]==v for k,v in totals.items())
    assert totals['dp']==10120119148 and summary['effective_ep']==0
    summary.update(samples=len(samples),replies=replies)
    print(summary,flush=True)
    return summary

def tag_for(src,move):
    b=chess.Board(src)
    m=chess.Move.from_uci(move)
    a,d=m.from_square,m.to_square
    pt,victim=b.piece_type_at(a),b.piece_type_at(d)
    def sealed(c):
        return (b.piece_type_at(c)==chess.KNIGHT and b.piece_type_at(c^1)==chess.ROOK
                and b.piece_type_at((c^1)^16)==chess.PAWN and
                b.color_at((c^1)^16)==(c<8) and b.piece_type_at(c^8)!=chess.PAWN)
    if pt==chess.PAWN:
        if d-a==16:
            return 0
        if a in (17,22):
            return 8
        if a%8 in (0,7):
            if d-a!=8:
                return 9
            return 6 if b.piece_at(a-8) else 1
        return 10 if a%8==5 else 11
    if victim==chess.BISHOP:
        return 4 if sealed(56 if d==58 else 63) else 7
    if victim==chess.ROOK:
        return 3
    if victim==chess.KNIGHT:
        return 8 if pt==chess.ROOK and d in (0,7) and sealed(d) else 2
    assert victim==chess.PAWN and pt==chess.KNIGHT
    if b.gives_check(m):
        return 5
    if any((a==c or d==((c^1)^16)) and sealed(c) for c in (0,7,56,63)):
        return 8
    return 9 if d%8 in (0,7) else 10 if d%8==5 else 11

def seed(row):
    i,st,src,m,y,f,line=row
    edge(st,src,m,y)
    assert key(play(cage(f,1-int(st)),line))==y
    return int(i)

def shard(ref,gaps,pool):
    status=json.loads((out/'status.json').read_text())
    lo,hi=status['lo'],status['hi']
    tags=set()
    for tag,seq,*r in rows(out/'examples.tsv'):
        i,st,src,m,y,f,line=r
        assert lo<=seed(r)<=hi
        assert key(play(start(st),seq))==src
        t=int(tag)
        if t==12:
            assert m in ('b3a4','g3h4') and tag_for(src,m)==8
        elif t in (13,14):
            assert chess.Board(src).piece_type_at(chess.parse_square(m[:2]))==(chess.KING if t==13 else chess.ROOK)
        else:
            assert tag_for(src,m)==t,(tag,src,m)
        tags.add(t)
    print('exit classes and special tags',sorted(tags),flush=True)
    if (lo,hi) in ((12657,16874),(0,16874)):
        assert tags==set(range(15))
    seen=set()
    sums=collections.Counter()
    byframe={}
    for r in list(rows(out/'frames.tsv'))[1:]:
        i=int(r[0])
        assert i not in seen and r[:11]==ref[i][:11]
        seen.add(i)
        v=list(map(int,r))
        assert sum(v[5:7])==sum(v[11:])
        byframe[i]=v[14:]
        sums.update(dict(reached=sum(v[3:5]),exits=sum(v[5:7]),dp=sum(v[7:9]),returns=v[10],
                         split=v[11],prepay=v[12],propagated=v[13],seeds=v[14],open=v[15]))
    assert seen==set(range(lo,hi+1)) and len(seen)==status['frames']
    for k in ('reached','exits','dp','returns','seeds','open'):
        assert sums[k]==status[k]
    assert status['both']==2*sums['exits']
    for i,st,src,m,y in rows(gaps):
        edge(st,src,m,y)
        tag_for(src,m)
        byframe[int(i)][1]-=1
    for i in pool.imap_unordered(seed,rows(out/'seeds.tsv'),chunksize=80):
        byframe[i][0]-=1
    assert all(v==[0,0] for v in byframe.values())
    status.update(sums,classes=sorted(tags),closed=not sums['open'])
    print(status,flush=True)
    return status

if __name__=='__main__':
    import argparse
    import multiprocessing
    if not __debug__:
        raise RuntimeError('Python assertions required')
    parser=argparse.ArgumentParser()
    parser.add_argument('--mode',choices=['regress','returns','boundary','shard','all'],default='all')
    parser.add_argument('--workers',type=int,default=4)
    parser.add_argument('--open-out',default=out/'open_shard4.tsv',type=Path)
    args=parser.parse_args()
    result=check()
    ref={int(r[0]):r for r in list(rows('reference.tsv'))[1:]}
    assert len(ref)==16875
    with multiprocessing.Pool(args.workers) as pool:
        if args.mode in ('all','shard'):
            result['shard']=shard(ref,args.open_out,pool)
        if args.mode in ('all','returns','boundary'):
            result['boundary']=boundary(pool,ref,args.mode=='returns')
    dest='verified.json' if args.mode=='all' else 'verified_'+args.mode+'.json'
    (out/dest).write_text(json.dumps(result,indent=2)+'\n')
    if result.get('shard',{}).get('open'):
        raise SystemExit('unresolved roots in '+str(args.open_out))
