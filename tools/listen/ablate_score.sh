#!/bin/zsh
# ablate_score.sh <mgen arguments>: how the scores of a mixture change when one part is left out.
cd "${0:a:h}/../.."; O=.local/out/abs; mkdir -p $O; setopt null_glob; rm -f $O/*
all=(0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16)
for g in all: kick:0 snare:1 hats:2,3 perc:4 bass:5 comp:6 comp2:7 pad:8 arp:9 lead:10,11 stab:12 fx:13,14,15; do
  m=(${(s:,:)${g#*:}}); keep=(${all:|m}); echo "no-${g%%:*} --solo ${(j:,:)keep} $@"; done | xargs -P 6 -L1 sh -c 'n=$0; .local/build/mgen "$@" --sec 60 --out '$O'/$n.wav >/dev/null 2>&1'
.local/ear/bin/python tools/listen/ear.py "$O/*.wav" 2>/dev/null | sed 's/místo.*0.00  //; s/slyším.*//'
