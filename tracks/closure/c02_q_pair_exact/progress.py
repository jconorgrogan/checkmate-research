"""Summarize complete frame records only. Never infer closure from progress."""
import csv
import sys
from pathlib import Path

with (Path(sys.argv[1]) / 'profile.tsv').open() as f:
    records = [r for r in csv.DictReader(f, delimiter='\t') if r.get('fen')]
assert len(records)==len({r['i'] for r in records})
for name, rows in [('all completed', records), ('IDs 0-11',[r for r in records if int(r['i'])<12])]:
    print(name, len(rows), 'frames')
    for k in ['states','Q','q','gaps','total','capt','solve','fill','floods','calls','expanded']:
        print(k, round(sum(float(r[k]) for r in rows),3),end='   ')
    print()
