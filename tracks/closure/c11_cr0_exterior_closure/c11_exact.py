"""Run after the C++ fast path. No depth, time or node cutoff.
Usage: python c11_exact.py edges.tsv fast.proofs final.proofs residual.json
"""
from collections import deque
import json,sys
import chess as C
from c11_verify import verify,rows,reached,key,start,play

def interior(p,t):
    try: reached(p,t)
    except AssertionError: return False
    return True

def parents(b):
    """All zero-rights legal-key predecessors, including uncaptures,
    unpromotions, double pushes and EP (as last move and as prior field)."""
    assert not b.castling_rights
    goal=key(b)
    us=not b.turn
    step=8 if us else -8
    victims=[None]+[C.Piece(i,b.turn) for i in range(1,6)]
    if b.occupied_co[b.turn].bit_count()==16:victims=[None]
    for dst in C.scan_forward(b.occupied_co[us]):
        pt=b.piece_type_at(dst)
        forms=[pt]
        if pt in (2,3,4,5) and dst//8==(7 if us else 0):forms.append(C.PAWN)
        for original in forms:
            if original==C.PAWN:
                cells=C.BB_PAWN_ATTACKS[not us][dst] | (1<<(dst-step))
                if dst//8==(3 if us else 4):cells|=1<<(dst-2*step)
            else: cells=b.attacks_mask(dst)
            for src in C.scan_forward(cells & ~b.occupied):
                m=C.Move(src,dst,promotion=pt if original!=pt else None)
                for victim in victims:
                    if original==C.PAWN and victim and src%8==dst%8:continue
                    p=b.copy(stack=False)
                    p.turn=us
                    p.remove_piece_at(dst)
                    p.set_piece_at(src,C.Piece(original,us))
                    if victim:p.set_piece_at(dst,victim)
                    ep_move=original==C.PAWN and not victim and src%8!=dst%8
                    if ep_move:
                        if dst//8!=(5 if us else 2) or p.piece_at(dst-step):continue
                        p.set_piece_at(dst-step,C.Piece(C.PAWN,not us))
                    # A non-EP last move is legal independently of a prior EP field.
                    p.ep_square=dst if ep_move else None
                    if not p.is_legal(m):continue
                    y=p.copy(stack=False);y.push(m)
                    if key(y)!=goal:continue
                    if p.is_valid():yield p.copy(stack=False),m
                    if not ep_move:
                        for j in range(8):
                            p.ep_square=(40 if us else 16)+j
                            if p.has_legal_en_passant() and p.is_valid():
                                yield p.copy(stack=False),m

def opposite(z,want):
    """Finite reverse BFS to the opposite reached set. If a path exists,
    stop at its first attachment. Exhaustion is required for a negative."""
    todo=deque([z])
    successor={z:None}
    while todo:
        k=todo.popleft()
        b=C.Board(k)
        if interior(b,want):
            base=k;line=[]
            while successor[k]:
                m,k=successor[k];line.append(m.uci())
            q=' '.join(line)
            assert key(play(b,q))==z
            return (base,q),len(successor)
        for p,m in parents(b):
            pk=key(p)
            if pk not in successor:
                successor[pk]=(m,k)
                todo.append(pk)
    return None,len(successor)

def forward(z,t,known,lookup):
    """Exact closure modulo forward-closed P. Canonical output is White-start."""
    todo=deque([z]);states={};cuts={};tested=set()
    while todo:
        x=todo.popleft()
        if x in tested:continue
        tested.add(x)
        b=C.Board(x)
        assert not b.castling_rights and b.is_valid()
        mate=b.is_checkmate()
        if x in known:
            cuts[x]=dict(known=True,mate=mate)
            continue
        ans,n=lookup(x,1-t)
        if ans is not None:
            cuts[x]=dict(base=ans[0],line=ans[1],mate=mate)
            continue
        assert not interior(b,t),'ancestor restriction violated'
        moves={}
        for m in b.legal_moves:
            b.push(m);y=key(b);b.pop()
            moves[m.uci()]=y
            if y not in tested:todo.append(y)
        states[x]=dict(mate=mate,terminal=not moves,reverse_nodes=n,moves=moves)
    return dict(root=z,starter=t,states=states,cuts=cuts,
                mates=sum(v['mate'] for v in states.values()))

def main(src,fast,final,residual):
    verify(src,fast,True)
    known=set()
    for i,t,h,m,x,a,q,r in rows(fast):
        if r!='OPEN':known.update((x,key(C.Board(x).mirror())))
    cache={}
    def lookup(x,t):
        if (x,t) not in cache:cache[x,t]=opposite(x,t)
        return cache[x,t]
    graphs=[]
    with open(final,'w') as out:
        for row in rows(fast):
            i,t,h,m,x,a,q,r=row
            if r=='OPEN':
                ans,n=lookup(x,1-int(t))
                if ans is None:
                    graph=forward(x,int(t),known,lookup)
                    assert x in graph['states']
                    graphs.append(graph)
                else:
                    row[5:]=[*ans,'exact']
            print(*row,sep='\t',file=out)
    verify(src,final,True)
    with open(residual,'w') as f:json.dump(graphs,f)
    print('exhausted roots',len(graphs),'graphs with mates',sum(bool(g['mates']) for g in graphs))
if __name__=='__main__':main(*sys.argv[1:])
