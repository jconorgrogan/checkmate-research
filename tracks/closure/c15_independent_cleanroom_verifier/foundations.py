"""Preliminary checks of archived, potentially incomplete outputs. Never certifies closure."""
from verify_closure_master import (ROOT, A3, S2, S3, WHITE, BOTH, LEAN, MASTER, rows, unique,
    load, require, key, game, play, start, edge, board, anchors, reference, frame_rows, bit, digest)
from collections import Counter
import chess
import re
import traceback
import json
import sys
import kk_ledger

A = kk_ledger.A
B = ROOT/'tracks/phase3/a02_qq_clan/results_final'
U = ROOT/'tracks/phase5/s04_cr0_exhaustive_closure/out'
C8 = ROOT/'tracks/closure/c08_cr0_shard2/out'


def table(path):
    with path.open() as f:
        header = f.readline().split()
    require(len(set(header))==len(header),path)
    for values in rows(path,' '.join(header)):
        yield dict(zip(header,values))


def arithmetic(path):
    result = {}
    for name,w,b,total,p in rows(path,'class WTM BTM total parity'):
        require(name not in result and int(w)+int(b)==int(total) and int(total)%2==int(p),name)
        result[name]=(int(w),int(b))
    return result


def segment(src,moves,dst):
    b = play(board(src),moves)
    require(key(b)==dst, f'{src} {moves[:40]} -> {key(b)} expected {dst}')


def a1():
    core=arithmetic(A/'core.tsv')
    require(core==arithmetic(A/'close_open_core.tsv'),'core repeat')
    sums=Counter()
    for i,r in enumerate(table(A/'close_open_frames.tsv'),1):
        for field in ['W','B','rawW','rawB']:
            sums[r['extra'],field]+=int(r[field])
    require(i==136336,i)
    for x,name in [('0','V4'),('1','H4_H5')]:
        for prefix in ('','raw'):
            require(tuple(sums[x,prefix+c] for c in 'WB')==core[(prefix+'_' if prefix else '')+name],sums)
    final=arithmetic(A/'final_total.tsv')
    for j in (0,1):
        require(sum(final[k][j] for k in ('V4','H4_H5','Run4_Exterior','NewLeaks'))==
                final['TOTAL'][j]==(1561730679,1561725767)[j],final)
    stats,=table(A/'close_open_status.tsv')
    require([int(stats[x]) for x in 'roots loaded tested paired new edges open newMates newEP'.split()]
            ==[116,3361114,348,232,116,232,0,0,0],stats)
    old=Counter(r['fen'] for r in table(A/'open.tsv'))
    new={r['fen'] for r in table(A/'close_open_leaks.tsv')}
    require(old.total()==580 and set(old)==new and len(new)==116,'root reconciliation')
    for file,count in [('core-games',3),('games',100)]:
        for n,(_,dst,moves) in enumerate(rows(A/(file+'.tsv'),'class fen uci'),1):
            game(True,moves,dst)
        require(n==count,file)
    seen = {'W':set(),'B':set()}
    for n,(side,dst,moves) in enumerate(rows(A/'close_open_games.tsv','starter fen uci'),1):
        game(side=='W',moves,dst)
        seen[side].add(dst)
    children=set()
    for fen in new:
        b=board(fen)
        for move in b.legal_moves:
            b.push(move)
            if b.castling_xfen()=='Kk':
                children.add(key(b))
            b.pop()
    require(n==580 and len(children)==232 and seen=={'W':new|children,'B':children},(n,len(children)))
    for n,(_,src,moves,dst) in enumerate(rows(A/'walks.tsv','class from uci to'),1):
        segment(src,moves,dst)
    require(n==425,n)
    print('A1 frames',i,'core',core,'final',final,'683 games, 425 walks, 232 paired children')


def qq(white,moves,dst):
    prefix=('g1h3 g8h6 h1g1 h8g8 g1h1 g8h8 h3g1 h6g8 ' if white else
            'g8h6 g1h3 h8g8 h1g1 g8h8 g1h1 h6g8 h3g1 ')
    require(key(play(start(white),prefix))==key(start(white)).replace('KQkq','Qq'),'Qq prefix')
    game(white,prefix+moves,dst)


