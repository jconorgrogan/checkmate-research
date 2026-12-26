#!/bin/bash
# Run from this directory. Replaces generated ledgers here.
set -euo pipefail
source env.sh
for x in a4 scan bridge gate; do build "$x"; done
for i in 0 1 9; do awk -v i="$i" '{print "A4_"i"_"NR"\t"$0}' "$B/turn4/sweep$i.vampires"; done | ./a4 >a4.tsv
./scan 4 oo <"$S/out/castle_open.tsv" >s24.tsv 2>s24.log
./bridge 5000 <"$S/out/castle_open.tsv" >bridge.tsv 2>bridge.log
"$py" main.py
"$py" seals.py
"$py" traps.py
./scan 4 <roots.tsv >post.tsv 2>post.log
grep -E 'G19|MechE' roots.tsv | ./scan 5 >deep.tsv 2>deep.log
printf 'Four\tNrbqkbrN/pppppppp/8/8/8/8/PPPPPPPP/nRBQKBRn w - -\n' | ./scan 5 >four.tsv 2>four.log
./scan 5 <walls.root >walls.tsv 2>walls.log
"$py" extra.py
"$py" bonus.py
"$py" walls.py
"$py" verify.py S2pairs.tsv A4pairs.tsv >main.log
"$py" verify.py sealpairs.tsv >seal.log
"$py" verify.py traps.tsv extra.tsv corners.tsv >extra.log
"$py" verify.py harsh.tsv bonus.tsv >bonus.log
"$py" verify.py wallpairs.tsv >wall.log
cat extra.tsv corners.tsv traps.tsv sealpairs.tsv S2pairs.tsv A4pairs.tsv | ./gate 2>gate.log
"$py" inverse.py frontier.tsv >inverse.log
mkdir -p bonus wall
(cd bonus && cat ../harsh.tsv ../bonus.tsv | ../gate 2>gate.log && "$py" ../inverse.py frontier.tsv >inverse.log)
(cd wall && ../gate <../wallpairs.tsv 2>gate.log && "$py" ../inverse.py frontier.tsv >inverse.log)
"$py" census.py > census.log
LC_ALL=C shasum -a 256 extra.tsv corners.tsv traps.tsv sealpairs.tsv S2pairs.tsv A4pairs.tsv harsh.tsv bonus.tsv wallpairs.tsv frontier.tsv bonus/frontier.tsv wall/frontier.tsv >SHA256SUMS
