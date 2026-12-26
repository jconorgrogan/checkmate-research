"""Compute nine exclusive counts, B1/B2 castle totals and A coverage from frozen data."""
from audit_common import *
import csv
def table(path):
    with path.open() as f:
        return list(csv.DictReader(f,delimiter='\t'))
def score():
    c1=unique(((r['cr'],r['group']),int(r['T'])) for r in table(out(1)/'summary.tsv'))
    c2=read(folder(2)/'pod_b_results/summary.json')
    c3=read(out(3)/'result.json')['no_prior_castle']
    c5=read(out(5)/'closure.json')
    c6=table(out(6)/'totals.tsv')
    t=folder(11)/'turn2'
    c11=read(t/'result.json')
    clan={}
    def add(mask,total,exits):
        require(mask not in clan,mask)
        clan[mask]=[total,total%2,exits]
    require(c11['U_mates']==c11['remaining']==c11['one_starter_exterior']==0,'C11')
    log=(t/'interior.log').read_text()
    for k,num in [('Legal Phi=0',2082209125),('Reachable',2079173445),('DblChk',3034750),('InDeg0',930)]:
        require(any(line.startswith(k) and 'Tot='+str(num) in line for line in log.splitlines()),k)
    require(2082209125-3034750-930==c11['U']==1039588159+1039585286,'BFS')
    add('-',c11['U'],0)
    for m,k in [('K','1'),('k','4')]:
        r=c3[k]
        require(r['open']==r['hard']==r['mates']==0 and r['core_castles']==r['core_paired']+r['core_castle_open'],m)
        add(m,r['T'],r['core_castles']+r['ext_castles'])
    for m in 'Qq':
        require(c2['open']==c2['mates']==c2[m]['castle_open']==c2[m]['core_castles']==0,m)
        add(m,c2[m]['legal']['total'],0)
    for m in ['Kk','Qq']:
        d=c5[m]
        require(sum(d['paired'].values())==d['legal'] and d['open']==d['survivors']==c5['failures']==0,m)
        add(m,d['states'],d['legal'])
    require(len(c6)==4 and all(r['legal']==r['paired'] and r['open']=='0' for r in c6),c6)
    for m,k in [('Kq','9'),('Qk','6')]:
        require(c1[k,'mates']==0,k)
        add(m,c1[k,'LEGAL'],sum(int(r['legal']) for r in c6 if r['cr']==k))
    require([n for n,_,_ in clan.values()]==[2079173445,2551188222,2551188952,1204741840,1204741616,3123456446,698438642,1477078276,1477078098],clan)
    for m,v in clan.items():print(m,*v)
    print('nine U sum, castle edges',sum(x[0] for x in clan.values()),sum(x[2] for x in clan.values()))
    print('HB1',sum(x[2] for k,x in clan.items() if len(k)==2),'HB2',sum(x[2] for k,x in clan.items() if len(k)==1))
    frames=table(t/'closed_frames.tsv')
    require(len(frames)==16875 and {int(k['id']) for k in frames}==set(range(16875)),'frames')
    fields='split prepay propagated local_seeds C11_repairs'.split()
    for r in frames:
        require(sum(int(r[k]) for k in fields)==int(r['exitW'])+int(r['exitB']) and r['remaining']=='0',r)
    summary={k:sum(int(r[k]) for r in frames) for k in fields}
    require(sum(summary.values())==c11['closed_exits']==28061184465 and c11['both']==56122368930,summary)
    print('A',summary)
    print('C11',c11)
    print('C10',read(out(10)/'boundary.json'))
    return dict(clan=clan,classes=summary)
if __name__=='__main__':
    (HERE/'turn5_score.json').write_text(json.dumps(score(),indent=2)+'\n')
