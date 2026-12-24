#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")"
lab=$PWD
repo=$(dirname -- "$lab")
tracer=${STRACE:-strace}
mkdir -p build/traces
out=$lab/build/traces

printf '%s\n' 'error: missing file' 'ok' 'error: bad input' > "$out/input.txt"
"$tracer" -o "$out/grep.log" grep -n error "$out/input.txt"
"$tracer" -c -o "$out/grep-summary.txt" grep -n error "$out/input.txt" > "$out/grep-output.txt"

for n in 2 4; do
    (
        cd "$repo/lab$n/build"
        printf '%s\n' "$out/lab$n-first.txt" "$out/lab$n-second.txt" hi abcdefghijklmnop '' |
            "$tracer" -f -o "$out/lab$n.log" ./parent/parent
    )
done

"$tracer" -f -o "$out/lab3.log" "$repo/lab3/lab3" -t 2 -n 10000 -q

(
    cd "$repo/lab5/build/linux"
    printf '%s\n' '2 3 4' 0 '2 3 4' |
        "$tracer" -f -o "$out/lab5.log" ./prog2
)

printf '%s\n' 'create 10 -1' 'create 20 10' 'exec 20 Key 5' 'exec 20 Key' 'ping 20' 'remove 20' |
    "$tracer" -f -o "$out/lab678.log" "$repo/lab6_7_8/build/linux/controller"
