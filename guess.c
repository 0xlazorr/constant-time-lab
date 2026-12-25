/* Byte-at-a-time timing recovery demonstration against naive_compare */
#define _GNU_SOURCE
#include "compare.h"
#include <inttypes.h>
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
#define NUM_SAMPLES 7
#define INNER_REPS 5000

static const uint8_t TARGET_SECRET[SECRET_LEN] = {
    'T', 'I', 'M', 'I', 'N', 'G', '4', '2'
};

static volatile int guess_sink = 0;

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

int main(void) {
    uint8_t guess[SECRET_LEN] = { 0 };
    int64_t samples[NUM_SAMPLES];

    for (size_t pos = 0; pos < SECRET_LEN; pos++) {
        int64_t best_med_ns = -1;
        uint8_t best_byte = 32;
        int matched_exact = 0;

        for (int cand = 32; cand < 127; cand++) {
            guess[pos] = (uint8_t)cand;
            if (naive_compare(TARGET_SECRET, SECRET_LEN, guess, SECRET_LEN)) {
                best_byte = (uint8_t)cand;
                matched_exact = 1;
                break;
            }

            for (size_t s = 0; s < NUM_SAMPLES; s++) {
                struct timespec t0, t1;
                if (clock_gettime(LAB_CLOCK, &t0) != 0) {
                    return 1;
                }
                int acc = 0;
                for (int r = 0; r < INNER_REPS; r++) {
                    acc += naive_compare(TARGET_SECRET, SECRET_LEN, guess, SECRET_LEN);
                }
                if (clock_gettime(LAB_CLOCK, &t1) != 0) {
                    return 1;
                }
                guess_sink ^= acc;
                samples[s] = elapsed_ns(&t0, &t1);
            }

            qsort(samples, NUM_SAMPLES, sizeof(int64_t), cmp_i64);
            int64_t med = samples[NUM_SAMPLES / 2];
            if (med > best_med_ns) {
                best_med_ns = med;
                best_byte = (uint8_t)cand;
            }
        }

        guess[pos] = best_byte;
        if (matched_exact) {
            break;
        }
    }

    printf("Recovered: %.8s\n", (const char *)guess);
    return 0;
}
