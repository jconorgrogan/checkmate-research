import csv,sys
from pathlib import Path
import chess
import verify

def check(src):
    lines=0
    for row in csv.reader(Path(src).open(),delimiter='\t'):
        _,s,d,tag,f,move,end=row
        assert d=='2' and move=='a8a3'
        b=verify.parse(f)
        verify.play(b,move)
        assert verify.key(b)==end
        base=verify.parse(f)
        for i,j in [('a3','a2'),('a8','b8'),('b6','a7')]:
            base.set_piece_at(verify.A(j),base.remove_piece_at(verify.A(i)))
        base.set_piece_at(chess.B6,chess.Piece(chess.KNIGHT,True))
        assert base.is_valid() and verify.phase(base)!=int(s)
        t=base.mirror()
        for token in 'a7b6 a2a3 b8a8 a3a4 a8b8 a4a5 b8a8 a5a6 a8b8 a6a7 h7h8 a7a8r h8h7 a8a4 b8a8 a4a3 a8a3'.split():
            m=chess.Move.from_uci(token)
            verify.play(base,token)
            verify.play(t,chess.Move(m.from_square^56,m.to_square^56,m.promotion).uci())
            assert verify.key(t,'fen')==verify.key(base.mirror(),'fen')
        assert verify.key(base)==end
        lines+=1
    assert lines==6
    print(lines,'a-file promotion joins replayed in both orientations with chess',chess.__version__)

if __name__=='__main__':
    check(sys.argv[1])
