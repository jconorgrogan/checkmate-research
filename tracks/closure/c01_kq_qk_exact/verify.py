"""C1 endpoint audit or original four-clan S03 audit."""
c1 = __import__("sys").argv[1:]==["c1"]
import csv, gzip, json, struct, sys
resumed="joined" in sys.argv
from collections import Counter
from pathlib import Path
import chess as C

if not __debug__ or C.__version__ not in {"2.0.0","2.1.0"}:
    raise RuntimeError("Enable assertions and use chess 2.0.0 or 2.1.0")
print("python-chess",C.__version__, "assertions on", "C1 endpoints" if c1 else "S03 with destination proofs")
I,O = Path("input"),Path("out")
def rows(path):
    with path.open() as f:
        yield from csv.DictReader(f,delimiter="\t")
def plain(path):
    with path.open() as f:
        yield from csv.reader(f,delimiter="\t")
def key(p):
    return " ".join(p.fen(en_passant="legal").split()[:4])
def rights(p):
    return sum(1<<i for i,s in enumerate([C.H1,C.A1,C.H8,C.A8]) if p.castling_rights & (1<<s))
def play(p,line):
    for m in line.split():
        p.push_uci(m)
    return p
def prefix():
    for cr,w,b in [(9,"b1c3 a1b1 b1a1 c3b1","g8f6 h8g8 g8h8 f6g8"),
                   (6,"g1f3 h1g1 g1h1 f3g1","b8c6 a8b8 b8a8 c6b8")]:
        for t in [True,False]:
            p=C.Board();p.turn=t
            for x,y in zip(w.split(),b.split()):
                play(p,x+" "+y if t else y+" "+x)
            assert p.board_fen()==C.STARTING_BOARD_FEN and p.turn==t and rights(p)==cr and not p.ep_square
    # An apparent EP capture can expose the king.
    p=C.Board("k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1")
    assert p.has_pseudo_legal_en_passant() and not p.has_legal_en_passant()
prefix()
master={int(r["cr"]):r for r in rows(I/"master_exact.tsv")}
table={(int(r["cr"]),r["group"]):tuple(int(r[t]) for t in "WBT") for r in rows(O/("resumed.tsv" if resumed else "summary.tsv"))}
for (cr,g),(w,b,t) in table.items():
    assert t==w+b
    if g in ("v4","patch","v5","historical_s0","core"):
        assert (w,b,t)==tuple(int(master[cr][g+"_"+x]) for x in "WBT")
for c in [6,9]:
    assert int(master[c]["tau"])==15-c
    assert table[c,"core"]==tuple(int(master[c]["expanded_"+x]) for x in "WBT")
    for i in range(3):
        assert table[c,"core"][i]==sum(table[c,g][i] for g in ("v4","patch","v5","historical_s0"))
        assert table[c,"LEGAL"][i]==sum(table[c,g][i] for g in ("v4","patch","v5"))+sum(v[i] for (k,g),v in table.items() if k==c and g.startswith("depth"))
        if not resumed:assert table[c,"RAW"][i]==sum(table[c,g][i]*s for g,s in [("LEGAL",1),("D",1),("active",-1),("A+",1),("A-",-1)])
assert not (O/("residual.tsv" if resumed else "open.tsv")).stat().st_size
if not c1:assert not (O/"castle_open.tsv").stat().st_size
print("core and legal arithmetic OK" if resumed else "core and raw arithmetic OK")
castles=Counter()
def scan(p,group):
    for m in p.generate_castling_moves():
        assert p.is_legal(m)
        castles[rights(p),group,m.uci()]+=1
