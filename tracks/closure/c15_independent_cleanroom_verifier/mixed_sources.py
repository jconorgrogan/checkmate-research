"""Compare every C1 sparse record with the literal parent, the normalized
binary, and the union of C6 baseline and delta. No solver dependencies."""
from audit_common import *
import struct
from datetime import datetime

p,q=out(1),out(6)
fmt=struct.Struct('<5Q')

def packed(b,depth,reflected=0):
    a=b.pawns|b.bishops|b.queens
    n=b.knights|b.bishops|b.kings
    r=b.rooks|b.queens|b.kings
    w=b.occupied_co[1] ^ (0 if b.turn else 16)
    ep=b.ep_square+1 if b.has_legal_en_passant() else 0
    return fmt.pack(a,n,r,w,depth*512+reflected*256+ep)

def chunks(path):
    with path.open('rb') as f:
        while data:=f.read(40):
            require(len(data)==40,path)
            yield data

def scan():
    for name in ('mixed.bin','Kq.bin','Qk.bin','Kq.tsv','Qk.tsv','castle_sources.tsv'):
        print(name,digest(p/name))
    for name in ('baseline.bin','delta.bin','delta.final.tsv','ingest.final.log'):
        f=q/name
        print(name,datetime.fromtimestamp(f.stat().st_mtime).isoformat(),digest(f))
    log=(q/'ingest.final.log').read_text()
    require(digest(p/'mixed.bin') in log and digest(q/'baseline.bin') in log,'ingestion hashes')
    baseline=set(chunks(q/'baseline.bin'))
    delta=set(chunks(q/'delta.bin'))
    require(len(baseline)==638770 and len(delta)==136 and not baseline&delta,'baseline and delta')
    require([len(x)*40 for x in (baseline,delta)]==[(q/n).stat().st_size for n in ('baseline.bin','delta.bin')],'duplicate')
    proof=set()
    for name in ('ext','delta'):
        for group,t,s,u,d,rule,base,path in rows(q/(name+'.final.tsv'),8):
            if group=='frontier': continue
            require(rule!='open' and base and path and (name=='delta')==(group=='delta'),group)
            proof.add((name,int(t),s,u,d))
    require(len(proof)==75259,'proof count')
    castles=set(map(tuple,rows(p/'castle_sources.tsv','cr depth fen uci child')))
    require(len(castles)==75259,'castle count')
    files=[iter(zip(rows(p/(clan+'.tsv'),'depth fen parent uci'),chunks(p/(clan+'.bin')),strict=True)) for clan in ('Kq','Qk')]
    keys={};ep=Counter();depths=Counter();moves=Counter();n_preserve=0
    summary=unique(((mask,group),[int(w),int(b)]) for mask,group,w,b,*_ in rows(p/'summary.tsv','cr group W B T parity'))
    for mask,turn,phi,old,who,op,fen,line in rows(p.parent/"input/r2_full.tsv","cr turn phi old_mask mask open fen game0"):
        if mask in ("9","6") and who=="1":
            a=chess.Board(fen)
            blocked=a.castling_rights|a.kings
            n_preserve+=sum(not (chess.BB_SQUARES[m.from_square]|chess.BB_SQUARES[m.to_square])&blocked for m in a.legal_moves)
    print("V5 preserved",n_preserve)
    for i,record in enumerate(chunks(p/'mixed.bin'),1):
        src='delta' if record in delta else 'ext'
        (delta if src=='delta' else baseline).remove(record)
        word=fmt.unpack(record)[-1]
        t=(word>>8)&1
        cr=('9','6')[t]
        (dd,s,parent,u),literal=next(files[t])
        depth=int(dd)
        require(depth==word>>9 and s not in keys and s.split()[2]==('Kq','Qk')[t],s)
        if depth: require(keys.get(parent)==depth-1,(i,s,parent))
        keys[s]=depth
        b=board(parent,'legal')
        push(b,u)
        require(b.is_valid() and key(b,'legal')==s and not b.is_checkmate(),(i,s))
        require(key(b)==s and (b.has_legal_en_passant() or b.ep_square is None),(u,s))
        require(packed(b,depth)==literal and packed(b.mirror() if t else b,depth,t)==record,(i,s))
        turn=int(not b.turn)
        depths[cr,depth,turn]+=1
        if b.ep_square is not None:ep[cr,chess.square_name(b.ep_square)]+=1
        # Non-king moves preserve rights unless touching a protected corner.
        rights=b.castling_rights
        blocked=rights|b.kings
        for m in b.legal_moves:
            if not (chess.BB_SQUARES[m.from_square]|chess.BB_SQUARES[m.to_square])&blocked:
                n_preserve+=1
            elif b.is_castling(m):
                b.push(m)
                d=key(b,'legal')
                require(not b.is_checkmate() and b.ep_square is None and b.castling_rights.bit_count()==1,d)
                castles.remove((cr,dd,s,m.uci(),d))
                b.pop()
                z=b.mirror() if t else b.copy(stack=False)
                r=flip(m) if t else m
                require(z.is_legal(r) and z.is_castling(r),s)
                fen=key(z,'legal')
                z.push(r)
                proof.remove((src,t,fen,r.uci(),key(z,'legal')))
                moves[src,cr,m.uci(),b.ep_square is not None]+=1
        if i%100000==0:print(i,n_preserve)
    print('keys, preserved',len(keys),n_preserve,'ep',ep,'castles',moves)
    require(not (castles or proof or baseline or delta) and all(next(f,None)==None for f in files),'unmatched')
    require(len(keys)==638906 and n_preserve==12168541 and ep.total()==1280 and all(n==160 for n in ep.values()),'census')
    for cr in ('9','6'):
        for j in range(8):
            require([depths[cr,j,t] for t in (0,1)]==summary[cr,'depth'+str(j)],(cr,j))
    print('All sparse edges matched C6')
if __name__=='__main__':scan()
