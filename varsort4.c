#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <time.h>

// Comparison function for qsort
int compare(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s NUM_ELEMENTS NUM_THREADS\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);       // number of elements
    int num_threads = atoi(argv[2]); // number of threads

    int *arr = (int*) malloc(n * sizeof(int));
    if (arr == NULL) {
        printf("Memory allocation failed\n");
        return 1;
    }

    // Seed and fill array with random values
    srand(time(NULL));
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 1000000;
    }

    double start = omp_get_wtime();

    // Parallel region
    omp_set_num_threads(num_threads);

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        int chunk = n / num_threads;
        int start_idx = tid * chunk;
        int end_idx = (tid == num_threads - 1) ? n : start_idx + chunk;

        // Each thread sorts its part
        qsort(arr + start_idx, end_idx - start_idx, sizeof(int), compare);
    }

    // Now merge the sorted subarrays sequentially
    int *temp = (int*) malloc(n * sizeof(int));
    int step = (n / num_threads);
    int merged = step;

    while (merged < n) {
        int left = 0;
        int mid = merged - 1;
        int right = ((merged + step) < n) ? (merged + step - 1) : (n - 1);

        int i = left, j = merged, k = 0;
        while (i <= mid && j <= right) {
            if (arr[i] <= arr[j]) temp[k++] = arr[i++];
            else temp[k++] = arr[j++];
        }
        while (i <= mid) temp[k++] = arr[i++];
        while (j <= right) temp[k++] = arr[j++];

        for (i = 0; i < k; i++) arr[i] = temp[i];

        merged = right + 1;
    }

    double end = omp_get_wtime();

    printf("Sorting %d elements with %d threads took %f seconds\n", n, num_threads, end - start);


    free(arr);
    free(temp);
    return 0;
}
