#!/bin/bash

make erwtima_1.5_

LOOPS=10000

echo "--- Running Exercise 1.5 (Barriers) ---"
echo "Loops per thread: $LOOPS"
echo "---------------------------------------"

# Δοκιμάζουμε για 2, 4 και 8 νήματα
for t in 2 4 8; do
    for i in {1..4}; do
        echo ">>> Threads: $t <<<"
        
        # Mode 1: Pthread Barrier
        echo -n "Pthread: "
        ./erwtima_1.5_ $t $LOOPS 1
        
        # Mode 2: Cond Var
        echo -n "CondVar: "
        ./erwtima_1.5_ $t $LOOPS 2
        
        # Mode 3: Sense Reversal (Busy Wait)
        echo -n "Sense:   "
        ./erwtima_1.5_ $t $LOOPS 3
        
        echo "---------------------------------------"
    done
done
# for t in 2 4 8; do
#     echo "Threads: $t"
#     echo -n "Pthread: "
#     ./erwtima_1.5_ $t 1
#     echo -n "CondVar: "
#     ./erwtima_1.5_ $t 2
#     echo -n "Sense:   "
#     ./erwtima_1.5_ $t 3
#     echo "----------------"
# done