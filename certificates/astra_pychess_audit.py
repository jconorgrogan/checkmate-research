#!/usr/bin/env python3
"""Offline python-chess auditor. Usage: python3 astra_pychess_audit.py CERT_DIR OUT_DIR
Compare the C++ transcript line for line, without using it for any chess decision.
If it is missing or differs, still finish the independent audit and fail the comparison.
"""
import collections
import decimal
import gzip
import hashlib
import importlib.metadata
import json
import math
import pathlib
import sys
import traceback
import zlib
from fractions import Fraction
import chess

D = decimal.Decimal
W, B = chess.WHITE, chess.BLACK
sq = chess.square_name
names = ["5p_kq_krp_f7", "5p_kq_krp_g7", "8p_kqph5_kr3p", "9p_kqph5_kr4p"]
# Manually transcribed from report lines 20-24 and 73-115.
seeds = [
    ["6k1/5p2/6r1/8/4K3/3Q4/8/8", "7k/5p2/4r3/8/4K3/3Q4/8/8",
     "6k1/5p2/4r3/8/3K4/5Q2/8/8"],
    ["7k/6p1/5r2/8/4K3/3Q4/8/8", "6k1/6p1/5r2/8/4K3/3Q4/8/8",
     "7k/6p1/5r2/8/8/5Q2/4K3/8", "6k1/6p1/7r/8/3K4/2Q5/8/8"],
    ["6k1/6p1/5p1p/4r2P/4K3/3Q4/8/8", "7k/6p1/5p1p/4r2P/3K4/5Q2/8/8",
     "6k1/6p1/5p1p/6rP/4K3/2Q5/8/8", "5k2/6p1/5p1p/4r2P/8/3Q4/4K3/8"],
    ["6k1/4p1p1/5p1p/4r2P/4K3/3Q4/8/8", "6k1/4p1p1/5p1p/6rP/4K3/2Q5/8/8"]]
published = [
    (3602,10508,14110,84427,94935,2977,0,0,6,62857,215507),
    (7469,20141,27610,178422,198563,5344,0,0,8,69862,197941),
    (15990,43184,59174,286030,329214,1010,25,25,37,370937,471069),
    (7347,16064,23411,109584,125648,1099,18,0,19,362757,428218)]
wpieces = [{5:3602}, {5:7469}, {8:11594,7:1724,6:1829,5:532,4:311},
           {9:4368,8:642,7:1434,6:471,5:432}]
bpieces = [{4:271,5:10237},{4:532,5:19609},{8:35354,7:4109,6:1931,5:1031,4:759},None]
issues = []
where = ""
def require(ok, detail):
    if not ok:
        raise ValueError((where,detail))

def compare(field, actual, expected):
    if actual != expected:
        issues.append(field)
        print("DISCREPANCY",field,"observed",actual,"reported/expected",expected,flush=True)

def check_math(i, count):
    # First place pawns, then the four distinct K,Q,k,r. No legality filtering.
    w = int(i >= 2)
    b = (1,1,3,4)[i]
    fixed = 2 * math.perm(64-w-b,4)
    space = math.comb(48,w) * math.comb(48-w,b) * fixed
    def rounded(what, numerator, denominator, claim):
        exact = Fraction(numerator,denominator)
        actual = D(numerator)/D(denominator)
        printed = D(claim)
        nearest = actual.quantize(D(1).scaleb(printed.as_tuple().exponent),
                                  rounding=decimal.ROUND_HALF_UP)
        print(names[i],what,"exact",exact,"decimal",actual,"reported",claim,"rounded",nearest)
        compare(names[i]+" "+what,nearest,printed)
    rounded("naive",space,1,("1.372e9","1.372e9","1.822e13","1.870e14")[i])
    rounded("ratio",space,count,("9.73e4","4.97e4","3.08e8","7.99e9")[i])
    if i < 2:
        rounded("fixed-pawn",fixed,count,("2026","1036")[i])
    else:
        # Conditional arithmetic only. No oracle for the external baseline.
        rounded("vs quoted 8p 3.82e16",38200000000000000,count,("6.46e11","1.63e12")[i-2])

def unique(items):
    result = {}
    for k,v in items:
        require(k not in result,("duplicate JSON key", k))
        result[k] = v
    return result

