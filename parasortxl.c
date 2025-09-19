
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

void merge_range(int *arr, int *tmp, size_t l, size_t m, size_t r) {
    size_t i = l, j = m, k = l;
    while (i < m && j < r) {
        tmp[k++] = (arr[i] <= arr[j]) ? arr[i++] : arr[j++];
    }
    while (i < m) tmp[k++] = arr[i++];
    while (j < r) tmp[k++] = arr[j++];
    for (i = l; i < r; ++i) arr[i] = tmp[i];
}

void sequential_mergesort(int *arr, int *tmp, size_t l, size_t r) {
    if (r - l <= 1) return;
    size_t m = l + (r - l) / 2;
    sequential_mergesort(arr, tmp, l, m);
    sequential_mergesort(arr, tmp, m, r);
    merge_range(arr, tmp, l, m, r);
}
void parallel_mergesort(int *arr, int *tmp, size_t l, size_t r, int threshold) {
    if (r - l <= 1) return;
    if ((int)(r - l) <= threshold) {
        sequential_mergesort(arr, tmp, l, r);
        return;
    }
    size_t m = l + (r - l) / 2;

    #pragma omp task shared(arr,tmp)
    parallel_mergesort(arr, tmp, l, m, threshold);

    #pragma omp task shared(arr,tmp)
    parallel_mergesort(arr, tmp, m, r, threshold);

    #pragma omp taskwait
    merge_range(arr, tmp, l, m, r);
}
int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s NUM_ELEMENTS NUM_THREADS\n", argv[0]);
        return 1;
    }
    size_t n = (size_t) atoll(argv[1]);
    int threads = atoi(argv[2]);
    if (threads < 1) threads = 1;
    omp_set_num_threads(threads);

    int *arr = malloc(sizeof(int) * n);
    int *tmp = malloc(sizeof(int) * n);
    if (!arr || !tmp) { perror("malloc"); return 2; }

    srand((unsigned) time(NULL));
    for (size_t i = 0; i < n; ++i) arr[i] = rand();

    int threshold = 20000; 
    double t0 = omp_get_wtime();
    #pragma omp parallel
    {
        #pragma omp single nowait
        parallel_mergesort(arr, tmp, 0, n, threshold);
    }
    double t1 = omp_get_wtime();

    printf("Sorted %zu numbers using %d threads in %.6f seconds\n", n, threads, t1 - t0);

   
    free(arr); free(tmp);
    return 0;
}
