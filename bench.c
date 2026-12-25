#define _GNU_SOURCE
#include "compare.h"
#include <inttypes.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef CLOCK_MONOTONIC_RAW
#define LAB_CLOCK CLOCK_MONOTONIC_RAW
#else
#define LAB_CLOCK CLOCK_MONOTONIC
#endif

#define SECRET_LEN 8

static volatile int bench_sink = 0;

static int cmp_i64(const void *x, const void *y) {
    int64_t a = *(const int64_t *)x;
    int64_t b = *(const int64_t *)y;
    return (a > b) - (a < b);
}

static int64_t elapsed_ns(const struct timespec *t0, const struct timespec *t1) {
    int64_t sec = (int64_t)(t1->tv_sec - t0->tv_sec);
    int64_t nsec = (int64_t)(t1->tv_nsec - t0->tv_nsec);
    int64_t delta = sec * INT64_C(1000000000) + nsec;
    return delta < 0 ? 0 : delta;
}

int main(int argc, char **argv) {
#ifdef __linux__
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(0, &set);
    (void)sched_setaffinity(0, sizeof(set), &set);
#endif
    size_t reps = 10000;
    if (argc > 1) {
        long parsed = strtol(argv[1], NULL, 10);
        if (parsed > 0 && parsed <= 1000000) {
            reps = (size_t)parsed;
        }
    }

    const uint8_t secret[SECRET_LEN] = { 'S', '3', 'C', 'R', '3', 'T', '!', '!' };
    uint8_t probe[SECRET_LEN];
    int64_t *naive_samples = (int64_t *)malloc(reps * sizeof(int64_t));
    int64_t *ct_samples = (int64_t *)malloc(reps * sizeof(int64_t));
    if (!naive_samples || !ct_samples) {
        free(naive_samples);
        free(ct_samples);
        return 1;
    }

    /* Warmup cache and branch predictors before measuring */
    memset(probe, 'X', sizeof(probe));
    for (int w = 0; w < 500; w++) {
        bench_sink ^= naive_compare(secret, SECRET_LEN, probe, SECRET_LEN);
        bench_sink ^= ct_compare(secret, SECRET_LEN, probe, SECRET_LEN);
    }

    printf("match_bytes,naive_median_ns,ct_median_ns\n");
    for (size_t m = 0; m <= SECRET_LEN; m++) {
        memset(probe, 'X', sizeof(probe));
        if (m > 0) {
            memcpy(probe, secret, m);
        }

        /* Interleaved measurement to neutralize frequency/thermal drift */
        for (size_t r = 0; r < reps; r++) {
            struct timespec t0, t1, t2, t3;
            int acc_n = 0;
            int acc_c = 0;
            if ((r & 1u) == 0u) {
                if (clock_gettime(LAB_CLOCK, &t0) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                for (int k = 0; k < 100; k++) {
                    acc_n += naive_compare(secret, SECRET_LEN, probe, SECRET_LEN);
                }
                if (clock_gettime(LAB_CLOCK, &t1) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                if (clock_gettime(LAB_CLOCK, &t2) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                for (int k = 0; k < 100; k++) {
                    acc_c += ct_compare(secret, SECRET_LEN, probe, SECRET_LEN);
                }
                if (clock_gettime(LAB_CLOCK, &t3) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                naive_samples[r] = elapsed_ns(&t0, &t1);
                ct_samples[r] = elapsed_ns(&t2, &t3);
            } else {
                if (clock_gettime(LAB_CLOCK, &t0) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                for (int k = 0; k < 100; k++) {
                    acc_c += ct_compare(secret, SECRET_LEN, probe, SECRET_LEN);
                }
                if (clock_gettime(LAB_CLOCK, &t1) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                if (clock_gettime(LAB_CLOCK, &t2) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                for (int k = 0; k < 100; k++) {
                    acc_n += naive_compare(secret, SECRET_LEN, probe, SECRET_LEN);
                }
                if (clock_gettime(LAB_CLOCK, &t3) != 0) {
                    free(naive_samples);
                    free(ct_samples);
                    return 1;
                }
                ct_samples[r] = elapsed_ns(&t0, &t1);
                naive_samples[r] = elapsed_ns(&t2, &t3);
            }
            bench_sink ^= (acc_n ^ acc_c);
        }

        qsort(naive_samples, reps, sizeof(int64_t), cmp_i64);
        qsort(ct_samples, reps, sizeof(int64_t), cmp_i64);
        int64_t naive_med = naive_samples[reps / 2];
        int64_t ct_med = ct_samples[reps / 2];

        printf("%zu,%" PRId64 ",%" PRId64 "\n", m, naive_med, ct_med);
    }

    free(naive_samples);
    free(ct_samples);
    return 0;
}
