#!/bin/bash
make erwtima_1.1_
N=50000
echo "--- Running 1.1 (N=$N) ---"
for t in 1 2 4 8; do
    echo "Threads: $t"
    for i in {1..4}; do
        ./erwtima_1.1_ $N $t
    done
    echo "----------------"
done