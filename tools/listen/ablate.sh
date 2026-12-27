#!/bin/zsh
# ablate.sh style...: how much each part helps or hurts the recognition of the style (sum of the wanted classes).
cd "${0:a:h}/../.."; mkdir -p .local/out/abl; setopt null_glob; rm -f .local/out/abl/*.wav
all=(0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16)
for s in $@; do for g in all: drums:0,1,2,3,4 perc:4 bass:5 comp:6 comp2:7 pad:8 arp:9 lead:10,11 stab:12; do
  m=(${(s:,:)${g#*:}}); keep=(${all:|m}); echo "$s no-${g%%:*} ${(j:,:)keep}"; done; done | xargs -P 7 -L1 sh -c '.local/build/mgen --styles $0 --sec 50 --seed '${SEED:-1}' --solo $2 --out .local/out/abl/$0_$1.wav > /dev/null 2>&1'
.local/ear/bin/python - $@ <<'PY'
import sys, glob; sys.path.insert(0, 'tools/listen'); import style as S, numpy as np
for s in sys.argv[1:]:
    ok = S.OK[s].split('|'); w = np.array([c.split('---')[1] in ok for c in S.CLASSES]); r = {}
    for f in glob.glob(f'.local/out/abl/{s}_no-*.wav'): a = S.listen(f); r[f.split('no-')[1][:-4]] = (a[w].sum(), ', '.join(S.CLASSES[i].split('---')[1] for i in np.argsort(-a)[:3]))
    b = r['all'][0]; print(f"{s:11s} {b:.2f} | " + ' | '.join(f"{k} {v[0]-b:+.2f} ({v[1]})" for k, v in sorted(r.items(), key=lambda x: -x[1][0]) if k != 'all' and abs(v[0]-b) > .012))
PY
