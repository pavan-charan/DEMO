#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

long long fib_serial(int n)
{
    if (n <= 1)
        return n;
    return fib_serial(n - 1) + fib_serial(n - 2);
}

long long fib_parallel(int n)
{
    if (n <= 20)
        return fib_serial(n);

    long long x, y;

#pragma omp task shared(x)
    x = fib_parallel(n - 1);

#pragma omp task shared(y)
    y = fib_parallel(n - 2);

#pragma omp taskwait
    return x + y;
}

int main()
{
    int n = 50;
    double serial_start, serial_end, parallel_start, parallel_end;

    serial_start = omp_get_wtime();
    long long serial_result = fib_serial(n);
    serial_end = omp_get_wtime();
    double serial_time = serial_end - serial_start;

    printf("Serial Fibonacci(%d) = %lld\n", n, serial_result);
    printf("Serial execution time: %f seconds\n\n", serial_time);

    printf("Parallel Execution using OpenMP tasks:\n");
    printf("Threads\tTime(s)\tSpeedup\n");

    for (int threads = 2; threads <= 16; threads += 2)
    {
        omp_set_num_threads(threads);
        parallel_start = omp_get_wtime();

        long long parallel_result;
#pragma omp parallel
        {
#pragma omp single
            parallel_result = fib_parallel(n);
        }

        parallel_end = omp_get_wtime();
        double parallel_time = parallel_end - parallel_start;
        double speedup = serial_time / parallel_time;

        printf("%2d\t%f\t%f\n", threads, parallel_time, speedup);
    }

    return 0;
}