#!/bin/bash
RUNS=10
EXE=./cmake-build-debug/Lab5
ARGS="./cmake-build-debug/in_big.in ./cmake-build-debug/in_big.in"

total=0
for i in $(seq 1 $RUNS); do
    ms=$($EXE $ARGS | tail -n 1)
    if ! [[ "$ms" =~ ^[0-9.]+$ ]]; then
        echo "run $i failed: program did not print a time (got '$ms')" >&2
        exit 1
    fi
    echo "run $i: $ms ms"
    total=$(awk "BEGIN {print $total + $ms}")
done

echo "average over $RUNS runs: $(awk "BEGIN {print $total / $RUNS}") ms"