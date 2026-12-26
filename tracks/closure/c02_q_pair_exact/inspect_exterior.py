import csv,sys
import chess
from pathlib import Path
from collections import Counter
import verify
D=Path(sys.argv[1])
for name in ('exterior','plus','minus'):
    cells=Counter()
    with (D/(name+'.tsv')).open() as f:
        for s,d,tag,dest,src,move in csv.reader(f,delimiter='\t'):
            b=verify.parse(dest)
            cells['keys']+=1
            if b.turn:cells['right turn']+=1
            if b.piece_at(chess.C1)==chess.Piece(chess.BISHOP,True):cells['Bc1']+=1
            if b.occupied & 14:cells['blocked']+=1
            if b.is_check():cells['check']+=1
            assert not verify.castle_endpoint(b)
            if name=='exterior':
                for m in list(b.legal_moves):
                    if b.piece_type_at(m.from_square)!=chess.PAWN or abs(m.from_square-m.to_square)!=16:continue
                    b.push(m)
                    assert b.ep_square is not None
                    assert not verify.castle_endpoint(b)
                    cells['raw double']+=1
                    cells['live']+=int(b.has_legal_en_passant())
                    b.pop()
    print(name,cells)