def load(path,i,name):
    with gzip.open(path,"rt",encoding="utf8") as f:
        data=json.load(f,object_pairs_hook=unique)
    ints=set("main_piece_count gfp_iters full_basin_safe_wtm full_basin_main_wtm full_basin_safe_btm cert_wtm_count cert_btm_count distinct_main_bk_br".split())
    require(type(data) is dict and set(data)==ints|{"label","synth_seconds","seeds","S_WTM","S_BTM_policy"},"schema")
    require(all(type(data[k]) is int and data[k]>=0 for k in ints),"integer metadata")
    require(2<=data["main_piece_count"]<=32 and
            (i is None or data["main_piece_count"]==int(name.split("p")[0])),
            "signature mismatch")
    t=data["synth_seconds"]
    require(type(t) in (int,float) and math.isfinite(t) and t>=0,"time")
    require(type(data["label"]) is str and data["label"],"label")
    for k in ("seeds","S_WTM"):
        xs=data[k]
        require(type(xs) is list and xs and all(type(x) is str for x in xs)
                and len(set(xs))==len(xs),("duplicate or invalid",k))
    p=data["S_BTM_policy"]
    require(type(p) is dict and all(type(k) is str and type(v) is str for k,v in p.items()),"policy")
    require(len(p)==data["cert_btm_count"] and len(data["S_WTM"])==data["cert_wtm_count"],"count metadata")
    if i is not None:
        compare(name+" published seeds",sorted(data["seeds"]),sorted(s+" w - -" for s in seeds[i]))
    print(name,"bytes",path.stat().st_size,"KiB",round(path.stat().st_size/1024,3),
          "metadata",{k:v for k,v in data.items() if k not in ("S_WTM","S_BTM_policy","seeds")})
    return data

class Transcript:
    def __init__(self,path):
        self.digest=hashlib.sha256()
        self.cpp_digest=hashlib.sha256()
        self.crc=0
        self.line=0
        self.diff=0
        self.path=path
        self.file=gzip.open(path,"rb") if path.exists() else None
    def put(self,*fields):
        buf=("|".join(map(str,fields))+"\n").encode("ascii")
        self.line+=1
        self.digest.update(buf)
        self.crc=zlib.crc32(buf,self.crc)
        if self.file:
            try:
                other=self.file.readline()
                self.cpp_digest.update(other)
            except (OSError,EOFError,zlib.error) as exc:
                print("bad trace",exc)
                self.file.close()
                self.file=None
                self.diff+=1
                return
            if other!=buf:
                if self.diff<3:
                    print("TRACE MISMATCH",self.line,where,"C++",other,"Python",buf)
                self.diff+=1
    def finish(self):
        if self.file:
            while chunk:=self.file.read(65536):
                self.cpp_digest.update(chunk)
                self.diff+=1
            print(self.path.name,"C++ SHA256",self.cpp_digest.hexdigest())
            compare(self.path.name+" SHA256",
                    self.cpp_digest.digest(),self.digest.digest())
            self.file.close()
        else:
            self.diff+=1
        print(self.path.name,"records",self.line,"python SHA256",self.digest.hexdigest(),
              "CRC32",self.crc,"trace differences",self.diff)
        compare(self.path.name,self.diff,0)

def validity(board):
    status=board.status()
    valid=board.is_valid()
    if not valid or status!=chess.STATUS_VALID:
        raise ValueError((where,"invalid",status,valid,board.fen(en_passant="fen")))

def read_board(fen,side):
    global where
    where=fen
    b=chess.Board(fen+" 0 1")
    validity(b)
    require(b.turn==side and not b.promoted and b.epd(en_passant="legal")==fen,"wrong side/noncanonical")
    require(b.ep_square is None or b.has_legal_en_passant(),"ineffective EP key")
    return b

def terminal(b):
    if b.is_checkmate():
        return "WhiteCheckmated" if b.turn else "BlackCheckmated"
    if b.is_stalemate():
        return "Stalemate_WTM" if b.turn else "Stalemate_BTM"
    return "-"

def bare(b):
    only=b.occupied_co[W]==(b.kings & b.occupied_co[W])
    if only:
        require(b.occupied_co[W]==chess.BB_SQUARES[b.king(W)] and b.has_insufficient_material(W)
                and not b.is_attacked_by(W,b.king(B)),"false bare king")
    return only

