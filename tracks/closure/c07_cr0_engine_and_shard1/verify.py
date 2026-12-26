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
    tags = set()
    moves = set()
    for tag, seq, frame, st, src, move, target, base, line in rows(out/'examples.tsv'):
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
    assert tags >= set(range(13)) and {('K',True),('R',True),('N',True),('P',True),('P',False)} <= moves
    counts = collections.Counter()
    for st, src, move, target in rows(out/'returns.tsv'):
        b = chess.Board(src)
        assert move in ('b3a4','g3h4') and b.is_valid()
        m=chess.Move.from_uci(move)
        assert b.piece_at(m.from_square)==chess.Piece(chess.PAWN,True)
        assert b.piece_at(m.to_square)==chess.Piece(chess.KNIGHT,False)
        assert key(play(b,move))==target and b.ep_square is None
        assert all(not b.piece_at(m.to_square-d) for d in (8,16))
        counts[st]+=1
    assert sum(counts.values())==70500
    print('all sealed returns (normalized)',counts,flush=True)
    ref={int(r[0]):r for r in list(rows('reference.tsv'))[1:]}
    data=list(rows(out/'frames.tsv'))[1:]
    assert len(data)==len(ref)==len({r[0] for r in data})==16875
    sums=[0]*16
    for r in data:
        assert r[:11]==ref[int(r[0])][:11]
        v=list(map(int,r))
        assert sum(v[5:7])==sum(v[11:])
        sums=[i+j for i,j in zip(sums,v)]
    status=json.loads((out/'status.json').read_text())
    assert sum(sums[3:5])==status['reached']==2079173445
    assert sum(sums[5:7])==status['exits']==28061184465
    assert sum(sums[7:9])==status['dp']==10120119148
    assert sums[10]==status['returns']==70500
    assert sums[14]==status['seeds']==sum(1 for _ in rows(out/'seeds.tsv'))
    assert sums[15]==status['open']==sum(1 for _ in rows(out/'open.tsv'))
    status.update(chess=chess.__version__, classes=sorted(tags), regressions=dict(kinds),
                  split=sums[11], prepay=sums[12], propagated=sums[13], closed=not sums[15])
    print(status,flush=True)
    (out/'verified.json').write_text(json.dumps(status,indent=2)+'\n')
    assert not status['open'], 'unresolved edges, see out/open.tsv'

if __name__=='__main__':
    assert __debug__
    check()
