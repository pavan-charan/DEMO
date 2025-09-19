#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

/* Generate array of random integers */
void gen_array(int *a, int n) {
    for (int i = 0; i < n; i++) {
        a[i] = rand() % 1000000;  // random values in range [0..1e6)
    }
}

/* Safe comparator for qsort */
int cmp_var(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

/* Compute variance of an array */
double variance(const int *a, int n) {
    if (n <= 1) return 0.0;
    double mean = 0.0;
    for (int i = 0; i < n; i++) mean += a[i];
    mean /= n;

    double var = 0.0;
    for (int i = 0; i < n; i++) {
        double d = a[i] - mean;
        var += d * d;
    }
    return var / (n - 1);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s N\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(stderr, "N must be > 0\n");
        return 1;
    }

    int *arr = malloc(n * sizeof(int));
    if (!arr) {
        perror("malloc");
        return 1;
    }

    srand(time(NULL));
    gen_array(arr, n);

    printf("Generated %d numbers.\n", n);

    clock_t t0 = clock();
    qsort(arr, n, sizeof(int), cmp_var);
    clock_t t1 = clock();

    double sec = (double)(t1 - t0) / CLOCKS_PER_SEC;
    printf("Sorted %d numbers in %.6f seconds.\n", n, sec);

    double var = variance(arr, n);
    printf("Variance of sorted array = %.3f\n", var);

    /* Print small arrays for verification */
    if (n <= 50) {
        for (int i = 0; i < n; i++) {
            printf("%d ", arr[i]);
        }
        printf("\n");
    }

    free(arr);
    return 0;
}