def initialize():
    a=collections.Counter()
    for side in ("w.","b."):
        for key in "states castleKeys epKeys WhiteCheckmated BlackCheckmated Stalemate_WTM Stalemate_BTM pawnRank.7 pawnRank.8 reached dead".split():
            a[side+key]=0
        for scope in ("legal.","used."):
            for key in "total P P.capture P.single P.double P.ordinaryCapture P.ep promote.q promote.r promote.b promote.n Q Q.capture K K.capture rawEP adjacent effectiveEP rawHit effectiveHit".split():
                a[side+scope+key]=0
    for reason in "WhiteBareKing Stalemate_BTM Stalemate_WTM WhiteCheckmated BlackCheckmated".split():
        a["exit."+reason]=0
    return a

def geometry(a,b,k,n):
    men=chess.popcount(b.occupied)
    require(men<=n,"extra men")
    a[k+"states"]+=1
    a[k+"pcs."+str(men)]+=1
    a[k+"epKeys"]+=int(b.ep_square is not None)
    a[k+"castleKeys"]+=int(bool(b.castling_rights))
    rank=str(1+chess.square_rank(b.king(W)))
    a[k+"rank."+rank]+=1
    rooks=list(b.pieces(chess.ROOK,B))
    rook=sq(rooks[0]) if rooks else "-"
    shell=sq(b.king(B))+"/"+rook
    if len(rooks)==1:
        a[k+"shell."+shell]+=1
    if men==n:
        a[k+"main.rank."+rank]+=1
        a[k+"main.shell."+shell]+=1
        a[k+"main.rook."+rook]+=1
    for p in b.pieces(chess.PAWN,W):
        a[k+"pawnRank."+str(1+chess.square_rank(p))]+=1
    if bare(b):
        a[k+"bare"]+=1

def histogram(a,prefix):
    return {k[len(prefix):]:v for k,v in a.items() if k.startswith(prefix)}

def observe(b,m):
    pc=chess.piece_symbol(b.piece_type_at(m.from_square)).upper()
    keys=["total",pc]
    if b.is_capture(m):
        keys.append(pc+".capture")
    if pc=="P":
        if b.is_en_passant(m):
            keys.append("P.ep")
        elif b.is_capture(m):
            keys.append("P.ordinaryCapture")
        elif abs(chess.square_rank(m.to_square)-chess.square_rank(m.from_square))==2:
            keys.append("P.double")
        else:
            keys.append("P.single")
    if m.promotion:
        keys.append("promote."+chess.piece_symbol(m.promotion))
    if b.is_castling(m):
        keys.append("castle")
    return keys

def report(i,data,a):
    name=names[i]
    w,b,total,moves,edges,lone,stale,mate,shells,gw,gb=published[i]
    claims={"w.states":w,"b.states":b,"w.used.total":moves,"b.used.total":b,"transitions":edges,
            "exit.WhiteBareKing":lone,"exit.Stalemate_WTM":stale,"exit.WhiteCheckmated":mate,
            "exit.Stalemate_BTM":0,"exit.BlackCheckmated":0,"mainShells":shells,"w.dead":0,"b.dead":0}
    for k,v in claims.items():
        compare(name+" "+k,a[k],v)
    count=a["w.states"]+a["b.states"]
    compare(name+" total states",count,total)
    check_math(i,count)
    for prefix,dist in (("w.pcs.",wpieces[i]),("b.pcs.",bpieces[i])):
        if dist:
            compare(name+" "+prefix,histogram(a,prefix),{str(k):v for k,v in dist.items()})
    compare(name+" shell metadata",a["mainShells"],data["distinct_main_bk_br"])
    compare(name+" GFP metadata W only",data["full_basin_safe_wtm"],gw)
    compare(name+" GFP metadata B only",data["full_basin_safe_btm"],gb)
    if i>=2:
        compare(name+" main basin metadata",data["full_basin_main_wtm"],(65026,28403)[i-2])
    rank=histogram(a,"w.main.rank.")
    rooks=histogram(a,"w.main.rook.")
    sh=histogram(a,"w.main.shell.")
    kings=sorted(set(x.split("/")[0] for x in sh))
    print(name,"main WTM",rank,rooks,kings,"shells",sorted(sh.items(),key=lambda t:-t[1]))
    if i in (0,3):
        counts=[691,690,729,767,725] if i==0 else [1125,1117,1132,960,34]
        compare(name+" main ranks",rank,{str(k+1):v for k,v in enumerate(counts)})
    else:
        compare(name+" WTM ranks",sorted(histogram(a,"w.rank.")),list("12345678"))
    if i<3:
        compare(name+" main BK",kings,sorted(("g8 g7 h8","h8 g8 h7","g8 f8 h8 f7 h7")[i].split()))
    if i<2:
        compare(name+" main BR",sorted(rooks),sorted(("g6 e6","f6 h6 f8")[i].split()))
    if i==2:
        top={"g8/e5":2221,"g8/g5":1714,"g8/e8":1251,"g8/e7":1116}
        compare(name+" top 4",dict(sorted(sh.items(),key=lambda t:-t[1])[:4]),top)
    if i==3:
        compare(name+" rook distribution",rooks,dict(e5=2225,g5=1781,c5=180,a5=92,f5=34,b5=30,d5=26))
    for side in ("w.","b."):
        print(name,side,"all verified states: ranks",histogram(a,side+"rank."),
              "rook squares",sorted({key.split("/")[1] for key in histogram(a,side+"shell.")}),
              "pcs",histogram(a,side+"pcs."),"WP ranks",histogram(a,side+"pawnRank."))

