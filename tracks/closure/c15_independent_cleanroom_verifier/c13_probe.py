"""Audit standalone C13 statements as inputs to Lean. No producer scripts or caches."""
from verify_closure_master import HERE,ROOT,LEAN,MASTER,Path,re,require,digest,axioms,subprocess,tempfile

TRACK=ROOT/'tracks/closure/c13_lean_board_only_master'
REPORT=ROOT/'reports/closure/c13_lean_board_only_master.md'
NEW=set('V9Strippers Trajectory Reach Branches Cage CageDefense BoardOnlyMasterReduction'.split())
TOP='Checkmate.BoardOnlyMasterReduction'
THEOREM='Checkmate.Chess.C13.board_only_master'


def audit():
    report=REPORT.read_text()
    expected=report.split('## Verbatim Lean type signatures')[1].split('```text\n')[1].split('```')[0].strip()
    names=re.findall(r"^@?(Checkmate[\w.']+) :",expected,re.M)
    axnames=re.findall(r"^'(Checkmate[\w.']+)' (?:depends on axioms|does not depend)",report,re.M)
    require(THEOREM in names and THEOREM in axnames and len(set(axnames))==len(axnames)==70,'incomplete declaration list')
    print('signature/axiom requests',len(names),len(axnames),digest(REPORT))
    print('requested path present',MASTER.exists())
    binary=Path.home()/'.elan/toolchains/leanprover--lean4---v4.37.1/bin'
    with tempfile.TemporaryDirectory(dir=HERE) as directory:
        base=Path(directory)
        env={'PATH':str(binary)+':/usr/bin:/bin','HOME':directory,'TMPDIR':directory,
             'LEAN_NUM_THREADS':'2','LAKE_NO_CACHE':'1'}
        (base/'lakefile.toml').write_text('name = "c15"\n[[lean_lib]]\nname = "Checkmate"\n')
        def run(*args):
            p=subprocess.run([str(binary/'lake'),'env','lean',*args],env=env,cwd=base,
                             stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=300)
            require(p.returncode==0 and not re.search(r'\bsorry\b|sorryAx|ofReduceBool|trustCompiler',p.stdout),
                    p.stdout[-2000:])
            return p.stdout.strip()
        print(run('--version'))
        inputs={}
        def compile_module(name):
            rel=Path(*name.split('.')).with_suffix('.lean')
            root=TRACK if rel.stem in NEW and not MASTER.exists() else LEAN
            src=root/rel
            if src in inputs:
                return
            require(name.startswith('Checkmate.') and src.is_file(),name)
            if root==LEAN and (TRACK/rel).is_file():
                require(digest(src)==digest(TRACK/rel),str(rel))
            inputs[src]=digest(src)
            for dep in re.findall(r'^import\s+([\w.]+)',src.read_text(),re.M):
                compile_module(dep)
            out=base/'.lake/build/lib/lean'/rel.with_suffix('.olean')
            out.parent.mkdir(parents=True,exist_ok=True)
            msg=run('-R',str(root),'-o',str(out),str(src))
            print(name,inputs[src],msg[:200])
        compile_module(TOP)
        print('rebuilt',len(inputs))
        def probe(cmd,decls):
            path=base/'Query.lean'
            path.write_text('import '+TOP+'\nset_option format.width 110\n'+
                            ''.join(cmd+n+'\n' for n in decls))
            return run(str(path))
        raw=probe('#print axioms ',axnames)
        lines=re.split(r"\n(?='Checkmate)",raw)
        require(len(lines)==len(axnames),raw[:300])
        for name,line in zip(axnames,lines):
            allowed=axioms(name,line)
            require(set(allowed)<={'propext','Quot.sound'} and ' '.join(line.split()) in ' '.join(report.split()),line)
            if name==THEOREM:
                print(line)
        print('ax declarations checked',len(lines))
        actual=probe('#check @',names)
        if actual!=expected:
            import difflib
            print('\n'.join(list(difflib.unified_diff(expected.splitlines(),actual.splitlines()))[:20]))
            raise ValueError('signature mismatch')
        print('verbatim signature block matched',len(names))
        require(all(digest(p)==h for p,h in inputs.items()) and REPORT.read_text()==report,'changed during audit')


if __name__=='__main__':
    audit()