def a2():
    census={}
    for name,*nums in rows(B/'census.txt','name w_no w_ep b_no b_ep WTM BTM Total mod2'):
        u,v,x,y,w,k,t,p=map(int,nums)
        require(name not in census and (u+v,x+y,w+k,t%2)==(w,k,t,p),name)
        census[name]=(w,k)
    summary=load((B/'summary.json').read_text())['summary']
    audit=load((B/'audit.json').read_text())
    require(audit['exterior']==31742 and audit['minus']==0 and not summary['mate_keys'],audit)
    for i,turn in enumerate(('WTM','BTM')):
        def group(prefix):
            return sum(v[i] for k,v in census.items() if k.startswith(prefix+'/'))
        legal=group('core')-group('paired')+group('outside')
        diff=group('raw')-group('effective')+group('plus')
        require((legal,diff,legal+diff)==tuple(summary[k][turn] for k in ('legal','difference','FEN')),
                (legal,diff,group('effective')))
    for k,count in [('legal',698438642),('FEN',3943425956),('difference',3244987314)]:
        val=summary[k]
        require(val['Total']==val['WTM']+val['BTM']==count and val['mod2']==count%2,k)
    byclass=Counter()
    seen=set()
    castles=Counter()
    ep=0
    for name,depth,dst,src,m in rows(B/'exterior.txt',5):
        b=board(src)
        move=chess.Move.from_uci(m)
        require(b.is_legal(move) and b.uci(move)==m,src)
        b.push(move)
        require(b.is_valid() and b.castling_xfen()=='Qq' and key(b)==key(b,'legal')==dst
                and dst not in seen and not b.is_checkmate(),dst)
        seen.add(dst)
        ep+=b.has_legal_en_passant()
        byclass['outside/'+name+'_d'+depth,int(not b.turn)]+=1
        for castle in b.generate_castling_moves():
            castles[dst,castle.uci(),edge(dst,castle.uci(),castle=True)]+=1
    require(len(seen)==31742 and ep==1120,(len(seen),ep))
    require(byclass==Counter({(k,i):v[i] for k,v in census.items() if k.startswith('outside/') for i in (0,1)}),byclass)
    require(castles==Counter((s,m,d) for _,_,s,m,d in rows(S3/'out/castle_open.tsv',5)) and
            castles.total()==20,'Qq vs S3')
    for n,(_,flag,dst,moves) in enumerate(rows(B/'replay.txt',4),1):
        qq(bit(flag),moves,dst)
    require(n==132,n)
    for n,(_,dst,moves) in enumerate(rows(B/'dual_witnesses.txt',3),1):
        qq(True,moves,dst)
    require(n==6,n)
    print('A2',summary['legal'],summary['FEN'],len(seen),'parent edges',ep,'EP, 138 games. Qq=S3',Counter(m for s,m,d in castles))


