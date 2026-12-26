set -eu
py=../../../.venv/bin/python
pids=""
for w in 0 1 2 3 4 5; do
    "$py" audit_physical.py "$w" 6 >physical/worker"$w".log 2>&1 &
    pids="$pids $!"
done
for pid in $pids; do wait "$pid"; done
"$py" audit_physical.py >physical/check.log 2>&1
cat physical/check.log
