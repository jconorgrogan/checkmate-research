import json,hashlib,csv
from pathlib import Path
from verify import A,B,S,read,rows
assert __debug__
O=Path('out')
def get(n):return (O/n).read_text()
a=json.loads(get('audit.json'));r=json.loads(get('replay.json'))
assert r['by_group']==a['events'] and not r['failures'] and not a['failures']
assert 'PASS 3323613868 positive nodes' in get('certify.log') and get('gates.log').startswith('PASS')
assert not get('miss5.tsv') and r['games']==1886334 and r['bases']==608029
assert 'combined 943167' in get('log')
assert 'post 5 layer 1032 castles 514714904 514713788 residual 61508' in get('log')
orig=(S/'castles_castles.log').read_text()
assert 'post 5 layer 1032 castles 514714904 514713788 residual 61508' in orig
assert 'ledger 5 counts 1680807 1680423 events 943167' in orig
for i,(v,h,j) in enumerate([(513762516,952388,514684212),(513761416,952372,514682972)]):
 assert f'forward {i} V4 {v} H {h} joined {j}' in get('log')
 assert v+h==j+a['details']['coreV'][i]+a['details']['coreH'][i]
for tag,counts in [('V4',[1557713536,1557709040,3115422576]),('patch',[2336336,2336304,4672640])]:
 assert get('log').count('5\t'+tag+'\t'+'\t'.join(map(str,counts))+'\t0\n')==2
n=943167
for suffix in ['','2','3','4','5']:
 k=sum(1 for line in (O/('joins'+suffix+'.tsv')).open('rb'))
 m=sum(1 for line in (O/('miss'+suffix+'.tsv')).open('rb'))
 assert n==k+m;n=m
assert n==0
p={'Kk':dict(states=3123456446,core=[514714904,514713788],binary=[440913,440746],continuations=[0,0],paired={'k':515155817,'K':515154534},legal=1030310351,survivors=0,open=0),
   'Qq':dict(states=698438642,core=[0,0],exterior=[10,10],paired={'q':10,'Q':10},legal=20,survivors=0,open=0),
   'events_checked_by_full_games':943187,'full_event_games':1886374,'event_plies':111711699,'kk_seed_games':64,'failures':0,'gates':['pass']*4}
assert sum(len(line.split()) for *_,w,b in rows('qgames') for line in [w,b])+r['plies']==p['event_plies']
(O/'closure.json').write_text(json.dumps(p,indent=2)+'\n')
def table(title,header,data):
 return '\n'.join(['### '+title,'','| '+ ' | '.join(header)+' |','| '+' | '.join(['---']+['---:']*(len(header)-1))+' |']+['| '+' | '.join([str(g)]+[f'{x:,}' for x in nums])+' |' for g,nums in data])
tables=[]
for q in [False,True]:
 data=[(g.removeprefix('Qq.'),v) for g,v in a['details'].items() if (g.startswith('Qq.')==q) and not g.startswith('core')]
 tables.append(table('Qq exterior' if q else 'Kk binary and continuation',['Group','WTM','BTM']+(['e1c1','e8c8'] if q else ['e1g1','e8g8']),data))
examples=[]
for tag,(src,m,dst,w,b) in zip(['Kk table','Kk residual','Kk exterior','Qq exterior'],rows('examples')):
 examples.append(f'### {tag}\n\n```text\n{src}\n{m}\n{dst}\nW  {w}\nB  {b}\n```')
text=Path('report.md.in').read_text().replace('@DATA@','\n\n'.join(tables)).replace('@EXAMPLES@','\n\n'.join(examples))
Path('../../../reports/closure/c05_kk_qq_castle_exits.md').write_text(text)
files=[A/f for f in ['leaks.bin.gz','close_open_leaks.tsv','final_total.tsv','classes.tsv','summary.tsv']]+[B/f for f in ['exterior.txt','core_groups.txt','audit.json','census.txt']]+[S/f for f in ['castles_castles.log','castle_open.tsv','castles.tsv']]
files+=sorted(f for f in Path('.').iterdir() if f.suffix in ('.hpp','.cpp','.py','.sh','.in'))
files+=sorted(f for f in O.iterdir() if f.is_file() and f.name!='manifest.sha256')
files.append(Path('../../../reports/closure/c05_kk_qq_castle_exits.md'))
with (O/'manifest.sha256').open('w') as out:
 for f in files:
  with f.open('rb') as h:print(hashlib.file_digest(h,'sha256').hexdigest(),f,sep='  ',file=out)
print(json.dumps(p))
