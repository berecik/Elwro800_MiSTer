#!/bin/sh
# kompiluj.sh: kompilacja kopii projektu w dockerze (Quartus 17.0.2) -> wydania/Elwro800_RRRRMMDD.rbf (inna data: kompiluj.sh RRRRMMDD; wydanego pliku nie nadpisujemy)
P="$(cd "$(dirname "$0")/.." && pwd)"; B="$HOME/.cache/elwro-build"; mkdir -p "$P/wydania" "$B"
# jedna kompilacja naraz: dwie w tym samym katalogu psują sobie nawzajem plik .qsf
N=elwro-kompilacja; [ -n "$(docker ps -q -f name=^$N\$)" ] && { echo "Kompilacja już trwa (docker stop $N, aby przerwać)"; exit 2; }
trap 'docker stop -t 3 $N >/dev/null 2>&1' INT TERM
rsync -a --delete --exclude db --exclude incremental_db --exclude output_files --exclude build_id.v "$P/sys" "$P/rtl" "$P"/Elwro800.* "$P/files.qip" "$B/" || exit 1
docker run --rm --name $N -u $(id -u):$(id -g) -e HOME=/tmp -v "$B":/w -w /w theypsilon/quartus-lite-c5:17.0.2 quartus_sh --flow compile Elwro800 > "$P/wydania/kompilacja.log" 2>&1; W=$?
[ $W = 0 ] && cp "$B/output_files/Elwro800.rbf" "$P/wydania/Elwro800_${1:-$(date +%Y%m%d)}.rbf" && ls -la "$P"/wydania/*.rbf
grep -a -E "^Error|Timing requirements not met|Info: Elapsed time" "$P/wydania/kompilacja.log" | tail -12; cat "$B"/output_files/*.fit.summary 2>/dev/null | grep -E "Logic utilization|block memory bits"
exit $W
