"""C15. Local, fail-closed evidence checks. See the preliminary report for contracts."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import chess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
LEAN = ROOT / 'lean-checkmate'
MASTER = LEAN / 'Checkmate/BoardOnlyMasterReduction.lean'
N = 16875
WHITE = 28061184465
BOTH = 56122368930
S2 = ROOT / 'tracks/phase5/s02_k_pair/out'
S3 = ROOT / 'tracks/phase5/s03_kq_qk_and_castling_closure'
A3 = ROOT / 'tracks/phase3/a03_audit_cr0_odd'
FRAME = 'id seals boards wtm btm exitW exitB dpW dpB merge ret split prepay flood seeds open'
REFERENCE = 'frame seals candidates wtm btm exitW exitB dpW dpB merge return residual'


def require(ok, why):
    if not ok:
        raise ValueError(why)


def unique(items):
    out = {}
    for k, v in items:
        require(k not in out, f'duplicate {k}')
        out[k] = v
    return out


def load(s):
    return json.loads(s, object_pairs_hook=unique, parse_constant=lambda x: require(False,x))


def rows(path, schema, *, empty=False):
    header = schema.split() if isinstance(schema,str) else None
    width = len(header) if header else schema
    with path.open() as f:
        if header:
            require(f.readline().rstrip('\n').split('\t')==header, f'{path} header')
        n = 0
        for n, line in enumerate(f,1):
            data = line.rstrip('\n').split('\t')
            require(line.endswith('\n') and len(data)==width, f'{path} truncated or bad width row {n}')
            yield data
        require(n or empty, f'{path} empty')


def number(x):
    require(re.fullmatch('0|[1-9][0-9]*',x), f'bad counter {x!r}')
    return int(x)


def bit(x):
    require(x in ('0','1'), f'bad starter {x}')
    return x=='0'


def key(b, mode='pseudo'):
    return b.epd(en_passant={'pseudo':'xfen','legal':'legal','raw':'fen'}[mode])


def board(fen, mode='pseudo'):
    require(type(fen) is str and len(fen.split())==4, f'four fields required including eff_ep {fen}')
    b = chess.Board(fen)
    require(b.is_valid() and key(b, mode)==fen, f'illegal or noncanonical {mode} key {fen}')
    return b


def start(white, pure=False):
    b = chess.Board()
    b.turn = white
    if pure:
        b.castling_rights = 0
    return b


def flip(m):
    return chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion)


def symmetric(b, t):
    # Check the raw EP square too, before any projection.
    f = chess.flip_vertical
    require(b.turn != t.turn and f(b.castling_rights)==t.castling_rights and
            (None if b.ep_square is None else b.ep_square ^ 56)==t.ep_square and
            f(b.occupied_co[1])==t.occupied_co[0] and f(b.occupied_co[0])==t.occupied_co[1] and
            all(f(b.pieces_mask(i, True) | b.pieces_mask(i, False)) ==
                (t.pieces_mask(i, True) | t.pieces_mask(i, False)) for i in chess.PIECE_TYPES)
            and b.has_pseudo_legal_en_passant()==t.has_pseudo_legal_en_passant()
            and b.has_legal_en_passant()==t.has_legal_en_passant(), 'tau mismatch')


def play(b, uci, mirror=None):
    t = b.mirror()
    require(b.is_valid() and t.is_valid(), 'invalid base')
    symmetric(b,t)
    moves = uci.split()
    if mirror is not None:
        mirror = mirror.split()
        require(len(mirror)==len(moves),'tau length')
    for i,s in enumerate(moves):
        m = chess.Move.from_uci(s)
        r = flip(m)
        require(m and not m.drop and b.is_legal(m) and b.uci(m)==s and t.is_legal(r),
                f'illegal ply {i+1} {s}')
        if mirror is not None:
            require(mirror[i]==r.uci(),f'tau ply {i+1}')
        b.push(m)
        t.push(r)
        symmetric(b,t)
    require(b.is_valid() and t.is_valid() and b.is_checkmate()==t.is_checkmate(),'terminal legality')
    return b


def game(white, moves, target, *, mode='pseudo', pure=False, mirror=None):
    b = play(start(white,pure),moves,mirror)
    require(key(b,mode)==target,f'game endpoint {key(b,mode)} expected {target}')
    return b


def edge(src, move, dst=None, *, castle=False, mode='pseudo'):
    b = board(src,mode)
    require(len(move.split())==1 and move==move.strip(), 'edge needs one move')
    if castle:
        require(b.is_castling(chess.Move.from_uci(move)), 'expected castle')
    b = play(b,move)
    require(dst is None or key(b,mode)==dst, f'edge {src} {move} gives {key(b,mode)} vs {dst}')
    return key(b,mode)


def dual(record):
    require(set(record)=={'kind','target','W','B'}, 'dual fields')
    kind = record['kind']
    require(kind in ('exit','mate','paired'), 'bad kind')
    target = record['target']
    b = board(target)
    require(kind!='mate' or b.is_checkmate(), 'false mate')
    for side in ('W','B'):
        witness = record[side]
        require(set(witness)=={'start','moves','tau'} and all(type(v) is str and v.strip() for v in witness.values()), 'missing dual/tau witness')
        white = side=='W'
        require(witness['start']==key(start(white)), 'wrong initial array/turn/rights/EP')
        end = game(white,witness['moves'],target,mirror=witness['tau'])
        require(key(end.mirror())==key(b.mirror()),'tau endpoint')


def reference():
    data = unique((number(i),tuple(map(number,v))) for i,*v in rows(A3/'logs/frames.tsv',REFERENCE))
    require(set(data)==set(range(N)) and all(v[-1]==0 for v in data.values()), 'bad A3 frame universe')
    totals(sum(v[4]+v[5] for v in data.values()), BOTH)
    return data


def totals(white,both):
    require((white,both)==(WHITE,BOTH) and both==2*white, f'exit totals {white}/{both}')


MIRRORED = FRAME.replace(' btm ',' mirror_btm ')+' mirror_id'


def frame_matches(i,v,ref):
    if i not in ref or len(v) not in (15,16):
        return False
    j=v[15] if len(v)==16 else i
    return j in ref and all(v[k]==ref[j if k in (3,5,7) else i][k] for k in range(8 if len(v)==16 else 10))


def frame_rows(path,ref,closed=True):
    with path.open() as f:
        schema = MIRRORED if f.readline().split()==MIRRORED.split() else FRAME
    for line in rows(path,schema):
        i,*v = map(number,line)
        require(frame_matches(i,v,ref),f'frame {i} A3 mismatch')
        require(sum(v[10:14])+v[14]==v[4]+v[5], f'frame {i} coverage arithmetic')
        require(not closed or v[14]==0, f'frame {i} open')
        yield i, v


def partition(shards,ref):
    require(set(shards)=={7,8,9,10}, 'need C7 through C10')
    raw = Counter()
    owner = {}
    black_owner = {}
    overlap = Counter()
    n = 0
    for shard,values in shards.items():
        seen = 0
        for i,v in values:
            require(frame_matches(i,v,ref) and
                    v[14]==0 and sum(v[10:14])==v[4]+v[5], f'unverified frame {i}')
            if i in owner:
                overlap[owner[i],shard] += 1
            j = v[15] if len(v)==16 else i
            if j in black_owner:
                overlap['B',black_owner[j],shard] += 1
            black_owner[j] = shard
            raw.update({8:v[8],9:v[9]})
            owner[i] = shard
            n += v[4]+v[5]
            seen += 1
        require(seen, f'empty shard {shard}')
    gaps = (set(range(N))-owner.keys()) | (set(range(N))-black_owner.keys())
    require(not overlap and not gaps and len(owner)==N,
            f'overlap {overlap} gaps {len(gaps)} first {sorted(gaps)[:10]}')
    require(all(raw[k]==sum(v[k] for v in ref.values()) for k in (8,9)), 'merge/return totals')
    totals(n,2*n)
    return dict(frames=N,overlap=0,gaps=0,white=n,both=2*n)


def anchors():
    # Preserve occurrence IDs, normalized orientation and source bits.
    result = {}
    for i,(mask,group,src) in enumerate(rows(S2/'castle_open.tsv',3),1):
        require(mask in ('0','1') and group=='core' and src.split()[1:3]==['w','K'],src)
        result[f'S2/{i}']=(mask,src,'e1g1',edge(src,'e1g1',castle=True))
    for i,(depth,mask,limit,src) in enumerate(rows(S3/'input/checkpoint_open.tsv',4),1):
        require(depth in ('2','6') and mask in ('1','2') and limit=='500000',src)
        board(src)
        result[f'S3node/{i}']=(mask,src,'',src)
    for i,(group,flag,src,m,dst) in enumerate(rows(S3/'out/castle_open.tsv',5),1):
        require(group=='exterior' and flag=='0',src)
        result[f'S3/{i}']=(flag,src,m,edge(src,m,dst,castle=True))
    require(Counter(k.split('/')[0] for k in result)=={'S2':3438,'S3node':33,'S3':20}, 'frontier size')
    return result


def records(path):
    with path.open() as stream:
        n = 0
        for n,line in enumerate(stream,1):
            require(line.endswith('\n'),f'truncated {path} row {n}')
            yield load(line)
        require(n, f'empty {path}')


def graph(obligations, proofs, required, counts):
    """Two complete sorted-by-occurrence streams, not a join on a lossy board hash."""
    from itertools import zip_longest
    pending = dict(required)
    branches = Counter()
    for index,(o,p) in enumerate(zip_longest(obligations,proofs),1):
        require(o and p and set(o)=={'id','branch','anchor','flag','source','move','target'} and
                set(p)=={'id','witness'}, f'unclosed/malformed edge {index}')
        require(type(o['id']) is int and type(p['id']) is int and o['id']==index==p['id'], 'bad sequence')
        branch = o['branch']
        require(branch in ('A','B1','B2'), 'unknown branch')
        branches[branch]+=1
        a,s,m,d = (o[k] for k in ('anchor','source','move','target'))
        if a:
            require(pending.pop(a,None)==(o['flag'],s,m,d), f'unknown or mismatched anchor {a}')
        rights=board(s).castling_xfen()
        require(rights in {'A':('-',),'B1':('Kk','Kq','Qk','Qq'),
                           'B2':('K','Q','k','q')}[branch], 'branch rights mismatch')
        if m:
            edge(s,m,d,castle=branch!='A')
            require(o['flag'] in ('0','1'),'missing direct starter')
        else:
            require(a.startswith('S3node/') and branch=='B1' and s==d,'missing castle')
        w = p['witness']
        require(w['target']==d and w['kind']=='paired','unclosed destination')
        dual(w)
        if m:
            # Source reachability must also be witnessed, not inferred from the child.
            candidates = [side for side in ('W','B') if w[side]['moves'].split()[-1]==m]
            side='W' if bit(o['flag']) else 'B'
            require(side in candidates,'wrong direct starter')
            prefix=' '.join(w[side]['moves'].split()[:-1])
            require(key(play(start(side=='W'),prefix))==s,'wrong exact parent')
            if branch in ('A','B2'):
                require(key(play(start(side=='W',True),prefix)).split()[:2]==s.split()[:2],
                        'requires uncastled history')
    require(not pending and branches==counts and set(branches)=={'A','B1','B2'},
            f'missing {len(pending)} anchors or wrong branch coverage {branches}')
    return dict(branches)


def exit_proof(r,p,i):
    require(r and p and set(p)=={'id','W','B','kind','target'} and
            type(p['id']) is int and p['id']==i,'unclosed exit')
    frame,starter,src,m,dst = r
    require(number(frame)<N and src.split()[2]=='-' and dst==p['target'] and p['kind']=='exit','root')
    edge(src,m,dst)
    dual({k:v for k,v in p.items() if k!='id'})
    line = p['W' if bit(starter) else 'B']['moves'].split()
    require(line and line[-1]==m,'exit move')
    game(bit(starter),' '.join(line[:-1]),src)


def audit_roots(inputs, proofs):
    from itertools import zip_longest
    hist = Counter()
    for i,(r,p) in enumerate(zip_longest(inputs,proofs),1):
        exit_proof(r,p,i)
        hist[r[3]]+=1
    require(hist=={'f2g3':63663,'c2b3':60172,'c6b8':62,'f6g8':24},'incomplete S4 roots')
    return sum(hist.values())


def boundary(inputs, proofs, ref):
    """Full explicit variant. Inventory in literal White-start coordinates, numeric frame order."""
    from itertools import zip_longest
    observed=Counter()
    prev=None
    for i,(r,p) in enumerate(zip_longest(inputs,proofs),1):
        exit_proof(r,p,i)
        frame,starter,src,m,dst=r
        order=(number(frame),src,m)
        require(starter=='0' and (prev is None or prev<order),'duplicate/unsorted/incorrect orientation')
        prev=order
        observed[order[0],src.split()[1]]+=1
    expected=Counter({(k,c):v[j] for k,v in ref.items() for j,c in [(4,'w'),(5,'b')]})
    require(observed==expected,'incomplete frame evidence')
    totals(observed.total(),2*observed.total())
    return observed.total()


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

ALLOWED = {'propext','Classical.choice','Quot.sound'}


def axioms(name, output):
    compact = ' '.join(output.split())
    prefix = "'"+name+"' "
    if compact==prefix+'does not depend on any axioms':
        return []
    match = re.fullmatch(re.escape(prefix)+r'depends on axioms: \[([^\]]+)\]',compact)
    require(match, f'missing/malformed axiom report {compact}')
    names = [a.strip() for a in match[1].split(',')]
    require(set(names)<=ALLOWED, f'forbidden axioms {set(names)-ALLOWED}')
    return names


def signature(expected, actual, prose):
    require(expected.strip() and actual.strip()==expected.strip(), 'signature drift')
    require(prose.count('```lean-signature\n'+expected.strip()+'\n```')==1,'missing or mismatched prose lock')


def lean_probe(source, names, *, build=True):
    """Run pinned local Lake in a disposable tree inside C15. No project cache writes."""
    import os
    version = (LEAN/'lean-toolchain').read_text().strip()
    require(version=='leanprover/lean4:v4.37.1',version)
    binpath = Path.home()/'.elan/toolchains/leanprover--lean4---v4.37.1/bin'
    require(names and all(re.fullmatch(r"[A-Za-z_][A-Za-z0-9_'.]*",n) for n in names),'unsafe theorem name')
    with tempfile.TemporaryDirectory(dir=HERE) as tmp:
        work = Path(tmp)
        env = {'PATH':str(binpath)+':/usr/bin:/bin','HOME':tmp,'TMPDIR':tmp,
               'LEAN_NUM_THREADS':'2','LAKE_NO_CACHE':'1'}
        (work/'lakefile.toml').write_text('name = "c15"\n[[lean_lib]]\nname = "Checkmate"\n')
        def run(*args):
            r = subprocess.run([str(binpath/'lake'),*args],cwd=work,env=env,
                               stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=600)
            require(r.returncode==0 and not re.search(r'\bsorry\b|sorryAx|ofReduceBool|trustCompiler',r.stdout),
                    r.stdout[-3000:])
            return r.stdout
        if build:
            for path in (LEAN/'Checkmate').rglob('*.lean'):
                p = work/path.relative_to(LEAN)
                p.parent.mkdir(parents=True,exist_ok=True)
                shutil.copyfile(path,p)
            require((work/'Checkmate/BoardOnlyMasterReduction.lean').read_text()==source,'stale Lean input')
            run('build','Checkmate.BoardOnlyMasterReduction')
            run('env','lean','Checkmate/BoardOnlyMasterReduction.lean')
            preamble='import Checkmate.BoardOnlyMasterReduction\n'
        else:
            run('env','lean','--version')
            preamble=source+'\n'
        result={}
        for name in names:
            path=work/'Probe.lean'
            path.write_text(preamble+f'#print axioms {name}\n')
            ax=axioms(name,run('env','lean','Probe.lean'))
            path.write_text(preamble+f'set_option pp.all true in\n#check @{name}\n')
            sig=run('env','lean','Probe.lean').strip()
            require(name in sig and ':' in sig,'empty Lean signature')
            result[name]={'axioms':ax,'signature':sig}
        return result


def discover():
    entries={}
    issues=[]
    for i in range(1,15):
        tag=f'c{i:02}'
        dirs=[p for p in (ROOT/'tracks/closure').glob(tag+'*') if p.is_dir()]
        reports=list((ROOT/'reports/closure').glob(tag+'*.md'))
        if len(dirs)!=1:
            issues.append(tag+' missing/ambiguous directory')
        if len(reports)!=1 or not reports[0].read_text().strip():
            issues.append(tag+' missing/ambiguous/empty report')
        files={}
        for path in dirs:
            for p in path.rglob('*'):
                if p.is_file() and '.lake' not in p.parts:
                    files[str(p.relative_to(ROOT))]=p.stat().st_size
        if not any(files.values()):
            issues.append(tag+' empty track')
        entries[tag]={'files':files,'reports':[str(p.relative_to(ROOT)) for p in reports]}
    if not MASTER.is_file() or not MASTER.stat().st_size:
        issues.append('missing '+str(MASTER.relative_to(ROOT)))
    if not (HERE/'manifest.json').exists():
        issues.append('no C15 reviewed manifest.json')
    return {'tracks':entries,'blockers':issues}


def checked(item):
    require(set(item)=={'path','sha256'},'file needs path and sha256')
    p=(ROOT/item['path']).resolve()
    require(p.is_relative_to(ROOT) and p.is_file() and p.stat().st_size and digest(p)==item['sha256'],
            f'missing, empty or changed {p}')
    return p


def lean_lock(lock):
    source=checked(lock['source'])
    prose=checked(lock['report'])
    require(source==MASTER and prose.parent==ROOT/'reports/closure' and prose.name.startswith('c13'),
            'wrong Lean/prose pair')
    data=lean_probe(source.read_text(),list(lock['signatures']))
    for name,item in data.items():
        signature(lock['signatures'][name],item['signature'],prose.read_text())
    return data


def stream_games(path):
    for i,r in enumerate(records(path),1):
        try:
            dual(r)
        except Exception as exc:
            raise ValueError(f'{path}:{i} {exc}') from exc
    return i


def manifest(path):
    require(path.resolve().parent==HERE, 'use an independently reviewed local C15 manifest')
    spec=load(path.read_text())
    require(set(spec)=={'games','frames','graph','roots','boundary','lean','reports'},'unknown/missing sections')
    reports=spec['reports']
    require(set(reports)=={f'c{i:02}' for i in range(1,15)}, 'missing report')
    for tag,item in reports.items():
        p=checked(item)
        require(p.parent==ROOT/'reports/closure' and p.name.startswith(tag) and p.suffix=='.md'
                and p.read_text().strip(),tag)
    require(spec['lean']['report']==reports['c13'],'Lean report mismatch')
    games=spec['games']
    require(set(games)=={f'c{i:02}' for i in range(1,12)},'missing track')
    for tag,group in games.items():
        require(group,'missing games '+tag)
        for batch in group:
            require(set(batch)=={'file','count'} and stream_games(checked(batch['file']))==batch['count'],tag)
    ref=reference()
    print(partition(unique((number(k),frame_rows(checked(f),ref)) for k,f in spec['frames'].items()),ref))
    g=spec['graph']
    require(set(g)=={'inventory','proofs','counts'},'bad graph spec')
    print(graph(records(checked(g['inventory'])),records(checked(g['proofs'])),anchors(),g['counts']))
    r=spec['roots']
    require(set(r)=={'inventory','proofs'},'bad roots spec')
    print(audit_roots(rows(checked(r['inventory']),5),records(checked(r['proofs']))))
    full=spec['boundary']
    require(set(full)=={'inventory','proofs'},'bad full boundary spec')
    print(boundary(rows(checked(full['inventory']),5),records(checked(full['proofs'])),ref))
    print(lean_lock(spec['lean']))
    print('Supplied inventories checked. No independent exhaustiveness inference or gate verdict.')


def main():
    require(chess.__version__=='2.0.0',chess.__version__)
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode',choices=['discover','manifest','frames','games','lean','lean-smoke','anchors','foundations'])
    cli.add_argument('files',type=Path,nargs='*')
    args=cli.parse_args()
    mode=args.mode
    files=args.files
    if mode=='discover':
        data=discover()
        print(json.dumps(data,indent=2))
        return 2 if data['blockers'] else 0
    if mode=='manifest':
        require(len(files)<=1,'one manifest required')
        manifest((files or [HERE/'manifest.json'])[0])
    if mode=='games':
        require(files,'no games')
        for p in files:
            print(p,stream_games(p))
    if mode=='frames':
        require(len(files)==4,'need four files in C7..C10 order')
        ref=reference()
        print(partition({i:frame_rows(f,ref) for i,f in enumerate(files,7)},ref))
    if mode=='anchors':
        print(Counter(k.split('/')[0] for k in anchors()))
    if mode=='lean':
        print(lean_lock(load((files or [HERE/'manifest.json'])[0].read_text())['lean']))
    if mode=='lean-smoke':
        print(lean_probe('theorem c15_smoke (p : Prop) (h : p) : p := h',['c15_smoke'],build=False))
    if mode=='foundations':
        import foundations
        foundations.kk_ledger.scan()
        return foundations.run(['a1','a2','a3','s2','s3','s4','c8'])
    return 0


if __name__=='__main__':
    try:
        sys.exit(main())
    except Exception as exc:
        sys.exit(f'BLOCKED {type(exc).__name__} {exc}')
