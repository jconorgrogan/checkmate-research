"""Local audit. Run from this Lake package after lake build."""
from pathlib import Path
from subprocess import run
from tempfile import NamedTemporaryFile
import re

base = Path('Checkmate')
own = [Path('Checkmate.lean')] + [base / (s + '.lean') for s in
    'V9Strippers Trajectory Reach Branches Cage CageDefense BoardOnlyMasterReduction AxiomCheckC13'.split()]
sources = own + sorted(set(base.rglob('*.lean')) - set(own))
origin = Path('../../../lean-checkmate')
for path in sources[len(own):] + [Path('lean-toolchain'), Path('lakefile.toml')]:
    run(['cmp', str(path), str(origin / path)], check=True)
print(len(sources)-len(own), 'mirrored modules and 2 package files identical')
def uncomment(s):
    # Handle nested Lean block comments and preserve newlines.
    depth = 0
    for line in s.splitlines():
        code = ''
        i = 0
        while i < len(line):
            if not depth and line.startswith('--',i): break
            if line.startswith('/-',i):
                depth += 1
                i += 2
            elif depth and line.startswith('-/',i):
                depth -= 1
                i += 2
            else:
                if not depth: code += line[i]
                i += 1
        yield code
    assert not depth
def absent(pattern, data):
    p = run(['grep','-nE',pattern],input=data,text=True,capture_output=True)
    if p.returncode != 1: raise RuntimeError(p.stdout+p.stderr)
bad = r'(^|[^[:alnum:]_])(sorry|admit|native_decide|axiom)([^[:alnum:]_]|$)'
absent(bad+r'|Classical[.]choice', '\n'.join(p.read_text() for p in own))
absent(bad, '\n'.join(line for p in sources for line in uncomment(p.read_text())))
print('Forbidden token scan passed on new files and all uncommented Lean sources')
src = own[-1].read_text()
names = re.findall(r'^#print axioms (\S+)',src,re.M)
assert len(names)==len(set(names))
for p in own:
    for n in re.findall(r'^theorem (\S+)',p.read_text(),re.M):
        assert 'Checkmate.Chess.C13.'+n in names, n
def lean(path):
    result = run(['lake','env','lean',str(path)],capture_output=True,text=True)
    if result.returncode: raise RuntimeError(result.stdout+result.stderr)
    assert not result.stderr, result.stderr
    absent(r'warning:|error:|Classical[.]choice|sorryAx|Lean[.]ofReduceBool',result.stdout)
    return result.stdout
output = lean(own[-1])
assert re.findall(r"^'([^']+)'",output,re.M)==names
for line in output.splitlines():
    if 'depends on axioms' in line:
        assert set(line.split('[')[1].rstrip(']').split(', ')) <= {'propext','Quot.sound'}, line
Path('axioms.txt').write_text(output)
with NamedTemporaryFile(mode='w',dir='.',suffix='.lean',prefix='Types',delete=True) as f:
    f.write('import Checkmate.BoardOnlyMasterReduction\nset_option format.width 110\n')
    f.writelines('#check @'+n+'\n' for n in names)
    f.flush()
    sig = lean(Path(f.name).name)
    assert all(n in sig for n in names)
    Path('signatures.txt').write_text(sig)
print(len(names),'audited declarations with types and axiom output')
