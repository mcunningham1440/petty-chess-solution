set -euo pipefail
ulimit -c 0
if test "${1-}" = build;then
 python3 -B phase4/wave/parallel.py
 g++ -std=c++20 -O3 -fopenmp -march=native -Isrc -Iphase2 -Iassistant3/run2 -Iassistant1 wave/parallel.cpp wave/parallel6.cpp -lzstd -lz -o wave/parallel
 exit
fi
export OMP_NUM_THREADS=${W:-44}
in=$1;tape=$2;ref=$3;out=$4
n=$(awk '$1=="PASS"&&$2=="roots"{print $5}' "$ref")
test "$n" -ge 1
# 70% target. Stop with error rather than overwriting any live entry.
/usr/bin/time -v ./wave/parallel "$in" data/zero "$((n/89+4096))" <"$tape" >"$out"
tail -1 "$out"
diff <(tail -1 "$ref"|sed 's/ CPU.*//') <(tail -1 "$out"|sed 's/ CPU.*//')
touch "$out.pass"
