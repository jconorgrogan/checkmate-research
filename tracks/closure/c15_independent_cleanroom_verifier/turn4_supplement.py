"""C2 frame obstructions and Raw FEN checks. Rehash C4 and integrated sources."""
from turn4_prior import *
for r in [Q,folder(2)/'release/results']:
    for i,(*_,fen) in enumerate(rows(r/'profile.tsv','i size states Q q gaps total capt solve fill floods filled calls expanded fen'),1):
        b=chess.Board(fen)
        require(not wings(b) and len(b.pieces(1,1))==8,fen)
    require(i==1264,i)
print('both sets of 1264 Core frames have both enemy bishop barriers')
def alternatives(b):
    side=not b.turn
    delta=16 if side else -16
    for dst in b.pieces(1,side):
        if dst//8!=(3 if side else 4):continue
        src=dst-delta
        if b.piece_at(src):continue
        a=b.copy(stack=False)
        a.turn=side
        a.remove_piece_at(dst)
        a.set_piece_at(src,chess.Piece(1,side))
        m=chess.Move(src,dst)
        if a.is_valid() and a.is_legal(m):
            a.push(m)
            require(key(a)==key(a,'legal')==key(b) and a.ep_square is not None,dst)
            yield src
stats=Counter()
for t,depth,cat,d,f,u in rows(Q/'plus.tsv',6):
    b=board(d)
    require(not wings(b) and not exact(b) and len(list(alternatives(b)))==1,d)
    stats[t,int(b.turn!=bit(t))]+=1
require(stats.total()==24522,stats)
print('raw additions with walls and alternative double push',stats)
m=folder(4)/'SHA256SUMS'
paths=set()
for line in m.read_text().splitlines():
    sha,name=line.split()
    p=(m.parent/name).resolve()
    require(p.is_relative_to(ROOT) and p not in paths and digest(p)==sha,name)
    paths.add(p)
print('C4 checksums',len(paths))
require(len(paths)==21,'manifest')
snapshot=read(HERE/'turn4_lean.json')
for rel,h in snapshot['inputs'].items():require(digest(LEAN/rel)==h,rel)
print('Lean sources and project files',len(snapshot['inputs']))
for r in (Q,folder(2)/'release/results'):
    paths.update(r.glob('*.tsv'))
    paths.add(r/'status.txt')
paths.update(P.glob('*.tsv'))
paths.update([Q/'summary.json',P/'result.json',P/'verify.log',P/'exterior.bin',P/'solve.log',P/'SHA256SUMS',INDEX,P.parent/'plan.log',P.parent/'reference.tsv',S2/'castle_open.tsv',S2/'core.tsv',m])
for i in (2,3,4,13):
    paths.update((ROOT/'reports/closure').glob(f'c{i:02}_*.md'))
ledger={str(p.relative_to(ROOT)):digest(p) for p in sorted(paths)}
(HERE/'turn4_inputs.json').write_text(json.dumps(ledger,indent=2)+'\n')
print('snapshot',len(ledger))
