#!/bin/bash
#!/bin/bash

make erwtima_1.4_

# Σταθερές παράμετροι
ACCOUNTS=1000     # (i) Αριθμός λογαριασμών
TRANS=100000      # (ii) Συναλλαγές ανά νήμα

echo "=== EXPERIMENT 1: Coarse (1) vs Fine (2) ==="
# Read=50%, Threads=1,2,4,8
for t in 1 2 4 8; do
    for i in {1..4}; do
        echo "Threads: $t, Run $i"
        # Usage: <accounts> <trans> <read_%> <mode> <threads>
        echo -n "Coarse: "
        ./erwtima_1.4_ $ACCOUNTS $TRANS 50 1 $t
        
        echo -n "Fine:   "
        ./erwtima_1.4_ $ACCOUNTS $TRANS 50 2 $t
        echo "----------------"
    done
done

echo ""
echo "=== EXPERIMENT 2: Fine (2) vs RWLock (3) (Heavy Read) ==="
# Read=95%, Threads=4. (Το heavy delay ενεργοποιείται αυτόματα στο C όταν read% >= 80)
t=4
echo "Threads: $t, Read: 95%"
for i in {1..4}; do
    echo "Run $i"

echo -n "Fine Mutex: "
./erwtima_1.4_ $ACCOUNTS 5000 95 2 $t

echo -n "RWLock:     "
./erwtima_1.4_ $ACCOUNTS 5000 95 3 $t
    echo "----------------"
done