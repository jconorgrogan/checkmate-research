#!/bin/bash
set -eu
cd "$(dirname "$0")"
export LC_ALL=C
mkdir -p repeat/out
test -d repeat/input || ln -s ../input repeat/input
bash build.sh core.cpp -o repeat/core_check
(cd repeat && ./core_check >out/core.log)
cmp out/core.tsv repeat/out/core.tsv
for name in rest seeds; do
    sort "out/$name.tsv" >"repeat/$name.original"
    sort "repeat/out/$name.tsv" >"repeat/$name.repeat"
    cmp "repeat/$name.original" "repeat/$name.repeat"
done
tail -1 repeat/out/core.log
echo "Repeated census, sorted residuals and seed paths agree"
