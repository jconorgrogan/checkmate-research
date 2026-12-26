"""Prior-castle necessary conditions. Both domains normalized with White retaining rights."""
from turn4_k import *
Q=folder(2)/'pod_b_results'
def positions():
    with (P/'exterior.bin').open('rb') as f:
        for i,c,*_ in rows(INDEX,'index cr incoming_cr castle_uci'):
            f.seek(int(i)*40)
            b,t,*_=decode(f.read(40))
            require(t==int(c=='4') and wings(b) and not exact(b),i)
            yield 'Kk'[t],b
    stats=Counter()
    for t,depth,kind,s,src,u in rows(Q/'exterior.tsv',6):
        b=board(s)
        require(not exact(b) and b.king(False) in (59,60),s)
        ws=tuple(wings(b))
        stats[t,ws]+=1
        if ws:yield 'Qq'[int(t)],b
    print('Q q geometric breakdown',stats)
    require(stats.total()==14101 and sum(n for (t,w),n in stats.items() if w)==1775,'Q review')

@lru_cache(None)
def cost(p,white):
    # Last two ranks relative to start, plus possibly h4/h5/h6.
    home=1 if white else 6
    files=set(range(8))
    extra=[]
    for i in chess.scan_forward(p):
        if i//8==home:files.remove(i%8)
        elif i//8==(2 if white else 5):extra.append(i%8)
        else:
            require(white and i in (31,39,47),i)
            extra.append(7)
    def rec(idx,remaining):
        if idx==len(extra):return 0
        x=extra[idx]
        return min((int(a!=x)+rec(idx+1,remaining-{a}) for a in remaining if abs(x-a)<=1),default=99)
    return rec(0,files)


@lru_cache(None)
def reach(wall,kind,s):
    seen=todo=1<<s
    if seen&wall:return seen
    while todo:
        i=chess.lsb(todo)
        todo&=todo-1
        moves=0
        if kind in (3,5):
            moves|=chess.BB_DIAG_ATTACKS[i][wall&chess.BB_DIAG_MASKS[i]]
        if kind in (4,5):
            moves|=chess.BB_RANK_ATTACKS[i][wall&chess.BB_RANK_MASKS[i]]|chess.BB_FILE_ATTACKS[i][wall&chess.BB_FILE_MASKS[i]]
        if kind==2:moves=chess.BB_KNIGHT_ATTACKS[i]
        if kind==6:moves=chess.BB_KING_ATTACKS[i]
        todo|=moves&~seen&~wall
        seen|=todo
    return seen

def assign(need,absent):
    if not need:return True
    sq=need&-need
    return any(a&sq and assign(need^sq,absent[:i]+absent[i+1:]) for i,a in enumerate(absent))

def material(b):
    wall=b.pawns&(chess.BB_RANK_2|chess.BB_RANK_7)|16|b.castling_rights
    for s in chess.scan_forward(b.bishops&0x2400000000000024):
        c=s<8
        if not b.occupied_co[c]&(1<<s):continue
        sides=chess.BB_PAWN_ATTACKS[c][s]
        if sides&wall==sides:wall|=1<<s
    for c in (0,1):
        base=0 if c else 56
        absent=[]
        for kind,group in [(2,(1,6)),(3,(2,5)),(4,(0,7)),(5,(3,)),(6,(4,))]:
            men=b.pieces_mask(kind,c)
            a=reach(wall,kind,base+group[0])
            d=reach(wall,kind,base+group[-1])
            if men&~(a|d) or men.bit_count()==2 and not (men&a and men&d):return False
            if not men:
                absent.append(a)
                if len(group)==2:absent.append(d)
            elif men.bit_count()==1 and len(group)==2:
                absent.append((a if men&d else 0)|(d if men&a else 0))
        if c:
            pawns=b.pawns&b.occupied_co[0]
            need=pawns&(pawns>>8)&chess.BB_RANK_6
            if need and not assign(need,absent):return False
    for color in [0,1]:
        pawns=b.pawns&b.occupied_co[color]
        if cost(pawns,color)>16-b.occupied_co[1-color].bit_count():return False
        for s in ([58,61] if not color else [2,5]):
            wall=chess.BB_PAWN_ATTACKS[color][s]
            if pawns&wall==wall:
                group=chess.BB_LIGHT_SQUARES if (1<<s)&chess.BB_LIGHT_SQUARES else chess.BB_DARK_SQUARES
                if b.occupied_co[color]&b.bishops&group&~(1<<s):return False
    return True

