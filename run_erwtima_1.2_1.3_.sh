#!/bin/bash
make erwtima_1.2_
make erwtima_1.3_

echo "=== Exercise 1.2 (Counter) ==="
# Τρέχουμε με 4 νήματα και 10 εκ. επαναλήψεις
./erwtima_1.2_ 4 10000000

echo ""
echo "=== Exercise 1.3 (False Sharing) ==="
# Τρέχουμε 4 φορές για N=50.000.000 (όπως είχαμε πριν)
# Τώρα περνάμε το μέγεθος ως όρισμα!
N=50000000
for i in {1..4}; do
    echo "Run $i:"
    ./erwtima_1.3_ $N
done