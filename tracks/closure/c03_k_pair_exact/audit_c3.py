"""Read-only check of v1 C3 exports, including C4's existing Core certificate join.
Run from the C3 directory with python -B audit_c3.py and python-chess installed.
"""
import chess
import csv
import hashlib
import json
import struct
import tarfile
from collections import Counter
from pathlib import Path

if not __debug__:
    raise RuntimeError("Enable assertions")
out = Path("out")

def rows(name):
    with (out / name).open(newline="") as f:
        yield from csv.reader(f, delimiter="\t")

def fen(p):
    return " ".join(p.fen(en_passant="legal").split()[:4])

def tables():
    hashes = (out/"SHA256SUMS").read_text().splitlines()
    assert len(hashes) == len(set(hashes)) == 7
    for line in hashes:
        digest, name = line.split()
        assert hashlib.sha256((out/name).read_bytes()).hexdigest() == digest
    with tarfile.open("c03_pod.tar.gz") as tf:
        assert len(tf.getmembers()) == 18
        for member in tf:
            assert tf.extractfile(member).read() == Path(member.name).read_bytes(), member.name
    assert (out/"core.tsv").read_bytes() == Path("final_core/out/core.tsv").read_bytes()
    assert sorted((out/"castle_open.tsv").read_bytes().splitlines()) == sorted(Path("final_core/out/castle_open.tsv").read_bytes().splitlines())
    assert all((out/f).read_bytes() == b"" for f in ("open.tsv","mates.tsv"))
    result = json.loads((out/"result.json").read_text())
    log = (out/"verify.log").read_text()
    assert log.endswith((out/"result.json").read_text())
    assert result['fixed_mask_closed'] is True and result['chess']=='2.1.0'
    assert result['raw_total'] is result['full_standard_parity'] is None
    core, summary = ({int(r['cr']): {k:int(v) for k,v in r.items()} for r in csv.DictReader((out/f).read_text().splitlines(), delimiter=chr(9))} for f in ('core.tsv','summary.tsv'))
    assert summary == {int(k):v for k,v in result["no_prior_castle"].items()}
    assert set(core)==set(summary)=={1,4}
    for m,r in core.items():
        for prefix in ('v4','patch','core'):
            assert r[prefix+'_W'] + r[prefix+'_B']==r[prefix+'_T']
        for t in 'WBT':
            assert r['core_'+t]==r['v4_'+t]+r['patch_'+t]
        v=summary[m]
        assert v['core_castles']==r['castles']==v['core_paired']+v['core_castle_open']
        for t in 'WB':
            assert v['core_'+t]==r['core_'+t] and v[t]==v['core_'+t]+v['ext_'+t]
        assert v['T']==v['W']+v['B']
        assert r['mates']==v['mates']==v['open']==v['hard']==v['active_ep_both']==v['twin_flags_both']==0
    totals={k:sum(v[k] for v in summary.values()) for k in summary[1] if k!='cr'}
    print("Union", totals)
    assert totals['T']%2 == result['fixed_mask_pair_parity'] == 0
    (d,)=csv.DictReader((out/'status.tsv').read_text().splitlines(), delimiter=chr(9))
    assert d.pop('mode')=='full'
    d={k:int(v) for k,v in d.items()}
    assert d==result['status']
    assert d['open']==d['hard']==d['mates']==d['twins']==0
    assert d['direct']+d['edges']==d['filtered']+d['duplicates']+d['queries']
    assert d['queries']==d['paired']+d['expanded']+d['open']
    assert d['retries']>=d['detours'] and d['singles']>=d['direct']
    lines=[l.split() for l in (out/'solve.log').read_text().splitlines()]
    plan=[l.split()[:6] for l in Path('plan.log').read_text().splitlines() if l.startswith(('core ', 'fringe '))]
    assert plan==[l[:6] for l in lines if l[0] in ('core','fringe')]
    assert sum(l[0]=='fringe' for l in plan)==d['layers']
    assert sum(l[0]=='core' for l in plan)==44
    assert sum(r['castles']-r['easy'] for r in core.values())==int([l for l in lines if l[0]=='core'][-1][9])
    assert tuple(map(int,[plan[-1][3],plan[-1][5]]))==(d['jobs'],d['products'])
    last=[l for l in lines if l[0]=='direct'][-1]
    assert (int(last[3]),int(last[5]))==(d['singles'],d['direct'])
    assert lines[-1] == ('mode full open 0 hard 0 mates 0 expanded %d sec 1819.68 KiB %d' % (d['expanded'], d['peak_KiB'])).split()
    assert lines[0][:4]==['mode','full','threads','6']
    assert int([l for l in lines if l[0]=='expanded'][-1][11])<=d['visits']
    assert Counter(r[0] for r in rows('walks.tsv'))==result['replayed_walks']
    assert Counter(r[1] for r in rows('certificates.tsv'))==result['replayed_castles']
    assert len({(s,f) for s,f,u in rows('games.tsv')})==len(list(rows('games.tsv')))==70
    print('Plan, Core, logs, witnesses and manifest agree. Serial deep attempts',sum(l[0]=='deep' for l in lines))
    return d, int(last[7]),result['mirror_checks']