def victims(b,dst):
    co=b.occupied_co[b.turn]
    if co.bit_count()==16:return
    if b.turn and dst in (15,23,31,39,47) and (b.pawns&co).bit_count()<8:yield 1
    if (b.knights&co).bit_count()<2:yield 2
    group=chess.BB_LIGHT_SQUARES if (1<<dst)&chess.BB_LIGHT_SQUARES else chess.BB_DARK_SQUARES
    if not (group&co&b.bishops):yield 3
    if (b.rooks&co).bit_count()<2:yield 4
    if not (b.queens&co):yield 5

def parents(b):
    side=not b.turn
    fixed=16 | b.castling_rights if side else 0
    for dst in chess.scan_forward(b.occupied_co[side]&~fixed):
        pc=b.piece_at(dst)
        pawn=pc.piece_type==1
        if pawn:
            if dst//8==(1 if side else 6):continue
            origins=1<<(dst+(-8 if side else 8))
            if not side or dst<24:origins|=chess.BB_PAWN_ATTACKS[b.turn][dst]
            if side and dst==31 and not (b.occupied & 1<<23):origins|=1<<15
        else:origins=b.attacks_mask(dst)
        for src in chess.scan_forward(origins&~b.occupied):
            for v in (0,*victims(b,dst)):
                if pawn and (src%8==dst%8)!= (v==0):continue
                a=b.copy(stack=False)
                a.turn=side
                a.remove_piece_at(dst)
                a.set_piece_at(src,pc)
                if v:a.set_piece_at(dst,chess.Piece(v,b.turn))
                if not wings(a) or not material(a):continue
                if a.is_valid() and a.is_legal(chess.Move(src,dst)):yield a

def identity(b):
    return b.pawns,b.knights,b.bishops,b.rooks,b.queens,b.kings,b.occupied_co[1],b.turn,b.castling_rights

def audit():
    queue=[]
    visits=set()
    groups=Counter()
    for mask,b in positions():
        wp=b.pawns&b.occupied_co[1]
        bp=b.pawns&b.occupied_co[0]
        require(material(b) and not wp&~0xffff00 and not bp&~(0xffff<<40),key(b))
        if wp.bit_count()==7:
            # Every missing Black man must have been taken by the surviving pawns.
            require(bp&chess.BB_G7 and bp&chess.BB_H6 and not wp&chess.BB_FILE_H and cost(wp,True)==16-b.occupied_co[0].bit_count()==int(bool(wp&chess.BB_B3)) and wp&chess.BB_B2,key(b))
            # If b3 is present it is the only off-file capture and came from a or c.
            require(len({s%8 for s in chess.scan_forward(wp)})==7-int(bool(wp&chess.BB_B3)),key(b))
        else:require(wp.bit_count()==8,mask)
        groups[mask,wp.bit_count()]+=1
        visits.add(identity(b))
        queue.append(b)
    print(groups,len(queue),len(visits))
    require(len(queue)==len(visits)==4725,'reverse seeds')
    depth=edges=0
    while queue:
        print('depth',depth,'frontier',len(queue),'visited',len(visits),'edges',edges)
        nxt=[]
        for b in queue:
            require(not exact(b),('castled layout',key(b),depth))
            for a in parents(b):
                edges+=1
                k=identity(a)
                if k not in visits:
                    visits.add(k)
                    nxt.append(a)

        depth+=1
        queue=nxt
    require((depth,len(visits),edges)==(4,18943,20723),'reverse census')
    print('search exhausted',len(visits),edges)
def controls():
    for own in (chess.BB_A1,chess.BB_H1):
        for wing,line in enumerate(("g7g6 f8g7 g8f6 e8g8 g8h8","d7d6 c8e6 d8d7 b8c6 e8c8 c8b8")):
            b=chess.Board()
            b.castling_rights=own|(chess.BB_A8 if wing else chess.BB_H8)
            trail=[]
            for i,u in enumerate(line.split()):
                push(b,('b1c3','c3b1')[i%2])
                if trail:trail.append(b.copy(stack=False))
                push(b,u)
                if i>=len(line.split())-2:trail.append(b.copy(stack=False))
            require(exact(trail[0])==[wing] and not exact(trail[-1]),wing)
            for x,y in zip(trail,trail[1:]):
                require(identity(x) in {identity(z) for z in parents(y)},key(x))
    # h6 can be occupied by a White pawn before Black h7-h6.
    b=chess.Board()
    b.castling_rights=chess.BB_H1|chess.BB_A8
    replay(b,'h2h4 d7d6 h4h5 c8e6 h5h6 d8d7 b1c3 b8c6 c3b1 e8c8 b1c3 f7f6 c3b1 g8h6')
    trail=[b.copy(stack=False)]
    b.pop()
    require(identity(b) in {identity(z) for z in parents(trail[0])},'h6 uncapture')
    print("short and long controls, h6 uncapture recovered")
if __name__=='__main__':
    controls()
    audit()
