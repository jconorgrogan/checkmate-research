"""Construct C6 full-rights prefixes using separate knight tours, then
check all 16 full games and their mirrors. Export to the C15 directory."""
from audit_common import *
from itertools import chain
p=out(6)
strip='b1a3 g8h6 a1b1 h8g8 b1a1 g8h8 a3b1 h6g8'
def tour(path):
    path=path.split()
    path+=path[-2::-1]
    return [x+y for x,y in zip(path,path[1:])]

def prefix(white,s):
    a=board(s)
    order=[white,not white]
    replies=[]
    for actor,path,square in [(False,'g8 f6 e4 g3 f1','f1'),(False,'b8 a6 c5 e4 c3 d1','d1'),(True,'b1 a3 c4 e5 c6 d8','d8')]:
        if a.piece_at(chess.parse_square(square)):continue
        moves=tour(path)
        wait=tour('g8 h6' if actor else 'b1 a3')
        for i,u in enumerate(moves):
            replies.extend(u if who==actor else wait[i%2] for who in order)
    replies.extend(['g1f3'] if white else ['g8h6','g1f3','h6g8'])
    pre=strip.split() if white else list(chain.from_iterable((b,a) for a,b in zip(strip.split()[::2],strip.split()[1::2])))
    line=' '.join(pre+replies)
    game(white,line,s)
    return line

certs={}
for t,s,u,d in rows(p/'seeds.tsv',4):
    white=t=='1'
    history=prefix(white,s)+' '+u.strip()
    a=game(white,history,d)
    require(key(a,'raw')==d and (d,t) not in certs,d)
    certs[d,t]=history
require(len(certs)==16 and all((d,str(3-int(t))) in certs for d,t in certs),'coverage')
print('C6 full games',len(certs),'plies',sum(len(line.split()) for line in certs.values()))
ledger='target\twhite\tblack\n'+''.join('\t'.join([d,certs[d,'1'],certs[d,'2']])+'\n' for d,t in certs if t=='1')
(HERE/'post_root_games.tsv').write_text(ledger)
