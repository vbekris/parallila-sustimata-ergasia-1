#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

// Global Variables
typedef struct {
    double balance;
    pthread_mutex_t lock;   
    pthread_rwlock_t rwlock;
} Account;

Account *accounts; // Δυναμικός πίνακας
int num_accounts;  // (i)
int num_trans;     // (ii)
int read_perc;     // (iii)
int mode;          // (iv)
int num_threads;   // (v)

pthread_mutex_t global_lock;

// Βοηθητική για καθυστέρηση (για να φανεί η αξία των RWLocks)
void waste_time() {
    // Κάνουμε καθυστέρηση μόνο αν έχουμε υψηλό ποσοστό ανάγνωσης
    if (read_perc >= 80) { 
        for(volatile int i=0; i<2000; i++); 
    }
}

// --- MODE 1: COARSE GRAINED ---
void* run_coarse(void* arg) {
    unsigned int seed = time(NULL) ^ pthread_self();
    for (int i = 0; i < num_trans; i++) {
        int r = rand_r(&seed) % 100;
        int acc1 = rand_r(&seed) % num_accounts;
        int acc2 = rand_r(&seed) % num_accounts;
        while (acc1 == acc2) acc2 = rand_r(&seed) % num_accounts;

        pthread_mutex_lock(&global_lock);
        
        if (r < read_perc) { // Read
            double b = accounts[acc1].balance;
            waste_time();
        } else { // Write
            if (accounts[acc1].balance >= 10) {
                accounts[acc1].balance -= 10;
                accounts[acc2].balance += 10;
            }
        }
        
        pthread_mutex_unlock(&global_lock);
    }
    return NULL;
}

// --- MODE 2: FINE GRAINED ---
void* run_fine(void* arg) {
    unsigned int seed = time(NULL) ^ pthread_self();
    for (int i = 0; i < num_trans; i++) {
        int r = rand_r(&seed) % 100;
        int acc1 = rand_r(&seed) % num_accounts;
        int acc2 = rand_r(&seed) % num_accounts;
        while (acc1 == acc2) acc2 = rand_r(&seed) % num_accounts;

        if (r < read_perc) { // Read
            pthread_mutex_lock(&accounts[acc1].lock);
            double b = accounts[acc1].balance;
            waste_time();
            pthread_mutex_unlock(&accounts[acc1].lock);
        } else { // Write (Transfer)
            int first = (acc1 < acc2) ? acc1 : acc2;
            int second = (acc1 < acc2) ? acc2 : acc1;

            pthread_mutex_lock(&accounts[first].lock);
            pthread_mutex_lock(&accounts[second].lock);
            
            if (accounts[acc1].balance >= 10) {
                accounts[acc1].balance -= 10;
                accounts[acc2].balance += 10;
            }

            pthread_mutex_unlock(&accounts[second].lock);
            pthread_mutex_unlock(&accounts[first].lock);
        }
    }
    return NULL;
}

// --- MODE 3: RW LOCKS ---
void* run_rwlock(void* arg) {
    unsigned int seed = time(NULL) ^ pthread_self();
    for (int i = 0; i < num_trans; i++) {
        int r = rand_r(&seed) % 100;
        int acc1 = rand_r(&seed) % num_accounts;
        int acc2 = rand_r(&seed) % num_accounts;
        while (acc1 == acc2) acc2 = rand_r(&seed) % num_accounts;

        if (r < read_perc) { // READ LOCK
            pthread_rwlock_rdlock(&accounts[acc1].rwlock);
            double b = accounts[acc1].balance;
            waste_time(); 
            pthread_rwlock_unlock(&accounts[acc1].rwlock);
        } else { // WRITE LOCK
            int first = (acc1 < acc2) ? acc1 : acc2;
            int second = (acc1 < acc2) ? acc2 : acc1;

            pthread_rwlock_wrlock(&accounts[first].rwlock);
            pthread_rwlock_wrlock(&accounts[second].rwlock);
            
            if (accounts[acc1].balance >= 10) {
                accounts[acc1].balance -= 10;
                accounts[acc2].balance += 10;
            }

            pthread_rwlock_unlock(&accounts[second].rwlock);
            pthread_rwlock_unlock(&accounts[first].rwlock);
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    // Έλεγχος ορισμάτων σύμφωνα με την εκφώνηση
    if (argc != 6) {
        printf("Usage: %s <accounts> <trans> <read_%%> <mode> <threads>\n", argv[0]);
        printf("Mode: 1=Coarse, 2=Fine, 3=RWLock\n");
        return 1;
    }

    // Ανάγνωση ορισμάτων (i) έως (v)
    num_accounts = atoi(argv[1]); // (i)
    num_trans = atoi(argv[2]);    // (ii)
    read_perc = atoi(argv[3]);    // (iii)
    mode = atoi(argv[4]);         // (iv)
    num_threads = atoi(argv[5]);  // (v)

    // Δέσμευση μνήμης για τον πίνακα λογαριασμών
    accounts = malloc(num_accounts * sizeof(Account));
    pthread_mutex_init(&global_lock, NULL);
    
    double initial_total = 0.0;

    for (int i = 0; i < num_accounts; i++) {
        accounts[i].balance = 1000.0;
        initial_total += accounts[i].balance;
        pthread_mutex_init(&accounts[i].lock, NULL);
        pthread_rwlock_init(&accounts[i].rwlock, NULL);
    }

    pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
    
    // Επιλογή συνάρτησης
    void* (*thread_func)(void*);
    if (mode == 1) thread_func = run_coarse;
    else if (mode == 2) thread_func = run_fine;
    else thread_func = run_rwlock;

    // Χρονομέτρηση
    struct timespec start, stop;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < num_threads; i++)
        pthread_create(&threads[i], NULL, thread_func, NULL);

    for (int i = 0; i < num_threads; i++)
        pthread_join(threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &stop);
    double elapsed = (stop.tv_sec - start.tv_sec) + (stop.tv_nsec - start.tv_nsec) / 1e9;

    // Επαλήθευση (Verification)
    double final_total = 0.0;
    for(int i=0; i<num_accounts; i++) final_total += accounts[i].balance;
    
    // Εκτύπωση
    printf("Time: %.4f sec | Verification: %s (Total: %.0f)\n", 
           elapsed, (initial_total == final_total) ? "CORRECT" : "FAIL", final_total);

    // Cleanup
    free(accounts);
    free(threads);
    return 0;
}