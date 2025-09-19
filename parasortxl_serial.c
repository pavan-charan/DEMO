#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Partition function for quicksort
int partition(int arr[], int low, int high) {
    int pivot = arr[high];
    int i = (low - 1);
    for (int j = low; j < high; j++) {
        if (arr[j] < pivot) {
            i++;
            int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        }
    }
    int tmp = arr[i+1]; arr[i+1] = arr[high]; arr[high] = tmp;
    return i+1;
}

void quicksort(int arr[], int low, int high) {
    if (low < high) {
        int pi = partition(arr, low, high);
        quicksort(arr, low, pi-1);
        quicksort(arr, pi+1, high);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s N\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int *arr = malloc(n * sizeof(int));
    srand(time(NULL));
    for (int i = 0; i < n; i++) arr[i] = rand() % 10000;

    clock_t start = clock();
    quicksort(arr, 0, n-1);
    clock_t end = clock();

    printf("Sorted %d elements in %.4f sec\n", n,
           (double)(end-start)/CLOCKS_PER_SEC);

    free(arr);
    return 0;
}
