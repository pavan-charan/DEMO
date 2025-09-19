#include <stdio.h>
#include <omp.h>

// Function that creates 4 OpenMP threads and prints if thread id is even or odd
void print_even_odd_threads() {
    omp_set_num_threads(10);

    #pragma omp parallel
    {
        int thread_id = omp_get_thread_num();
        if (thread_id % 2 == 0)
            printf("Thread %d is even\n", thread_id);
        else
            printf("Thread %d is odd\n", thread_id);
    }
}

int main() {
    print_even_odd_threads();
    return 0;
}
