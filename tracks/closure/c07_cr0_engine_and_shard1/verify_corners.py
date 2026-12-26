"""Run after test_rules to replay the occupied-corner variants."""
from verify import rows, play, key
import chess

proofs=list(rows('test-out/corners.tsv'))
assert len(proofs)==8
for src,move,target,base,line in proofs:
    h=chess.Board(src)
    p=chess.Board(base)
    assert h.is_valid() and p.is_valid() and not h.castling_rights and not p.castling_rights
    assert key(play(h,move))==target==key(play(p,line)) and p.is_valid()
print('Occupied-corner branches and mirrors verified', len(proofs))
