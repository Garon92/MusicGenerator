#!/bin/zsh
# judge.sh <set> [styles...]: renders every style with a few seeds and prints what the genre recogniser hears on average.
cd "${0:a:h}/../.."
set_=$1; shift; setopt null_glob; mkdir -p .local/out/$set_; rm -f .local/out/$set_/*
ids=("$@"); (( $#ids )) || ids=($(.local/build/mgen --list 1 | cut -f1))
for s in ${=SEEDS:-1 2 3}; do for i in $ids; do echo "$i $s"; done; done | xargs -P 7 -L1 sh -c '.local/build/mgen --styles $0 --sec '${SEC:-60}' --seed $1 '${EXTRA:-}' --out .local/out/'$set_'/$0_$1.wav --events .local/out/'$set_'/$0_$1.tsv --v 1 >/dev/null 2>.local/out/'$set_'/$0_$1.log'
.local/ear/bin/python tools/listen/style.py ".local/out/$set_/*.wav"
