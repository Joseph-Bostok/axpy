#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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
    for (size_t i = 0; i < n; ++i) {
        y[i] = a * x[i] + y[i];
    }
}

int main(int argc, char **argv) {
    size_t n = (argc > 1) ? strtoull(argv[1], NULL, 10) : (size_t)100000000; // default 1e8
    double a = 2.0;

    double *x = NULL;
    double *y = NULL;

    if (posix_memalign((void **)&x, 64, n * sizeof(double)) || posix_memalign((void **)&y, 64, n * sizeof(double))) {
        perror("posix_memalign");
        return 1;
    }

    for (size_t i = 0; i < n; ++i) {
        x[i] = 1.0;
        y[i] = 2.0;
    }


    axpy(n, a, x, y);

    double t0 = now_sec();
    axpy(n, a, x, y);
    double t1 = now_sec();

    double dt = t1 - t0;
    double gflops = (2.0 * (double)n) / dt / 1e9;                  // 2 flops per element
    double gbytes = (3.0 * (double)n * sizeof(double)) / dt / 1e9; // ~3 memory ops

    printf("N = %zu\n", n);
    printf("time = %.6f s\n", dt);
    printf("throughput ≈ %.2f GFLOP/s, %.2f GB/s\n", gflops, gbytes);
    printf("y[0] = %f\n", y[0]); 

    free(x);
    free(y);
    return 0;
}