def check_meetings():
    masks={};counts=Counter();promos=Counter();ep=Counter()
    for r in rows(I/"r2_full.tsv"):
        c=int(r["cr"])
        if c not in (6,9):continue
        p=C.Board(r["fen"]);k=key(p);m=int(r["mask"])
        assert rights(p)==c and p.is_valid() and k not in masks and not p.knights
        x=p if p.pieces_mask(C.PAWN,True).bit_count()==8 else p.mirror()
        paw=x.pieces_mask(C.PAWN,True)
        adv=paw & ~(C.BB_RANK_2|C.BB_RANK_3)
        assert adv.bit_count()==1 and adv & (C.BB_C5|C.BB_C6|C.BB_D5|C.BB_D6)
        d=bool(adv & C.BB_FILE_D)
        gate=bool(paw & (C.BB_H3 if d else C.BB_A3)) and not (rights(x)&(1 if d else 2))
        phi=(int(not p.turn)+(p.rooks&~C.BB_CORNERS).bit_count()+
             sum(C.square_rank(s)-1 for s in p.pieces(C.PAWN,True))+
             sum(6-C.square_rank(s) for s in p.pieces(C.PAWN,False)))%2
        assert m==(3 if gate else 1<<phi) and bool(m&1)==bool(r["game0"])
        masks[k]=m
        if m&1:
            q=play(C.Board(),r["game0"]);assert key(q)==k
            for a in q.move_stack:
                if a.promotion:
                    assert gate and a.promotion==C.KNIGHT
                    promos[C.square_name(a.to_square)]+=1
        if m==1:
            counts[c,p.turn]+=1;scan(p,"V5")
            assert not p.is_checkmate()
            for a in p.legal_moves:
                if p.piece_type_at(a.from_square)!=C.PAWN or abs(a.to_square-a.from_square)!=16:continue
                p.push(a)
                if p.has_legal_en_passant():ep[c,p.turn]+=1
                p.pop()
    for k,m in masks.items():assert masks[key(C.Board(k).mirror())]==((m&1)<<1|m>>1)
    assert len(masks)==12800 and len(counts)==4 and set(counts.values())=={640}
    assert len(ep)==4 and set(ep.values())=={320}
    print("meeting gates, games and legal EP OK",promos)
check_meetings()
for rule,start,path,end in plain(O/"walks.tsv"):
    assert key(play(C.Board(start),path))==end,(rule,start,path)
for label,path,group,col in [("Kk",I/"close_open_leaks.tsv","continuation",6),("Qq",I/"exterior.txt","exterior",2)]:
    n=0
    for r in plain(path):
        if r[0]=="class":continue
        p=C.Board(r[col]);assert p.is_valid() and p.castling_xfen()==label
        scan(p,"EP" if p.has_legal_en_passant() else group);n+=1
    assert n==(116 if label=="Kk" else 31742)
def binary(path,old):
    n=Counter();active=Counter();mates=Counter();unique=set()
    for src in ([path,O/"add.bin"] if resumed and not old else [path]):
      with (gzip.open(src,"rb") if old else src.open("rb")) as f:
        while block:=f.read(40*32768):
            for a,b,c,w,tag in struct.iter_unpack("<QQQQQ",block):
                turn=bool(w&16);ep=(tag&255)-1
                s=0 if old else (tag>>8)&1
                cr=5 if old else (6 if s else 9)
                turn2=turn^bool(s)
                n[cr,turn2]+=1
                if not old:
                    k=(a,b,c,w,ep);assert k not in unique;unique.add(k)
                white=w|16;occ=a|b|c;rooks=c&~(a|b)
                assert not a&b&c and b&c==C.BB_E1|C.BB_E8 and not white&~occ
                assert rooks&white&C.BB_H1 and rooks&~white&(C.BB_H8 if old else C.BB_A8)
                if ep>=0:active[cr,turn2]+=1
                # Occupied transit squares rule out castling without constructing a board.
                lanes=96 if turn else ((96 if old else 14)<<56)
                if old and occ&lanes:continue
                p=C.Board(None);p.turn=turn;p.ep_square=ep if ep>=0 else None
                p.pawns=a&~(b|c);p.knights=b&~(a|c);p.bishops=a&b;p.rooks=rooks;p.queens=a&c;p.kings=b&c
                p.occupied=occ;p.occupied_co[True]=white;p.occupied_co[False]=occ^white
                p.castling_rights=C.BB_H1|(C.BB_H8 if old else C.BB_A8)
                if not old or ep>=0 or n[cr,turn2]%4096==1:assert p.is_valid() and (ep<0 or p.has_legal_en_passant())
                if not old and p.is_checkmate():mates[cr,turn2]+=1
                if not occ&lanes:scan(p.mirror() if s else p,"EP" if ep>=0 else "exterior")
    print(path,n,"mates",mates,"active",active)
    if old:assert n==Counter({(5,True):1680747,(5,False):1680367}) and not active
    else:
        for cr in (6,9):
            for i,t in enumerate([True,False]):
                assert n[cr,t]==table[cr,"LEGAL"][i]-sum(table[cr,g][i] for g in ("v4","patch","v5"))
                assert active[cr,t]==table[cr,"active"][i] and mates[cr,t]==table[cr,"mates"][i]
