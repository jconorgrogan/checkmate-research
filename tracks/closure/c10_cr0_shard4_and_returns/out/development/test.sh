set -eu
bash build_local.sh
out/solve --mode regress
out/solve --mode returns --threads 8
out/solve --mode boundary --threads 8
for range in '0 99' '12657 12756'; do
 set -- $range
 out/solve --threads 6 --frame-lo "$1" --frame-hi "$2" --open-out "out/open_$1.tsv"
 mkdir -p "out/smoke_$1"
 cp out/{status.json,frames.tsv,seeds.tsv,examples.tsv} "out/smoke_$1/"
done
out/solve --threads 6 --frame-lo 12657 --frame-hi 16874
