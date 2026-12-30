#!/bin/zsh
# line.sh PID — takes every finished recording through the whole line: voice out, words, bars, blocks. Ends when the recorder (PID) has ended and nothing is left.
cd "$(dirname "$0")/../../.local/vox"
while true; do
  alive=0; kill -0 $1 2>/dev/null && alive=1
  new=(); for f in takes/*.flac(N); do n=${f:t:r}; [[ -f stems/$n.words.json ]] || new+=($n); done
  if (( ${#new} )); then
    nice ../124/venv/bin/python split.py $new && nice venv/bin/python words.py $new && ../124/venv/bin/python fit.py $new > /dev/null && ../124/venv/bin/python place.py $new
  elif (( ! alive )); then break
  else sleep 5; fi
done
echo "line done"
