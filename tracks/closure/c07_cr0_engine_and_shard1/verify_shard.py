"""Independent move and ledger checks. Run locally on the compute host."""
import json
import csv
import collections
from pathlib import Path
import chess

import argparse
args = argparse.ArgumentParser()
args.add_argument('--out-dir', type=Path, default=Path('out'))
args.add_argument('--shard-tag', default='')
opts = args.parse_args()
out = opts.out_dir
suffix = '_'+opts.shard_tag if opts.shard_tag else ''
def file(name, ext='tsv'):
    return out/(name+suffix+'.'+ext)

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
    tags = set()
    moves = set()
    for tag, seq, frame, st, src, move, target, base, line in rows(file('examples')):
        p = play(start(st), seq)
        assert key(p)==src and p.is_valid()
        m = chess.Move.from_uci(move)
        moves.add((p.piece_at(m.from_square).symbol(),p.is_capture(m)))
        assert key(play(p,move))==target and not p.has_legal_en_passant()
        if int(tag)==0:
            assert p.ep_square is not None
        if int(tag)==5:
            assert p.is_check()
        a = chess.Board(base)
        assert a.is_valid() and not a.castling_rights
        assert key(play(a,line))==target and a.is_valid()
        tags.add(int(tag))
    print('exit classes',sorted(tags),'moves',sorted(moves),flush=True)
    status=json.loads(file('stats','json').read_text())
    if status['frames']==16875:
        assert tags >= set(range(13)) and {('K',True),('R',True),('N',True),('P',True),('P',False)} <= moves
    counts = collections.Counter()
    for st, src, move, target in rows(file('returns')):
        b = chess.Board(src)
        assert move in ('b3a4','g3h4') and b.is_valid()
        m=chess.Move.from_uci(move)
        assert b.piece_at(m.from_square)==chess.Piece(chess.PAWN,True)
        assert b.piece_at(m.to_square)==chess.Piece(chess.KNIGHT,False)
        assert key(play(b,move))==target and b.ep_square is None
        assert all(not b.piece_at(m.to_square-d) for d in (8,16))
        counts[st]+=1
    assert sum(counts.values())==status['returns']
    print('all sealed returns (normalized)',counts,flush=True)
    ref={int(r[0]):r for r in list(rows('reference.tsv'))[1:]}
    data=list(rows(file('frames')))[1:]
    assert [int(r[0]) for r in data]==list(range(status['frame_start'],status['frame_end']+1))
    assert len(data)==status['frames']
    sums=[0]*16
    for r in data:
        v=list(map(int,r))
        a=ref[v[0]]
        b=ref[v[16]] if len(v)==17 else a
        assert r[:4]==a[:4] and r[5:9:2]==a[5:9:2] and r[4:9:2]==b[4:9:2]
        if len(v)==16:
            assert r[9:11]==a[9:11]
        assert sum(v[5:7])==sum(v[11:16])
        sums=[i+j for i,j in zip(sums,v)]
    assert sum(sums[3:5])==status['reached']
    assert sum(sums[5:7])==status['exits']
    assert sum(sums[7:9])==status['dp']
    assert sums[10]==status['returns']
    assert sums[11:16]==[status[k] for k in ('split','prepay','cover_hits','seeds','open')]
    assert sums[15]==sum(1 for _ in rows(file('open')))
    checked=collections.Counter()
    n=0
    for frame,st,src,move,target,base,line in rows(file('seeds')):
        p=chess.Board(src)
        q=chess.Board(base)
        assert p.is_valid() and q.is_valid() and not p.castling_rights and not q.castling_rights
        assert key(play(p,move))==key(play(q,line))==target and p.is_valid()
        n+=1
        if move in ('c2b3','f2g3','c6b8','f6g8'):
            h=chess.Board(src)
            m=chess.Move.from_uci(move)
            assert h.is_capture(m)
            expected=(chess.PAWN,chess.KNIGHT) if move[1]=='2' else (chess.KNIGHT,chess.ROOK)
            assert (h.piece_type_at(m.from_square),h.piece_type_at(m.to_square))==expected
            flip=lambda seq: ' '.join(u[0]+str(9-int(u[1]))+u[2]+str(9-int(u[3]))+u[4:] for u in seq.split())
            assert key(play(h.mirror(),flip(move)))==key(play(chess.Board(base).mirror(),flip(line)))==key(p.mirror())
            checked[move]+=1
            checked[flip(move)]+=1
    assert n==status['seeds']
    status.update(chess=chess.__version__, classes=sorted(tags), regressions=dict(kinds),
                  checked_captures=dict(checked), checked_seeds=n, closed=not sums[15])
    print(status,flush=True)
    file('verified','json').write_text(json.dumps(status,indent=2)+'\n')
    assert not status['open'], 'unresolved edges'

if __name__=='__main__':
    if not __debug__:
        raise RuntimeError("verification requires assertions")
    check()
