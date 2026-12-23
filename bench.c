#define _GNU_SOURCE
#include "compare.h"
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int cmp_u64(const void *x, const void *y) {
    uint64_t a = *(const uint64_t *)x;
    uint64_t b = *(const uint64_t *)y;
    return (a > b) - (a < b);
}

int main(void) {
#ifdef __linux__
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(0, &set);
    sched_setaffinity(0, sizeof(set), &set);
#endif
    const uint8_t secret[8] = "S3CR3T!!";
    uint8_t probe[8];
    const size_t reps = 10000;
    uint64_t *samples = (uint64_t *)malloc(reps * sizeof(uint64_t));
    if (!samples) return 1;

    printf("match_bytes,naive_median_ns,ct_median_ns\n");
    for (size_t m = 0; m <= 8; m++) {
        memset(probe, 'X', sizeof(probe));
        if (m > 0) memcpy(probe, secret, m);

        for (size_t r = 0; r < reps; r++) {
            struct timespec t0, t1;
            clock_gettime(CLOCK_MONOTONIC_RAW, &t0);
            for (int k = 0; k < 100; k++) {
                (void)naive_compare(secret, 8, probe, 8);
            }
            clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
            samples[r] = (uint64_t)(t1.tv_sec - t0.tv_sec) * 1000000000ull + (uint64_t)(t1.tv_nsec - t0.tv_nsec);
        }
        qsort(samples, reps, sizeof(uint64_t), cmp_u64);
        uint64_t naive_med = samples[reps / 2];

        for (size_t r = 0; r < reps; r++) {
            struct timespec t0, t1;
            clock_gettime(CLOCK_MONOTONIC_RAW, &t0);
            for (int k = 0; k < 100; k++) {
                (void)ct_compare(secret, 8, probe, 8);
            }
            clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
            samples[r] = (uint64_t)(t1.tv_sec - t0.tv_sec) * 1000000000ull + (uint64_t)(t1.tv_nsec - t0.tv_nsec);
        }
        qsort(samples, reps, sizeof(uint64_t), cmp_u64);
        uint64_t ct_med = samples[reps / 2];

        printf("%zu,%llu,%llu\n", m, (unsigned long long)naive_med, (unsigned long long)ct_med);
    }
    free(samples);
    return 0;
}