def check():
    d,roots,mirror_count=tables()
    data=(out/'exterior.bin').read_bytes()
    assert len(data)==40*d['expanded']==47314200
    exits=iter(rows('exterior_castles.tsv'))
    parents,children,seen=set(),set(),set()
    depth,turn,castle=Counter(),Counter(),Counter()
    previous=mirrors=edges=0
    for i,(a,b,c,w,flags) in enumerate(struct.iter_unpack('<QQQQQ',data)):
        assert flags&255==0 and not (flags&1024) and not (a&b&c)
        s=(flags>>8)&1
        h=flags>>11
        assert previous<=h<=previous+1
        previous=h
        depth[h,s]+=1
        key=data[i*40:i*40+33]
        assert key not in seen
        seen.add(key)
        p=chess.Board(None)
        p.turn=bool(w&16)
        p.castling_rights=chess.BB_H1
        occ=a|b|c
        assert w&~occ==0
        # Decode each square by the 3-bit piece code.
        for sq in chess.scan_forward(occ):
            code=((a>>sq)&1) | (((b>>sq)&1)<<1) | (((c>>sq)&1)<<2)
            p.set_piece_at(sq,chess.Piece(code,sq==4 or bool(w&(1<<sq))))
        assert p.is_valid() and not p.has_legal_en_passant()
        turn[s,int(not p.turn)^s]+=1
        moves=list(p.generate_legal_moves())
        assert moves or not p.is_check()
        # In normalized K only e1/h1 moves and captures on h1 can remove K.
        edges+=sum(m.from_square not in (4,7) and m.to_square!=7 for m in moves)
        oo=chess.Move(4,6) in moves
        assert oo==bool(flags&512)
        mirrors+=int(oo or i%2048==0)
        if oo:
            castle[s]+=1
            idx,cr,uci,parent,child=next(exits)
            assert (int(idx),int(cr),uci)==(i,4 if s else 1,'e8g8' if s else 'e1g1')
            actual=p.mirror() if s else p
            assert fen(actual)==parent and parent not in parents and child not in children
            parents.add(parent)
            children.add(child)
            actual.push_uci(uci)
            assert fen(actual)==child and actual.is_valid() and not actual.castling_rights
    assert next(exits,None) is None and len(parents)==len(children)==79804
    assert edges==d['edges'] and mirror_count==mirrors
    assert turn=={(0,0):268746,(0,1):322753,(1,0):322626,(1,1):268730}
    assert castle=={0:39902,1:39902}
    assert depth[0,0]+depth[0,1]==roots and previous==d['depth']
    print('Exterior',len(seen),turn,castle,'edges',edges,'mirrors',mirrors)
    print('Depth K k total')
    for h in range(previous+1):
        print(h,depth[h,0],depth[h,1],depth[h,0]+depth[h,1])
    proofs={}
    for line in Path('../c04_k_pair_castle_exits/certificates.jsonl').read_text().splitlines():
        r=json.loads(line)
        k=(r['starter'],r['parent'])
        assert k not in proofs
        proofs[k]=r
    core=Counter()
    for starter,zone,parent in rows('castle_open.tsv'):
        s=int(starter)
        core[s]+=1
        assert zone=='core'
        p=chess.Board(parent)
        assert p.is_valid() and p.turn and p.castling_rights==chess.BB_H1
        actual=p.mirror() if s else p.copy()
        assert fen(actual) not in parents
        parents.add(fen(actual))
        actual.push_uci('e8g8' if s else 'e1g1')
        assert actual.is_valid() and not actual.castling_rights and fen(actual) not in children
        children.add(fen(actual))
        p.push_uci('e1g1')
        r=proofs.pop((s,parent))
        assert r['target']==fen(p)
        for j,field in enumerate(('white','black')):
            q=chess.Board()
            q.turn=not j
            for token in r[field].split():
                q.push_uci(token)
            assert q.is_valid() and fen(q)==r['target']
    assert not proofs and core=={0:1718,1:1720}
    print('Core',core,'C4 Core proof join and both games passed. Unique actual parents, children',len(parents),len(children))
    print('PASS chess',chess.__version__)

if __name__=='__main__':
    check()
