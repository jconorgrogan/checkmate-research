"""Independent move and ledger checks. Run locally on the compute host."""
import argparse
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

def reached(b, st):
    """Check the same interior/parity premise independently of C++."""
    assert b.is_valid() and not b.castling_rights and not b.has_legal_en_passant()
    assert len(b.checkers()) < 2 and key(b) not in missing
    phi = int(not b.turn)
    for color in (chess.WHITE, chess.BLACK):
        def sq(s):
            return chess.parse_square(s) ^ (0 if color else 56)
        def men(pt):
            return set(b.pieces(pt, color))
        k = b.king(color)
        assert k in (sq('d1'), sq('e1'))
        phi ^= int(k == sq('d1'))
        assert men(chess.QUEEN) in (set(), {sq('d1')})
        assert men(chess.BISHOP) == {sq('c1'),sq('f1')}
        pawns, rooks = men(chess.PAWN), men(chess.ROOK)
        assert len(pawns)==8 and len(rooks)==2
        assert {sq(f+'2') for f in 'bcdefg'} <= pawns
        for f, g in [('a','b'),('h','g')]:
            corner, adj, home = sq(f+'1'), sq(g+'1'), sq(f+'2')
            if home in pawns:
                assert rooks & {corner,adj}
                phi ^= int(adj in rooks)
            elif sq(f+'3') in pawns:
                assert rooks & {corner,adj,home}
                phi ^= int(corner in rooks)
            else:
                seal = sq(g+'3')
                assert seal in pawns and adj in rooks and b.piece_type_at(corner)==chess.KNIGHT
                phi ^= (chess.square_file(seal)+chess.square_rank(seal)) & 1
                assert len(b.pieces(chess.KNIGHT, not color)) < 2
        seals = sum(sq(g+'3') in pawns for g in 'bg')
        assert len(b.pieces(chess.KNIGHT, not color)) == 2-seals
        for n in men(chess.KNIGHT):
            phi ^= (chess.square_file(n)+chess.square_rank(n)) & 1
    assert phi==int(st), (key(b),st,phi)

def edge(row):
    frame, st, src, move, target = row
    b = chess.Board(src)
    reached(b,st)
    assert b.turn and key(play(b,move))==target and b.is_valid()
    return b

def proof(row, mirror=False):
    frame, st, src, move, target, base, line = row
    b = edge(row[:5])
    a = chess.Board(base)
    reached(a,1-int(st))
    assert key(play(a,line))==target and a.is_valid()
    if mirror:
        def flip(seq):
            return ' '.join(u[0]+str(9-int(u[1]))+u[2]+str(9-int(u[3]))+u[4:] for u in seq.split())
        a = chess.Board(base).mirror()
        reached(a,st)
        assert key(play(a,flip(line)))==key(b.mirror())
        assert key(play(chess.Board(src).mirror(),flip(move)))==key(b.mirror())

missing = set()
for fen in Path('eden.txt').read_text().splitlines():
    missing.update([fen,key(chess.Board(fen).mirror())])
assert len(missing)==1860

def check(args):
    status=json.loads((out/'status.json').read_text())
    ids=set(range(status['frame_start'],status['frame_end']+1))
    full_run=len(ids)==16875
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
    assert len(reg)==94 and kinds == {'G':10, 'E':84}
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
        assert int(frame) in ids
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
        reached(a,1-int(st))
        assert key(play(a,line))==target and a.is_valid()
        tags.add(int(tag))
    print('exit classes',sorted(tags),'moves',sorted(moves),flush=True)
    if full_run:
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
    assert sum(counts.values())==status["returns"]
    print('all sealed returns (normalized)',counts,flush=True)
    ref={int(r[0]):r for r in list(rows('reference.tsv'))[1:]}
    data=list(rows(out/'frames.tsv'))[1:]
    assert len(data)==len({r[0] for r in data})==status['frames']
    assert {int(r[0]) for r in data}==ids
    by_id = {int(r[0]):list(map(int,r)) for r in data}
    sums=[0]*16
    for r in data:
        assert r[:11]==ref[int(r[0])][:11]
        v=by_id[int(r[0])]
        assert sum(v[5:7])==sum(v[11:])
        sums=[i+j for i,j in zip(sums,v)]
    assert sums[2]==status['boards']
    assert sum(sums[3:5])==status['reached']
    assert sum(sums[5:7])==status['exits'] and status['both']==2*status['exits']
    assert sums[11:14]==[status[k] for k in ('split','prepay','propagated')]
    assert sum(sums[7:9])==status['dp']
    assert sums[10]==status['returns']
    if full_run:
        assert (status['reached'],status['exits'],status['dp'],status['returns']) == (
            2079173445,28061184465,10120119148,70500)
    seeds, opens, rules = collections.Counter(), collections.Counter(), collections.Counter()
    for row in rows(out/'seeds.tsv'):
        assert len(row)==7 and int(row[0]) in ids
        if args.all_seeds:
            proof(row)
        seeds[int(row[0])] += 1
    for name,*row in rows(out/'rules.tsv'):
        assert name in ('PxN','NxR') and int(row[0]) in ids
        proof(row,mirror=True)
        rules[name] += 1
    assert rules['PxN']==status['pxn'] and rules['NxR']==status['nxr']
    for row in rows(args.open_out):
        edge(row)
        opens[int(row[0])] += 1
    assert sums[14]==status['seeds']==sum(seeds.values())
    assert sums[15]==status['open']==sum(opens.values())
    for i in ids:
        assert (seeds[i],opens[i])==tuple(by_id[i][14:])
    status.update(chess=chess.__version__, classes=sorted(tags), regressions=dict(kinds),
                  split=sums[11], prepay=sums[12], propagated=sums[13], closed=not sums[15],
                  examples=sum(1 for _ in rows(out/'examples.tsv')), all_seeds_replayed=args.all_seeds)
    print(status,flush=True)
    (out/'verified.json').write_text(json.dumps(status,indent=2)+'\n')
    assert not status['open'], f'unresolved edges, see {args.open_out}'

if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('verification requires assertions')
    parser=argparse.ArgumentParser()
    parser.add_argument('--open-out',type=Path,default=out/'open.tsv')
    parser.add_argument('--all-seeds',action='store_true')
    check(parser.parse_args())
