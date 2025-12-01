#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

long long counter = 0; // Η κοινόχρηστη μεταβλητή
int N_ITER = 0;

// Locks
pthread_mutex_t mtx;
pthread_rwlock_t rw;



void* f_mutex(void* arg) {
    for (int i = 0; i < N_ITER; i++) {
        pthread_mutex_lock(&mtx);
        counter++;
        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

void* f_rw(void* arg) {
    for (int i = 0; i < N_ITER; i++) {
        pthread_rwlock_wrlock(&rw); // Write lock γιατί κάνουμε ++
        counter++;
        pthread_rwlock_unlock(&rw);
    }
    return NULL;
}

void* f_atomic(void* arg) {
    for (int i = 0; i < N_ITER; i++) {
        __atomic_fetch_add(&counter, 1, __ATOMIC_SEQ_CST);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Usage: ./counter <threads> <iters>\n");
        return 1;
    }

    int n_threads = atoi(argv[1]);
    N_ITER = atoi(argv[2]);
    pthread_t* t = malloc(n_threads * sizeof(pthread_t));

    // Init locks
    pthread_mutex_init(&mtx, NULL);
    pthread_rwlock_init(&rw, NULL);

    struct timespec st, en;
    double elapsed;

    // 1. Mutex Test
    counter = 0;
    clock_gettime(CLOCK_MONOTONIC, &st);
    for(int i=0; i<n_threads; i++) pthread_create(&t[i], NULL, f_mutex, NULL);
    for(int i=0; i<n_threads; i++) pthread_join(t[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &en);
    elapsed = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec) / 1e9;
    printf("Mutex:  %.4f sec | Val: %lld\n", elapsed, counter);

    // 2. RWLock Test
    counter = 0;
    clock_gettime(CLOCK_MONOTONIC, &st);
    for(int i=0; i<n_threads; i++) pthread_create(&t[i], NULL, f_rw, NULL);
    for(int i=0; i<n_threads; i++) pthread_join(t[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &en);
    elapsed = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec) / 1e9;
    printf("RWLock: %.4f sec | Val: %lld\n", elapsed, counter);

    // 3. Atomic Test
    counter = 0;
    clock_gettime(CLOCK_MONOTONIC, &st);
    for(int i=0; i<n_threads; i++) pthread_create(&t[i], NULL, f_atomic, NULL);
    for(int i=0; i<n_threads; i++) pthread_join(t[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &en);
    elapsed = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec) / 1e9;
    printf("Atomic: %.4f sec | Val: %lld\n", elapsed, counter);

    free(t);
    return 0;
}