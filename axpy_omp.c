#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _OPENMP
#include <omp.h>
#endif

static double now_sec(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        perror("clock_gettime");
        exit(1);
    }
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// y = a * x + y
static void axpy(size_t n, double a, const double *x, double *y) {
#ifdef _OPENMP
    #pragma omp parallel for
#endif
    for (size_t i = 0; i < n; ++i) {
        y[i] = a * x[i] + y[i];
    }
}

int main(int argc, char **argv) {
    // arg1: N, arg2 (optional): num threads
    size_t n = (argc > 1) ? strtoull(argv[1], NULL, 10) : (size_t)200000000; // default 2e8
    double a = 2.0;

    int threads = 0;
#ifdef _OPENMP
    if (argc > 2) {
        threads = atoi(argv[2]);
        if (threads > 0) {
            omp_set_num_threads(threads);
        }
    }
    if (threads <= 0) {
        threads = omp_get_max_threads();
    }
#endif

    double *x = NULL;
    double *y = NULL;

    if (posix_memalign((void **)&x, 64, n * sizeof(double)) ||
        posix_memalign((void **)&y, 64, n * sizeof(double))) {
        perror("posix_memalign");
        return 1;
    }

#ifdef _OPENMP
    #pragma omp parallel for
#endif
    for (size_t i = 0; i < n; ++i) {
        x[i] = 1.0;
        y[i] = 2.0;
    }

    // warm-up
    axpy(n, a, x, y);

    double t0 = now_sec();
    axpy(n, a, x, y);
    double t1 = now_sec();

    double dt = t1 - t0;
    double gflops = (2.0 * (double)n) / dt / 1e9;                  // 2 flops per element
    double gbytes = (3.0 * (double)n * sizeof(double)) / dt / 1e9; // rough memory traffic

    printf("N = %zu\n", n);
#ifdef _OPENMP
    printf("OpenMP threads used = %d\n", threads);
#else
    printf("OpenMP is OFF (compile with -fopenmp and libomp to enable)\n");
#endif
    printf("time = %.6f s\n", dt);
    printf("throughput ≈ %.2f GFLOP/s, %.2f GB/s\n", gflops, gbytes);
    printf("y[0] = %f\n", y[0]);

    free(x);
    free(y);
    return 0;
}
