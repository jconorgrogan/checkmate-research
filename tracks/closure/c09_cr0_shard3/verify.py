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

# Verifies the interior hypotheses for each compressed proof, using the
# same C0 reachability characterization as the C++ ledger.
def frame_ids():
    from itertools import product
    result = {}
    for p in product(range(4), repeat=4):
        if any(p.count(t) + sum(i >= 2 for i in wing) > 2
               for t, wing in [(2, p[2:]), (3, p[:2])]):
            continue
        for q in product(range(2), repeat=2):
            for r in product(*(range((2, 3, 1, 1)[i]) for i in p)):
                for k in product(*(range(i+1) for i in q)):
                    result[p, q, r, k] = len(result)
    assert len(result) == 16875
    return result

IDS = frame_ids()
EDEN = set()
for fen in Path('eden.txt').read_text().splitlines():
    EDEN.update((fen, key(chess.Board(fen).mirror())))
assert len(EDEN) == 1860

def interior(b, st):
    assert b.is_valid() and not b.castling_rights and not b.has_legal_en_passant()
    assert len(b.checkers()) < 2 and key(b) not in EDEN
    p, r, q, k = [], [], [], []
    for color, flip in ((True, 0), (False, 56)):
        pieces = lambda pt: {i ^ flip for i in b.pieces(pt, color)}
        pawns, rooks = pieces(chess.PAWN), pieces(chess.ROOK)
        assert len(pawns) == 8 and set(range(9, 15)) <= pawns
        assert pieces(chess.BISHOP) == {2, 5} and len(rooks) == 2
        assert pieces(chess.QUEEN) in (set(), {3})
        q.append(int(not pieces(chess.QUEEN)))
        k.append(4 - (b.king(color) ^ flip))
        for corner, adj, home, pushed, seal in [(0,1,8,16,17), (7,6,15,23,22)]:
            if home in pawns:
                p.append(0)
            elif pushed in pawns:
                p.append(1)
            else:
                assert seal in pawns and adj in rooks and b.piece_type_at(corner ^ flip) == chess.KNIGHT
                p.append(2 if b.color_at(corner ^ flip) else 3)
            r.append(next(j for j, sq in enumerate((corner, adj, home)) if sq in rooks))
    assert len(b.pieces(chess.KNIGHT, True)) == 2 - sum(i >= 2 for i in p[2:])
    assert len(b.pieces(chess.KNIGHT, False)) == 2 - sum(i >= 2 for i in p[:2])
    phi = sum(k) + int(not b.turn) + (p[0] >= 2) + (p[3] >= 2)
    phi += sum((a == 0 and d == 1) or (a == 1 and d == 0) for a,d in zip(p,r))
    phi += (b.knights & chess.BB_LIGHT_SQUARES).bit_count()
    assert phi % 2 == int(st), (key(b), st)
    if st == '1':
        p = [i if i < 2 else 5-i for i in p[2:] + p[:2]]
        r, k, q = r[2:] + r[:2], k[::-1], q[::-1]
    r = [0 if i >= 2 else j for i,j in zip(p,r)]
    return IDS[tuple(p),tuple(q),tuple(r),tuple(k)]

def edge(frame, st, src, move, target):
    b = chess.Board(src)
    assert st in ('0','1') and b.turn and key(b) == src
    assert interior(b, st) == int(frame)
    assert key(play(b, move)) == target and b.is_valid() and not b.has_legal_en_passant()
    return b

def proof(frame, st, src, move, target, base, line):
    edge(frame, st, src, move, target)
    a = chess.Board(base)
    interior(a, str(1-int(st)))
    assert key(play(a,line)) == target and a.is_valid()

def rules():
    seen = collections.Counter()
    for st, move, src, target, w, b in rows(out/'rules.tsv'):
        head, last = w.rsplit(' ',1)
        p = play(start(st), head)
        assert key(p) == src and last == move and key(play(p,last)) == target
        assert key(play(start(1-int(st)),b)) == target
        seen[move] += 1
    assert set(seen) == {'c2b3','f2g3','c6b8','f6g8','c7b6','f7g6','c3b1','f3g1'}
    print('dual wing replays', sum(seen.values()), seen)

def check(args):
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
    if args.rules:
        rules()
    if args.regressions_only:
        return
    status=json.loads((out/'status.json').read_text())
    lo, hi = status['frame_start'], status['frame_end']
    assert 0 <= lo <= hi < 16875
    if args.frame_start is not None:
        assert args.frame_start == lo
    if args.frame_end is not None:
        assert args.frame_end == hi
    tags = set()
    examples = 0
    moves = set()
    for tag, seq, frame, st, src, move, target, base, line in rows(out/'examples.tsv'):
        examples += 1
        assert lo <= int(frame) <= hi
        proof(frame, st, src, move, target, base, line)
        p = play(start(st), seq)
        assert key(p)==src and p.is_valid()
        m = chess.Move.from_uci(move)
        moves.add((p.piece_at(m.from_square).symbol(),p.is_capture(m)))
        assert key(play(p,move))==target and not p.has_legal_en_passant()
        if int(tag)==0:
            assert p.ep_square is not None
        if int(tag)==5:
            assert p.is_check()
        tags.add(int(tag))
    print('exit classes',sorted(tags),'moves',sorted(moves),flush=True)
    if lo==0 and hi==16874:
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
    assert len(ref)==16875 and len(data)==status['frames']==hi-lo+1
    assert {int(r[0]) for r in data} == set(range(lo,hi+1))
    seeds, gaps = collections.Counter(), collections.Counter()
    for record in rows(out/'seeds.tsv'):
        proof(*record)
        seeds[int(record[0])] += 1
    for record in rows(args.open_file or out/'open.tsv'):
        edge(*record)
        gaps[int(record[0])] += 1
    sums=[0]*16
    for r in data:
        assert r[:11]==ref[int(r[0])][:11]
        v=list(map(int,r))
        assert len(v)==16 and min(v)>=0
        assert v[14]==seeds[v[0]] and v[15]==gaps[v[0]]
        assert sum(v[5:7])==sum(v[11:])
        sums=[i+j for i,j in zip(sums,v)]
    assert sum(sums[3:5])==status['reached']
    assert sum(sums[5:7])==status['exits']==status['both']//2
    assert sum(sums[7:9])==status['dp']
    assert sums[10]==status['returns']
    assert sums[14]==status['seeds']==sum(seeds.values())
    assert sums[15]==status['open']==status['open_roots']==sum(gaps.values())
    assert status['exits_closed']==status['exits']-status['open']
    if status['frames']==16875:
        assert [status[k] for k in ('reached','exits','dp','returns')] == [
            2079173445,28061184465,10120119148,70500]
    status.update(chess=chess.__version__, classes=sorted(tags), examples=examples,
                  regressions=dict(kinds), prefixes=len(prefixes), split=sums[11],
                  prepay=sums[12], propagated=sums[13], closed=not sums[15])
    print(status,flush=True)
    (out/'verified.json').write_text(json.dumps(status,indent=2)+'\n')
    if not args.allow_open:
        assert not status['open'], 'unresolved edges'

if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('Python assertions required')
    parser = argparse.ArgumentParser()
    parser.add_argument('--regressions-only', action='store_true')
    parser.add_argument('--rules', action='store_true')
    parser.add_argument('--allow-open', action='store_true')
    parser.add_argument('--frame-start',type=int)
    parser.add_argument('--frame-end',type=int)
    parser.add_argument('--open-file',type=Path)
    parser.add_argument('--out-dir',type=Path,default=out)
    args = parser.parse_args()
    out = args.out_dir
    check(args)
