#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>

int n_threads;
int n_loops; // Αριθμός επαναλήψεων (από όρισμα)
int mode;    // 1=Pthread, 2=CondVar, 3=Sense
pthread_barrier_t p_bar;

// --- 1. Condition Variable Barrier ---
typedef struct {
    int cnt;
    int max;
    int cycle; // Για αποφυγή spurious wakeups
    pthread_mutex_t m;
    pthread_cond_t c;
} b_cond;
b_cond bc;

void bc_init(int n) {
    bc.cnt = 0; bc.max = n; bc.cycle = 0;
    pthread_mutex_init(&bc.m, NULL);
    pthread_cond_init(&bc.c, NULL);
}

void bc_wait() {
    pthread_mutex_lock(&bc.m);
    int my_cycle = bc.cycle;
    bc.cnt++;
    if(bc.cnt == bc.max) {
        bc.cnt = 0;
        bc.cycle++;
        pthread_cond_broadcast(&bc.c);
    } else {
        while(my_cycle == bc.cycle) {
            pthread_cond_wait(&bc.c, &bc.m);
        }
    }
    pthread_mutex_unlock(&bc.m);
}

// --- 2. Sense Reversal Barrier ---
typedef struct {
    volatile int cnt;      // volatile για busy wait
    volatile bool global;  // volatile για busy wait
    int max;
    pthread_mutex_t m;
} b_sense;
b_sense bs;

void bs_init(int n) {
    bs.cnt = 0; bs.max = n; bs.global = false;
    pthread_mutex_init(&bs.m, NULL);
}

void bs_wait(bool *local) {
    bool my_val = !(*local);
    *local = my_val;
    
    pthread_mutex_lock(&bs.m);
    bs.cnt++;
    if(bs.cnt == bs.max) {
        bs.cnt = 0;
        bs.global = my_val;
        pthread_mutex_unlock(&bs.m);
    } else {
        pthread_mutex_unlock(&bs.m);
        while(bs.global != my_val) {
            // Spin wait
        }
    }
}

void* worker(void* arg) {
    bool my_sense = false;
    
    for(int i=0; i<n_loops; i++) {
        if(mode == 1) pthread_barrier_wait(&p_bar);
        else if(mode == 2) bc_wait();
        else bs_wait(&my_sense);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if(argc != 4) {
        printf("Usage: %s <threads> <loops> <mode>\n", argv[0]);
        return 1;
    }

    n_threads = atoi(argv[1]);
    n_loops = atoi(argv[2]);
    mode = atoi(argv[3]);

    if(mode == 1) pthread_barrier_init(&p_bar, NULL, n_threads);
    else if(mode == 2) bc_init(n_threads);
    else bs_init(n_threads);

    pthread_t *t = malloc(n_threads * sizeof(pthread_t));
    
    printf("Mode %d: %d threads, %d loops\n", mode, n_threads, n_loops);
    
    struct timespec st, en;
    clock_gettime(CLOCK_MONOTONIC, &st);

    for(int i=0; i<n_threads; i++) 
        pthread_create(&t[i], NULL, worker, NULL);

    for(int i=0; i<n_threads; i++) 
        pthread_join(t[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &en);
    double elapsed = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec)/1e9;
    
    printf("Time: %.5f sec\n", elapsed);

    free(t);
    return 0;
}