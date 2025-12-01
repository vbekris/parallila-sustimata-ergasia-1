#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

// Global N (θα διαβαστεί από τη main)
int N; 

// Δομή με False Sharing (τα sum είναι κολλητά)
struct bad_s {
    long long sum0;
    long long sum1;
    long long sum2;
    long long sum3;
} s_bad;

// Δομή με Padding (τα sum έχουν απόσταση 64 bytes)
struct good_s {
    long long sum0; char pad0[56];
    long long sum1; char pad1[56];
    long long sum2; char pad2[56];
    long long sum3; char pad3[56];
} s_good;

typedef struct {
    int id;
    int *arr;
    int mode; // 0=bad, 1=good
} t_info;

void* worker(void* arg) {
    t_info* inf = (t_info*) arg;
    
    // Σαρώνουμε τον πίνακα
    for(int i = 0; i < N; i++) {
        // Κάνουμε εγγραφή ΜΟΝΟ αν το στοιχείο είναι > 0
        // (Αυτό προσομοιώνει πραγματική δουλειά)
        if(inf->arr[i] > 0) { 
            if(inf->mode == 0) {
                // False Sharing: Όλοι γράφουν στην ίδια cache line
                if(inf->id == 0) s_bad.sum0++;
                else if(inf->id == 1) s_bad.sum1++;
                else if(inf->id == 2) s_bad.sum2++;
                else if(inf->id == 3) s_bad.sum3++;
            } else {
                // Padding: Ο καθένας γράφει στη δική του cache line
                if(inf->id == 0) s_good.sum0++;
                else if(inf->id == 1) s_good.sum1++;
                else if(inf->id == 2) s_good.sum2++;
                else if(inf->id == 3) s_good.sum3++;
            }
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    // Έλεγχος ορίσματος για το N
    if(argc != 2) {
        printf("Usage: %s <array_size>\n", argv[0]);
        return 1;
    }
    
    N = atoi(argv[1]);
    
    pthread_t tid[4];
    t_info info[4];
    
    // Δέσμευση μνήμης (πίνακες)
    int **data = malloc(4 * sizeof(int*));
    for(int i=0; i<4; i++) {
        data[i] = malloc(N * sizeof(int));
        // Αρχικοποίηση με τιμές που να προκαλούν εγγραφές
        for(int j=0; j<N; j++) data[i][j] = 1; 
    }

    struct timespec st, en;
    double t_bad, t_good;

    // --- Run 1: BAD (False Sharing) ---
    clock_gettime(CLOCK_MONOTONIC, &st);
    for(int i=0; i<4; i++) {
        info[i].id = i;
        info[i].arr = data[i];
        info[i].mode = 0;
        pthread_create(&tid[i], NULL, worker, &info[i]);
    }
    for(int i=0; i<4; i++) pthread_join(tid[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &en);
    t_bad = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec) / 1e9;

    // --- Run 2: GOOD (Padding) ---
    clock_gettime(CLOCK_MONOTONIC, &st);
    for(int i=0; i<4; i++) {
        info[i].id = i;
        info[i].arr = data[i];
        info[i].mode = 1;
        pthread_create(&tid[i], NULL, worker, &info[i]);
    }
    for(int i=0; i<4; i++) pthread_join(tid[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &en);
    t_good = (en.tv_sec - st.tv_sec) + (en.tv_nsec - st.tv_nsec) / 1e9;

    // Εκτύπωση αποτελεσμάτων
    printf("Results (N=%d):\n", N);
    printf("False Sharing: %.4f sec\n", t_bad);
    printf("Padding:       %.4f sec\n", t_good);

    // Cleanup
    for(int i=0; i<4; i++) free(data[i]);
    free(data);
    return 0;
}