def a3():
    frames=reference()
    groups={}
    for v in frames.values():
        c=groups.setdefault(v[0],Counter())
        c.update(dict(zip('boards wtm btm exitW exitB dpW dpB merge return residual'.split(),v[1:])))
        c['frames']+=1
    total=sum(groups.values(),Counter())
    require((total['wtm'],total['btm'],total['boards'],total['dpW']+total['dpB'],total['return'])==
            (1039588159,1039585286,2327464500,10120119148,70500),total)
    log=(A3/'logs/census.log').read_text().splitlines()
    for line in log[:3]:
        row={k:int(n) for k,n in re.findall(r'(\w+)=(\d+)',line)}
        g=groups[row['seals']]
        for name in 'boards WTM BTM exitW exitB dpW dpB merge seal_return'.split():
            require(g[name.replace('seal_','') if name not in ('WTM','BTM') else name.lower()]==row[name],name)
        require(row['legal']-row['double_check']-row['goe']==g['wtm']+g['btm'],row)
        require(sum(row[f] for f in ('fast_cycle','replay_cycle','delayed_dp','listed'))==g['merge']+g['return'],row)
    require(f'exits_white_start={WHITE} exits_both_starters={BOTH}' in log[-1],log[-1])
    require((U.parent/'reference.tsv').read_bytes()==(A3/'logs/frames.tsv').read_bytes(),'S4 reference')
    for path in ('goe_cleanroom.txt','a_plus_r3_cleanroom.tsv'):
        require((A3/'logs'/path).read_bytes()==(A3/'logs2'/path).read_bytes(),path)
    goe=set((A3/'logs2/goe_cleanroom.txt').read_text().splitlines())
    require(len(goe)==930 and goe==set((A3/'logs/eden.txt').read_text().splitlines()),'GoE')
    for fen in goe:
        board(fen)
    plus=set()
    for row in table(A3/'logs2/a_plus_r3_cleanroom.tsv'):
        x=row['x_none_fen']
        edge(row['w_fen'],row['single_uci'],x)
        edge(row['u2_fen'],row['dp_uci'],x)
        plus.add(x)
    require(len(plus)==780,'A+')
    print('A3',groups,'total',total,'GoE',len(goe),'A+',len(plus))
    status=Counter()
    cases=unique((r['id'],r) for r in map(load,(A3/'logs2/cases.jsonl').read_text().splitlines()))
    fix=load((A3/'logs2/e4360.json').read_text())
    for k,r in cases.items():
        if k=='E4360':
            require(r['target']==fix['target'] and fix['status']=='DUAL_LEGAL_AND_RAW_NONE',k)
            for moves in fix['games'].values():
                game(False,moves,r['target'],mode='raw')
            r=fix
        status[r['status']]+=1
        for side in ('white','black'):
            b=game(side=='white',r[side],r['target'],mode='legal')
            require(key(b,'raw')==r.get('raw_'+side,r['target']),k)
    require(status=={'DUAL_LEGAL':93,'DUAL_LEGAL_AND_RAW_NONE':1,'KNOWN_A_PLUS':12,'DUAL_RAW_NONE':13},status)
    print('A3 repairs',status)
    for kind,count in [('games',810),('fen',780)]:
        ids=set()
        differences=[]
        mates=0
        targets=set()
        replies=0
        for i in range(5):
            for idx,_,st,_,dst,rw,rb,w,b in rows(A3/f'logs/{kind}.{i}.tsv',9):
                require(st=='OK' and idx not in ids,idx)
                ids.add(idx)
                targets.add(dst)
                a=game(True,w,dst,mode='legal')
                z=game(False,b,dst,mode='legal')
                require((key(a,'raw'),key(z,'raw'))==(rw,rb),idx)
                mates+=a.is_checkmate()
                if key(a)!=dst or key(z)!=dst:
                    differences.append((idx,key(a),key(z)))
                if kind=='fen':
                    require(set(a.legal_moves)==set(z.legal_moves),idx)
                    for m in list(a.legal_moves):
                        a.push(m)
                        z.push(m)
                        require(key(a,'raw')==key(z,'raw'),idx)
                        a.pop()
                        z.pop()
                        replies+=1
        require(len(ids)==count and (kind!='fen' or (targets==plus and replies==20278)),(kind,len(ids),replies))
        print('A3',kind,len(ids),'mates',mates,'pseudo vs legal',differences,'replies',replies)


def s2():
    ref=unique((x['cr'],x) for x in table(S2.parent/'reference.tsv'))
    core=unique((x['cr'],x) for x in table(S2/'core.tsv'))
    require(set(core)=={'1','4'},core)
    for cr,r in core.items():
        for group in ['v4','patch','core']:
            for t in 'WBT':
                k=group+'_'+t
                require(ref[cr][k]==r[k],k)
        require(int(r['core_W'])+int(r['core_B'])==int(r['core_T'])==int(r['v4_T'])+int(r['patch_T']) and r['mates']=='0',cr)
    require(sum(int(x['core_T']) for x in core.values())==5101194319,core)
    opening=set()
    for i,(flag,dst,moves) in enumerate(rows(S2/'games.tsv',3),1):
        b=game(bit(flag),moves,dst)
        if b.board_fen()==chess.STARTING_BOARD_FEN and b.turn==bit(flag):
            opening.add(dst)
    require(i==68 and len(opening)==32,i)
    methods=Counter()
    for flag,method,src,dst,base,moves in rows(S2/'certificates.tsv',6):
        bit(flag)
        edge(src,'e1g1',dst,castle=True)
        segment(base,moves,dst)
        methods[method]+=1
    require(methods=={'wait':6,'knight':6,'retro':6},methods)
    fronts=anchors()
    splits=Counter((k.split('/')[0],v[0]) for k,v in fronts.items())
    require((splits['S2','0'],splits['S2','1'])==(1718,1720),splits)
    print('S2',core,'68 games',methods,'all anchors',splits,'unique',len(set(fronts.values())))
    print('S2 last line',(S2/'solve.log').read_text().splitlines()[-1])


