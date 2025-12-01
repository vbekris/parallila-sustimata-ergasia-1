#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

// Δομή ορισμάτων για το thread
typedef struct {
    int id;
    int n;
    int start; // Από ποιο κελί ξεκινάει
    int end;   // Πού τελειώνει
    int *A, *B, *C;
} p_args;

// Η συνάρτηση του worker thread
void *calc_poly(void *arg) {
    p_args *data = (p_args *)arg;
    int n = data->n;

    // Τρέχουμε μόνο για το κομμάτι που μας ανατέθηκε
    for (int k = data->start; k < data->end; k++) {
        data->C[k] = 0;
        
        // Τα όρια για το i
        int start_i = (k - n > 0) ? k - n : 0;
        int end_i = (k < n) ? k : n;

        for (int i = start_i; i <= end_i; i++) {
            data->C[k] += data->A[i] * data->B[k - i];
        }
    }
    return NULL;
}

// Σειριακή για έλεγχο
void serial_check(int n, int *A, int *B, int *C) {
    for (int k = 0; k <= 2 * n; k++) {
        C[k] = 0;
        int start_i = (k - n > 0) ? k - n : 0;
        int end_i = (k < n) ? k : n;
        for (int i = start_i; i <= end_i; i++) {
            C[k] += A[i] * B[k - i];
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Run like this: ./poly_mult <N> <THREADS>\n");
        return 1;
    }

    int n = atoi(argv[1]);
    int threads_num = atoi(argv[2]);
    int size = 2 * n + 1;

    // Mallocs
    int *A = malloc((n + 1) * sizeof(int));
    int *B = malloc((n + 1) * sizeof(int));
    int *C = malloc(size * sizeof(int));
    int *C_check = malloc(size * sizeof(int));

    srand(time(NULL));
    for (int i = 0; i <= n; i++) {
        A[i] = rand() % 10;
        B[i] = rand() % 10;
    }

    pthread_t *t_ids = malloc(threads_num * sizeof(pthread_t));
    p_args *args = malloc(threads_num * sizeof(p_args));

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Μοιρασιά δουλειάς
    int chunk = size / threads_num;
    int rem = size % threads_num;
    int idx = 0;

    for (int i = 0; i < threads_num; i++) {
        args[i].id = i;
        args[i].n = n;
        args[i].A = A;
        args[i].B = B;
        args[i].C = C;
        
        // Λογική για το υπόλοιπο (remainder)
        int my_share = chunk + (i < rem ? 1 : 0);
        args[i].start = idx;
        args[i].end = idx + my_share;
        idx += my_share;

        pthread_create(&t_ids[i], NULL, calc_poly, &args[i]);
    }

    for (int i = 0; i < threads_num; i++) {
        pthread_join(t_ids[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Parallel Time: %.5f sec\n", time_taken);

    // Verification
    // (Αν θες να μετρήσεις και τον χρόνο του serial, βάλε κι εδώ clock_gettime)
    serial_check(n, A, B, C_check);
    
    int ok = 1;
    for (int i = 0; i < size; i++) {
        if (C[i] != C_check[i]) {
            ok = 0;
            break;
        }
    }
    printf("Verification: %s\n", ok ? "CORRECT" : "FAIL");

    free(A); free(B); free(C); free(C_check);
    free(t_ids); free(args);
    return 0;
}