def audit(i,src,out):
    global where
    if i is None:
        path=src
        require(path.name.endswith(".json.gz"),"expected .json.gz")
        name=path.name[:-8]
        if name.startswith("cert_"):
            name=name[5:]
        require(bool(name),"empty certificate name")
    else:
        name=names[i]
        path=src/("cert_"+name+".json.gz")
    where=name
    data=load(path,i,name)
    n=data["main_piece_count"]
    policy=data["S_BTM_policy"]
    states={W:set(data["S_WTM"]),B:set(policy)}
    roots=set(data["seeds"])
    require(roots<=states[W],"seed missing from white")
    for f in roots:
        root=read_board(f,W)
        require(chess.popcount(root.occupied)==n,"seed men")
    a=initialize()
    a["seeds"]=len(roots)
    tr=Transcript(out/(name+".trace.gz"))
    graph={}
    extra=collections.Counter()
    sample={}
    def note(k):
        extra[k]+=1
        sample.setdefault(k,where)
    with (out/(name+".doubles.tsv")).open("w") as log:
        print("parent","uci","used","raw","effective","adjacent","legalEP","rawHit","effectiveHit",sep="\t",file=log)
        for side in (W,B):
            k="w." if side else "b."
            for f in sorted(states[side]):
                b=read_board(f,side)
                geometry(a,b,k,n)
                end=terminal(b)
                if end!="-":
                    a[k+end]+=1
                require(side or end=="-",("Black terminal",end))
                chosen="-" if side else policy[f]
                moves=sorted(b.legal_moves,key=lambda m:m.uci())
                require(len(set(moves))==len(moves),"duplicate move")
                if not side:
                    m=chess.Move.from_uci(chosen)
                    require(m.uci()==chosen and m in moves and b.is_legal(m),("illegal policy",chosen))
                tr.put("S",f,chosen,int(b.is_check()),end,len(moves))
                graph[f]=[]
                has_exit=False
                used_exit=False
                gap=(n>=8 and
                     b.piece_at(chess.H5)==chess.Piece(chess.PAWN,W) and
                     b.piece_at(chess.H6)!=chess.Piece(chess.PAWN,B))
                if gap:
                    note(k+"h5 without black h6")
                if i==3 and chess.square_rank(b.king(W))>=5:
                    note(k+"WK above 5")
                if i==3 and any(chess.square_rank(r)!=4 for r in b.pieces(chess.ROOK,B)):
                    note(k+"BR off rank 5")
                for move in moves:
                    u=move.uci()
                    where=f+" "+u
                    used=side or chosen==u
                    events=observe(b,move)
                    if not side and used and b.piece_at(move.to_square)==chess.Piece(chess.QUEEN,W):
                        note("policy queen recapture")
                    b.push(move)
                    validity(b)
                    if gap and used and not side:
                        restored=b.piece_at(chess.H6)==chess.Piece(chess.PAWN,B)
                        note("gap reply "+u+(" restored" if restored else " NOT restored"))
                    ep=b.ep_square
                    legal_ep=b.has_legal_en_passant()
                    require((ep is not None)==("P.double" in events),"raw ep")
                    if ep is not None:
                        require(ep==(move.from_square+move.to_square)//2,"wrong ep target")
                    adjacent=ep is not None and bool(b.attackers_mask(b.turn,ep)&b.pawns)
                    raw=b.epd(en_passant="fen")
                    canonical=b.epd(en_passant="legal")
                    require((not legal_ep or adjacent) and (raw==canonical)==(ep is None or legal_ep),"EP stripping")
                    childset=states[b.turn]
                    hit=canonical in childset
                    rh=raw in childset
                    if ep is not None:
                        print(f,u,int(used),raw,canonical,int(adjacent),int(legal_ep),int(rh),int(hit),sep="\t",file=log)
                        events.extend(["rawEP","epSquare."+sq(ep)])
                        for flag,label in ((adjacent,"adjacent"),(legal_ep,"effectiveEP"),(rh,"rawHit"),(hit,"effectiveHit")):
                            if flag:
                                events.append(label)
                    for event in events:
                        a[k+"legal."+event]+=1
                        if used:
                            a[k+"used."+event]+=1
                    term=terminal(b)
                    lone=bare(b)
                    require(term!="BlackCheckmated",("Black mated",canonical))
                    has_exit |= lone or term!="-"
                    how="skip"
                    if used:
                        if term!="-":
                            a["terminal."+term]+=1
                        how="WhiteBareKing" if lone else "member" if term=="-" else term
                        require(hit or how!="member",("LEAK",raw,canonical))
                        if hit:
                            graph[f].append(canonical)
                        if b.pieces_mask(chess.PAWN,W)&(chess.BB_RANK_7|chess.BB_RANK_8):
                            a["whitePawnAdvancedChild"]+=1
                        if how!="member":
                            used_exit=True
                            a["exit."+how]+=1
                            if hit:
                                a["exitAlsoMember"]+=1
                            if lone and term!="-":
                                a["bareAlso."+term]+=1
                        if n>=8 and not side and b.pieces_mask(chess.PAWN,W) and not b.pieces_mask(chess.QUEEN,W):
                            if b.piece_at(chess.H6)!=chess.Piece(chess.PAWN,B):
                                note("post-policy no queen WP without h6")
                    tr.put("M",u,raw,canonical,int(adjacent),int(legal_ep),int(rh),int(hit),term if used else "-",how)
                    b.pop()
                if not side and has_exit and not used_exit:
                    where=f+" selected "+chosen
                    note("policy ignores available exit")
    tr.finish()
    a["crc32"]=tr.crc
    a["mainShells"]=len(histogram(a,"w.main.shell."))
    a["transitions"]=a["w.used.total"]+a["b.used.total"]
    reached=set(roots)
    pending=collections.deque(roots)
    while pending:
        for child in graph[pending.popleft()]:
            if child not in reached:
                reached.add(child)
                pending.append(child)
    for side,k in ((W,"w."),(B,"b.")):
        a[k+"reached"]=len(reached & states[side])
        dead=states[side]-reached
        a[k+"dead"]=len(dead)
        if dead:
            print("UNREACHABLE",len(dead),min(dead))
    (out/(name+".py.json")).write_text(json.dumps(dict(a),sort_keys=True,separators=(",",":"))+"\n")
    cpp=out/(name+".cpp.json")
    if cpp.exists():
        other=json.loads(cpp.read_text(),object_pairs_hook=unique)
        delta={key:(a.get(key),other.get(key)) for key in sorted(set(a)|set(other)) if a.get(key)!=other.get(key)}
        compare(name+" counter differences (Python,C++)",delta,{})
        print(name,"counters compared",len(a),"differences",len(delta))
    else:
        compare(name+" C++ summary present",False,True)
    print(name,"extra observations",dict(extra),"witness",sample)
    if i is None:
        compare(name+" unreachable",a["w.dead"]+a["b.dead"],0)
        compare(name+" shell metadata",a["mainShells"],data["distinct_main_bk_br"])
        print(name,"seeds",sorted(roots))
        print(name,"summary",{k:v for k,v in sorted(a.items())
                              if ".shell." not in k})
    else:
        compare(name+" immediate exit priority",
                extra["policy ignores available exit"],0)
        report(i,data,a)
    return a

def core_audit():
    """Report 27, 123-131. Fixed pawns are part of this domain.
    A leak refutes inductiveness of a guard, not necessarily chess safety.
    """
    global where
    where="locked pawn core"
    template=chess.Board("8/6p1/5p1p/7P/8/8/8/8 w - - 0 1")
    core={"f7","f8","g8","h7","h8"}
    def mask(b):
        return (b.pieces_mask(chess.PAWN,W),b.pieces_mask(chess.PAWN,B))
    def leaks(b,allowed):
        frozen=mask(b)
        for m in list(b.legal_moves):
            b.push(m)
            ok=b.is_stalemate()
            if not ok:
                for r in list(b.legal_moves):
                    b.push(r)
                    ok=(bare(b) or b.is_checkmate() or b.is_stalemate() or
                        (mask(b)==frozen and sq(b.king(B)) in allowed))
                    b.pop()
                    if ok:
                        break
            b.pop()
            if not ok:
                yield m.uci()
    valid=0
    counts=collections.Counter()
    failures=[]
    for wk in chess.SQUARES:
        for bk in chess.SQUARES:
            if wk==bk or template.piece_at(wk) or template.piece_at(bk):
                continue
            b=template.copy(stack=False)
            b.set_piece_at(wk,chess.Piece(chess.KING,W))
            b.set_piece_at(bk,chess.Piece(chess.KING,B))
            if not b.is_valid():
                continue
            valid+=1
            guard=chess.square_rank(bk)>=6 and chess.square_file(bk)>=5
            require(guard==(sq(bk) in core),"guard differs on legal domain")
            if guard:
                counts[sq(bk)]+=1
                for u in leaks(b,core):
                    failures.append((b.epd(),u))
    print("core valid WTM",valid,"guard",dict(counts),"total",sum(counts.values()),
          "closure leaks",len(failures),failures[:3])
    compare("core WTM",valid,3057)
    compare("guard WTM",sum(counts.values()),271)
    compare("guard squares",set(counts),core)
    compare("core closure",len(failures),0)
    for fen,allowed in (("7k/4K1p1/5p1p/7P/8/8/8/8 w - -",{"f8","g8","h8"}),
                        ("7k/8/5pKp/7P/8/8/8/8 w - -",core)):
        b=read_board(fen,W)
        bad=list(leaks(b,allowed))
        print("guard counterexample",fen,"leaking moves",bad)
        compare("witness "+fen,bool(bad),True)
        if b.king(W)==chess.G6:
            compare("capture witnesses",sorted(m.uci() for m in b.legal_moves if b.is_capture(m)),
                    ["g6f6","g6h6"])

def main():
    single=len(sys.argv)==4 and sys.argv[1]=="--single"
    if not single and len(sys.argv)!=3:
        sys.exit("usage: audit.py CERT_DIR OUT_DIR | --single CERT.json.gz OUT_DIR")
    src,out=map(pathlib.Path,sys.argv[-2:])
    out.mkdir(exist_ok=True,parents=True)
    print("python",sys.version,"chess.__version__",getattr(chess,"__version__",None),"chess module",chess.__file__)
    for dist in ("chess","python-chess"):
        try:
            print("distribution",dist,importlib.metadata.version(dist))
        except importlib.metadata.PackageNotFoundError:
            print(dist,"no distribution metadata")
    if single:
        audit(None,src,out)
        print("DISCREPANCIES" if issues else "SINGLE PASS",issues)
        return int(bool(issues))
    try:
        core_audit()
    except Exception:
        traceback.print_exc()
        issues.append("core incomplete")
    totals=collections.Counter()
    for i,name in enumerate(names):
        try:
            totals.update(audit(i,src,out))
        except Exception:
            print("FAIL",name,where,flush=True)
            traceback.print_exc()
            issues.append(name+" incomplete")
            # Preserve the original failure and continue.
    for k,v in (("w.states",34408),("b.states",89897),("w.used.total",658463),
                ("b.used.total",89897),("transitions",748360)):
        compare("combined "+k,totals[k],v)
    compare("combined keys",totals["w.states"]+totals["b.states"],124305)
    print("combined", {k:v for k,v in sorted(totals.items()) if "used." in k or k.startswith("exit.") or k=="transitions"})
    print("DISCREPANCIES" if issues else "ALL CHECKS PASS",issues)
    return int(bool(issues))
if __name__=="__main__":
    sys.exit(main())