def s3():
    for tag in ('summary','open'):
        require((S3/f'input/checkpoint_{tag}.tsv').read_bytes()==(S3/f'out/{tag}.tsv').read_bytes(),tag)
    for base,paths in [(A,['leaks.bin.gz','close_open_leaks.tsv','classes.tsv','final_total.tsv','close_open_status.tsv']),
                      (B,['census.txt','exterior.txt','summary.json'])]:
        for f in paths:
            require(digest(base/f)==digest(S3/'input'/f),f)
    ref=unique((r['cr'],r) for r in table(S3/'input/master_exact.tsv'))
    values={}
    for mask,g,w,b,t,p in rows(S3/'out/summary.tsv','cr group W B T parity'):
        require(int(w)+int(b)==int(t) and int(t)%2==int(p) and (mask,g) not in values,g)
        values[mask,g]=int(t)
        if g in ('v4','patch','core','historical_s0','v5'):
            require([w,b,t]==[ref[mask][g+'_'+c] for c in 'WBT'],g)
    for mask,bound in [('9',1477078208),('6',1477078030)]:
        require(values[mask,'BOUND']==bound==sum(values[mask,k] for k in
                ['v4','patch','v5']+['depth'+str(i) for i in range(8)]),mask)
    for i,(_,src,moves,dst) in enumerate(rows(S3/'out/walks.tsv',4),1):
        segment(src,moves,dst)
    require(i==769,i)
    malformed=[]
    samples=Counter()
    for i,line in enumerate((S3/'out/castle_paths.tsv').read_text().splitlines(keepends=True),1):
        r=line.rstrip('\n').split('\t')
        if len(r)!=8 or not line.endswith('\n'):
            malformed.append((i,len(r)))
            continue
        tag,flag,s,m,d,_,base,path=r
        edge(s,m,d,castle=True)
        segment(base,path,d)
        samples[tag]+=1
    require(malformed==[(1302,5)] and samples.total()==1301,(malformed,samples))
    print('S3',values,'769 walks',samples,'BLOCKED malformed rows (line,width)',malformed)
    print('S3 last events',(S3/'out/castles_castles.log').read_text().splitlines()[-2:])


def examples(folder):
    partial=[]
    tags=Counter()
    for i,line in enumerate((folder/'examples.tsv').read_text().splitlines(keepends=True),1):
        r=line.rstrip('\n').split('\t')
        if len(r)!=9 or not line.endswith('\n'):
            partial.append((i,len(r)))
            continue
        tag,prefix,frame,flag,s,m,d,base,path=r
        game(bit(flag),prefix,s,pure=True)
        edge(s,m,d)
        segment(base,path,d)
        tags[tag]+=1
    print(folder.parent.name,'examples',tags,'rejected',partial)
    return tags,partial


