#!/bin/zsh
# Renders one piece of every style (or of the given ones) into .local/out/<set>/.
cd "${0:a:h}/../.."
set_=$1; shift
sec=${SEC:-90}; seed=${SEED:-1}
mkdir -p .local/out/$set_
ids=("$@"); (( $#ids )) || ids=($(.local/build/mgen --list 1 | cut -f1))
printf '%s\n' $ids | xargs -P 6 -I{} sh -c ".local/build/mgen --styles {} --sec $sec --seed $seed --out .local/out/$set_/{}.wav --events .local/out/$set_/{}.tsv --v 1 > /dev/null 2> .local/out/$set_/{}.log"
