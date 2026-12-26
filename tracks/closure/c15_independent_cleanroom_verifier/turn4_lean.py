"""Build the integrated project in a fresh C15 directory with local Lake."""
from audit_common import *
from c13_probe import TRACK, REPORT, THEOREM
files=[Path(f) for f in ('lean-toolchain','lake-manifest.json','lakefile.toml','Checkmate.lean')]
files.extend(sorted(s.relative_to(LEAN) for s in (LEAN/'Checkmate').rglob('*.lean')))
def hashes():
    return {str(f):digest(LEAN/f) for f in files}
before=hashes()
require(read(LEAN/'lake-manifest.json')['packages']==[], 'unexpected dependencies')
require((LEAN/'lean-toolchain').read_text().strip()=='leanprover/lean4:v4.37.1','version')
for name in ('V9Strippers','Trajectory','Reach','Branches','Cage','CageDefense','BoardOnlyMasterReduction','AxiomCheckC13'):
    f=Path('Checkmate')/(name+'.lean')
    require(before[str(f)]==digest(TRACK/f),name)
    print(name,before[str(f)])
query=Path('Checkmate/AxiomCheck.lean')
targets=re.findall(r'^#print axioms\s+(\S+)\s*$',(LEAN/query).read_text(),re.M)
print('requests',len(targets),len(set(targets)),before[str(query)])
require(len(targets)==len(set(targets))==1302,'request inventory')
c13=[t for t in targets if t.startswith('Checkmate.Chess.C13.')]
require(len(c13)==70 and THEOREM in c13,'C13 inventory')
binpath=Path.home()/'.elan/toolchains/leanprover--lean4---v4.37.1/bin'
with tempfile.TemporaryDirectory(dir=HERE) as tmp:
    base=Path(tmp)
    for rel in files:
        (base/rel).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(LEAN/rel,base/rel)
        require(digest(base/rel)==before[str(rel)],rel)
    def run(dst,*args):
        with (HERE/dst).open('w') as log:
            subprocess.run([str(binpath/'lake'),*args],cwd=base,env={'HOME':tmp,'TMPDIR':tmp,'PATH':str(binpath)+':/usr/bin:/bin','LEAN_NUM_THREADS':'2','LAKE_NO_CACHE':'1'},stdout=log,stderr=subprocess.STDOUT,check=True,timeout=1200)
        return (HERE/dst).read_text()
    build=run('turn4_lake_build.log','build')
    print(build[-250:])
    require(not re.search(r"uses ['`]?sorry|sorryAx|ofReduceBool|trustCompiler",build), 'build warnings')
    raw=run('turn4_axioms.log','env','lean',str(query))
    outputs=re.split(r"\n(?=')",raw.strip())
    require(len(outputs)==len(targets),len(outputs))
    ledger={}
    for name,line in zip(targets,outputs,strict=True):
        deps=axioms(name,line)
        if name in c13:
            require(set(deps)<={'propext','Quot.sound'},line)
        ledger[name]=deps
    extra=run('turn4_c13_axioms.log','env','lean','Checkmate/AxiomCheckC13.lean')
    outputs=re.split(r"\n(?=')",extra.strip())
    requests=re.findall(r'^#print axioms\s+(\S+)\s*$',(LEAN/'Checkmate/AxiomCheckC13.lean').read_text(),re.M)
    require(len(requests)==70 and set(requests)==set(c13),'standalone C13 set')
    for name,line in zip(requests,outputs,strict=True):
        require(axioms(name,line)==ledger[name],name)
    print('both C13 queries agree')
    print('all',len(ledger),Counter(a for v in ledger.values() for a in v))
    print('C13',len(c13),Counter(a for k in c13 for a in ledger[k]),THEOREM,ledger[THEOREM])
    expected=REPORT.read_text().split('## Verbatim Lean type signatures')[1].split('```text\n')[1].split('```')[0].strip()
    names=re.findall(r"^@?(Checkmate[\w.']+) :",expected,re.M)
    require(len(names)==70 and set(names)==set(c13),'signature coverage')
    (base/'Types.lean').write_text('import Checkmate\nset_option format.width 110\n'+''.join('#check @'+n+'\n' for n in names))
    output=run('turn4_types.log','env','lean','Types.lean')
    require(output.strip()==expected,'signature drift')
require(before==hashes(),'source changed during build')
(HERE/'turn4_lean.json').write_text(json.dumps({'inputs':before,'axioms':ledger},indent=2)+'\n')
print('verified',len(ledger),len(c13),'types',len(names))
