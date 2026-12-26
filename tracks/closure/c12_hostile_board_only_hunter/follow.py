from inverse import *
import time
def audit_live():
 i=total=0
 with open('frontier.tsv') as f:
  while True:
   pos=f.tell()
   line=f.readline()
   if not line.endswith('\n'):
    if 'rows=' in Path('gate.log').read_text():break
    f.seek(pos);time.sleep(2);continue
   tag,fen,n,us=line.rstrip().split('\t')
   a=list(incoming(Board(fen)))
   assert sum(z for u,z in a)==int(n) and set(us.split())==set(u for u,z in a),(tag,fen,n,us,a)
   i+=1;total+=int(n)
   if i%5000==0:print(i,total,flush=True)
 print('done',i,total)
audit_live()