binary(I/"leaks.bin.gz",True)
binary(O/"mixed.bin",False)
if c1:
    # S03 also verifies positive destination joins for four clans. C1
    # owns the source census. Match every exported legal castle here.
    exported=Counter()
    for r in rows(O/"castle_sources.tsv"):
        p=C.Board(r["fen"]);c=int(r["cr"]);assert rights(p)==c
        m=C.Move.from_uci(r["uci"]);assert p.is_legal(m) and p.is_castling(m)
        exported[c,"EP" if p.has_legal_en_passant() else "exterior",m.uci()]+=1
        p.push(m);assert key(p)==r["child"] and rights(p).bit_count()==1
    assert exported==Counter({k:v for k,v in castles.items() if k[0] in (6,9) and k[1]!="V5"})
    print("mixed sparse castle sources",exported)
    print("mixed V5 castles",Counter({k:v for k,v in castles.items() if k[1]=="V5"}))
    assert all(table[c,"mates"]==(0,0,0) for c in (9,6))
    result={g:{**{str(c):table[c,g] for c in [9,6]},"union_parity":sum(table[c,g][2] for c in [9,6])%2} for g in ("core","LEGAL","RAW")}
    result.update(open=0,mates=0,scope="C1 endpoints",sparse_castles=sum(exported.values()))
    print(json.dumps(result,indent=2))
    (O/"verified.json").write_text(json.dumps(result,indent=2)+"\n")
    print("C1 verify.py PASS, failures=0")
    sys.exit(0)
all_castles=Counter();other=Counter()
for r in rows(O/"castles.tsv"):
    k=int(r["cr"]),r["group"],r["uci"]
    assert int(r["open"])==0 and int(r["legal"])==int(r["table"])+int(r["other"])
    if k[1]!="I":assert castles.pop(k,0)==int(r["legal"]),k
    else:assert k[0]!=10 and k[2] in ("e1g1","e8g8")
    all_castles[k[0],k[2]]+=int(r["legal"])
    other[k[0],k[2]]+=int(r["other"])
assert not castles,castles
seeds={}
for bit,p,line,y in plain(O/"seeds.tsv"):
    assert key(play(C.Board(p),line))==y
    seeds[y]=seeds.get(y,0)|int(bit)
assert len(seeds)==24 and set(seeds.values())=={3}
rules=Counter()
for rule,s,p,m,y,flip,start,line in plain(O/"castle_paths.tsv"):
    rules[rule]+=1
    a=C.Board(p);mv=C.Move.from_uci(m)
    k=(rights(a.mirror()),C.square_name(mv.from_square^56)+C.square_name(mv.to_square^56)) if int(s) else (rights(a),m)
    if rule!="sample":other[k]-=1
    assert a.is_castling(mv) and a.is_legal(mv)
    a.push(mv)
    assert key(a)==y and rights(a).bit_count()==1
    assert key(play(C.Board(start),line))==key(a.mirror() if int(flip) else a)
assert not any(other.values())
result={g:{**{str(c):table[c,g] for c in [9,6]},"union_parity":sum(table[c,g][2] for c in [9,6])%2} for g in (["LEGAL"] if resumed else ["LEGAL","RAW"])}
result.update(castles={str(k):v for k,v in all_castles.items()},rules=dict(rules),open=0,mates=sum(table[c,"mates"][2] for c in (6,9)))
print(json.dumps(result,indent=2))
(O/"verified.json").write_text(json.dumps(result,indent=2)+"\n")