def s4():
    reg=unique((k,(kind,dst)) for k,kind,dst in rows(U/'regression.tsv',3))
    cases=unique((k,v) for k,*v in rows(U.parent/'cases.tsv',6))
    require(cases.keys()==reg.keys() and len(cases)==94,'cases')
    for group,letter,why in [('exit','E','opposite_miss'),('games','G','game_miss')]:
        failures=unique((x['req'][0]+str(x['j']),x) for i in range(5)
                        for x in map(load,(A3/f'logs/{group}.{i}.errors.jsonl').read_text().splitlines()))
        require(set(failures)=={k for k in cases if k.startswith(letter)}
                and all(r['result']==why for r in failures.values()),group)
    for k,(src,m,dst,w,b) in cases.items():
        pure=k.startswith('E')
        require(reg[k]==('pure' if pure else 'full',dst),k)
        if pure:
            edge(src,m,dst)
            require(w.split()[-1]==m,k)
            game(True,w.rsplit(' ',1)[0],src,pure=True)
        for side,moves in [(True,w),(False,b)]:
            game(side,moves,dst)
            if pure:
                game(side,moves,dst,pure=True)
    prefixes=set()
    for file,flag,moves in rows(U/'prefixes.tsv',3):
        end=play(start(bit(flag),True),moves)
        goal=start(not bit(flag),True)
        goal.remove_piece_at(chess.A7+int(file))
        require(key(end)==key(goal),key(end))
        prefixes.add((file,flag))
    require(len(prefixes)==16,prefixes)
    hist=unique((m,int(n)) for n,m in (l.split() for l in (U/'open_moves_summary.txt').read_text().splitlines()))
    require(hist=={'f2g3':63663,'c2b3':60172,'c6b8':62,'f6g8':24} and sum(hist.values())==123921,hist)
    require('frames 567 ' in (U/'run.log').read_text() and 'Killed' in (U/'run.log').read_text(),'S4 progress')
    print('S4',Counter(k[0] for k in cases),len(prefixes),'prefixes',hist,'BLOCKED',
          {f: (U/f).stat().st_size if (U/f).is_file() else None for f in
           ['frames.tsv','open.tsv','seeds.tsv','returns.tsv','status.json','verified.json']})
    tags,broken=examples(U)
    require(tags.total()==18 and broken==[(19,7)],broken)


def c8(full=True):
    frames=unique(frame_rows(C8/'frames.tsv',reference(),False))
    status=load((C8/'status.json').read_text())
    require(len(frames)==status['frames'] and set(frames)==set(range(status['frame_start'],status['frame_end']+1)),status)
    for attr,idx in [('seeds',13),('open',14)]:
        c=Counter()
        for id_,flag,s,m,d,*rest in rows(C8/(attr+'.tsv'),7 if attr=='seeds' else 5,empty=True):
            bit(flag)
            if full or not rest:
                edge(s,m,d)
                if rest:
                    segment(*rest,d)
            else:
                require(len(s.split())==len(d.split())==len(rest[0].split())==4 and rest[1].strip(),id_)
            c[int(id_)]+=1
        require(c==Counter({k:v[idx] for k,v in frames.items()}) and c.total()==status[attr],attr)
    for i,(flag,s,m,d) in enumerate(rows(C8/'returns.tsv',4),1):
        bit(flag)
        edge(s,m,d)
    require(i==status['returns']==sum(v[9] for v in frames.values()),i)
    rules=Counter()
    for tag,idx,flag,s,m,d,base,path in rows(C8/'rules.tsv',8):
        require(int(idx) in frames and tag in ('PxN','NxR'),tag)
        bit(flag)
        edge(s,m,d)
        segment(base,path,d)
        rules[tag]+=1
    require(rules=={'PxN':status['pxn'],'NxR':status['nxr']},rules)
    print('C8 seed verification', 'full segments' if full else 'structure and counts only',status,'rules',rules)
    tags,partial=examples(C8)
    require(not partial,partial)


def c8_schema():
    c8(False)


def evidence():
    files={}
    for path in [A.parent,B.parent,A3,S2.parent,S3,U.parent]:
        items=list((ROOT/'reports'/path.parent.name).glob(path.name[:3]+'_astra*.md'))
        require(len(items)==1 and items[0].read_text().strip(),path)
        for f in [*items,*path.rglob('*')]:
            if f.is_file():
                files[str(f.relative_to(ROOT))]={'bytes':f.stat().st_size,'sha256':digest(f)}
    print(json.dumps(files,indent=2,sort_keys=True))


def run(names):
    failed=[]
    for name in names:
        try:
            globals()[name]()
        except Exception:
            failed.append(name)
            traceback.print_exc()
    print('preliminary only, unexpected errors',failed)
    return int(bool(failed))


if __name__=='__main__':
    require(chess.__version__=='2.0.0',chess.__version__)
    if sys.argv[1:]==['evidence']:
        evidence()
    else:
        sys.exit(run(sys.argv[1:] or ['a1','a2','a3','s2','s3','s4','c8_schema']))
