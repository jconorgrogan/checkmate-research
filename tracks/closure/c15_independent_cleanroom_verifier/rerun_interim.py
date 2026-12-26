"""Reproduce C15 interim checks with the workspace venv. Fail on any exception."""
from audit_common import *
import argparse
from datetime import datetime, timezone

checks=['mixed_sources','mixed_closure','mixed_castles','mixed_raw','post_roots',
        'queenside','handoff','branch_a','branch_games','turn2_seeds','turn2_boundary',
        'turn2_dp','turn2_kk','turn2_mates','turn2_clocks','c13_probe','tests']

def record():
    paths=set()
    for j in (1,2,4,5,6,7,8,9,10,11,12,13,14):
        paths.update((ROOT/'reports/closure').glob(f'c{j:02}_*.md'))
    for j,names in {
        1:'SHA256SUMS mixed.bin summary.tsv open.tsv branches.tsv castle_sources.tsv raw-edits.tsv',
        6:'SHA256SUMS baseline.bin delta.bin delta.final.tsv ingest.final.log core.tsv dense.final.tsv ext.final.tsv totals.tsv raw_totals.tsv',
        7:'frames_full.tsv seeds_full.tsv returns_full.tsv open_full.tsv open_full_witnesses.tsv verified_full.json stats_full.json',
        8:'frames.tsv seeds.tsv returns.tsv',9:'frames.tsv seeds.tsv returns.tsv',
        10:'frames.tsv seeds.tsv returns.tsv raw.tsv boundary_frames.tsv'}.items():
        paths.update(out(j)/name for name in names.split())
    for j,names in {
        7:'unified/reconciled.json physical/frames_shard1.tsv physical/seeds_shard1.tsv audit/c11_join.json',
        11:'turn2/result.json turn2/closed_frames.tsv turn2/verified_ledger.json turn2/games.tsv turn2/crossings.tsv turn2/ownership.tsv turn2/census/physical.tsv turn2/census/seeds.tsv proofs_full.tsv',
        13:'Checkmate/BoardOnlyMasterReduction.lean'}.items():
        paths.update(folder(j)/name for name in names.split())
    for sub in ('pod_b_results','release/results'):
        paths.update(folder(2)/sub/name for name in 'counts.tsv profile.tsv games.tsv exterior.tsv boundary.tsv plus.tsv castles.tsv open.tsv'.split())
    paths.add(MASTER)
    paths.update(HERE/(name+'.py') for name in checks[:-1]+['audit_common','verify_closure_master','test_verify_closure_master','rerun_interim'])
    paths.update([HERE/'post_root_games.tsv',HERE/'turn3_tests.log',HERE/'turn3_lean.log'])
    paths.update(HERE/(name+'.log') for name in checks[:-2])
    meta={}
    for f in sorted(paths):
        st=f.stat()
        h=digest(f)
        require(st.st_mtime_ns==f.stat().st_mtime_ns,f)
        meta[str(f.relative_to(ROOT))]=dict(bytes=st.st_size,sha256=h,mtime_utc=datetime.fromtimestamp(st.st_mtime,timezone.utc).isoformat())
    (HERE/'turn3_snapshot.json').write_text(json.dumps(meta,indent=2)+'\n')
    print('Indexed',len(meta),'files')

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('steps',nargs='*',help='Check names or snapshot. No arguments runs all checks and refreshes the snapshot.')
    steps=parser.parse_args().steps or checks+['snapshot']
    for name in steps:
        if name=='snapshot':
            record()
            continue
        require(name in checks,name)
        path=HERE/({'tests':'turn3_tests','c13_probe':'turn3_lean'}.get(name,name)+'.log')
        args=['-m','unittest','-v','test_verify_closure_master'] if name=='tests' else [name+'.py']
        print('Running',name,flush=True)
        with path.open('w') as f:
            subprocess.run([sys.executable,'-B','-u',*args],cwd=HERE,stdout=f,stderr=subprocess.STDOUT,check=True)
if __name__=='__main__':main()
