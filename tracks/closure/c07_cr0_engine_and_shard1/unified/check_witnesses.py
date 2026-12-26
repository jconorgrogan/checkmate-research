"""Validate complete normalized histories and their rank/color/turn mirrors."""
import sys
from pathlib import Path
from collections import Counter
import chess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from audit_shard1 import inside, key, mirror, rows, table, sig, corners

assert __debug__
src=Path('out/open_full.tsv')
dst=Path('out/open_full_witnesses.tsv')
candidate=Path('unified/candidates.tsv')
raw=list(rows(src))
records=list(rows(candidate if '--publish' in sys.argv else dst))
assert len(raw)==8 and len(records)==9 and len({r[4] for r in raw})==8
assert records[0]==['scan_id','starter','source','move','landing','physical_id','opposite_base','repair_suffix','white_start_uci','black_start_uci']
owned=Counter()
total=0
def start(t):
    b=chess.Board()
    b.castling_rights=0
    b.turn=not t
    return b
def flip(m):
    return chess.Move(chess.square_mirror(m.from_square),chess.square_mirror(m.to_square),m.promotion)
def exact(a,b):
    assert key(a)==key(b) and a.ep_square==b.ep_square and a.castling_rights==b.castling_rights==0
def step(b,m):
    assert b.is_valid() and not b.castling_rights and b.is_legal(m),(key(b),m)
    assert not b.is_castling(m)
    b.push(m)
    assert b.is_valid() and not b.castling_rights
for orig,row in zip(raw,records[1:],strict=True):
    assert len(row)==10 and row[:5]==orig
    scan,t,srcfen,u,z,idx,basefen,suf,w,b=row
    t=int(t);scan=int(scan);idx=int(idx)
    h,i,p=inside(srcfen)
    base,_,other=inside(basefen)
    child=chess.Board(z)
    assert i==scan and p==t and other==1-t and h.turn and base.turn
    assert idx==(mirror[i] if t else i)
    owned[idx]+=1
    assert sig(child) not in corners and child.is_valid() and not child.turn
    assert not h.is_check() and not child.is_check() and not child.has_legal_en_passant()
    m=chess.Move.from_uci(u)
    assert u in ('f2g3','c2b3') and h.is_capture(m)
    assert h.piece_at(m.from_square)==chess.Piece(chess.PAWN,True)
    assert h.piece_at(m.to_square)==chess.Piece(chess.KNIGHT,False)
    assert not h.is_pinned(True,m.from_square)
    probe=h.copy();step(probe,m);exact(probe,child)
    # Test the rejected premature knight hop against the actual landing.
    hop=chess.Move.from_uci('h1f2' if u=='f2g3' else 'a1c2')
    step(probe,hop);assert probe.is_check()
    assert (h.occupied^base.occupied)==chess.BB_D1|chess.BB_E1
    assert h.kings^base.kings==chess.BB_D1|chess.BB_E1
    assert h.occupied & ~h.kings == base.occupied & ~base.kings
    assert all(h.piece_at(s)==base.piece_at(s) for s in range(64) if s not in (chess.D1,chess.E1))
    probe=base.copy();step(probe,m);step(probe,hop);assert not probe.is_check()
    assert not any(probe.piece_type_at(v.from_square)==chess.KNIGHT and not probe.is_capture(v) for v in probe.legal_moves)
    games=[w.split(),b.split()]
    assert len(suf.split())==21 and suf.split()[0]==u and games[t][-1]==u and games[1-t][-21:]==suf.split()
    for st,moves in enumerate(games):
        a=start(st);r=start(1-st)
        boundary=len(moves)-(1 if st==t else 21)
        for k,v in enumerate(moves):
            if k==boundary:exact(a,h if st==t else base)
            if k<=boundary:assert inside(key(a))[2]==st
            move=chess.Move.from_uci(v)
            step(a,move);step(r,flip(move))
            exact(a.mirror(),r)
        exact(a,child);exact(r,child.mirror())
        total+=len(moves)
    print('PASS',scan,t,idx,u,*map(len,games))
assert owned==Counter({v[0]:v[15] for v in table('out/frames_full.tsv') if v[15]})
print('python-chess',chess.__version__,'8/8 distinct landings; 16 complete games',total,'plies plus 16 mirrors',total,'plies; remaining 0')
if '--publish' in sys.argv:
    if dst.exists():assert dst.read_bytes()==candidate.read_bytes()
    else:
        with dst.open('xb') as f:f.write(candidate.read_bytes())
