#include "compare.h"

int naive_compare(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len) {
    if (a_len != b_len) {
        return 0;
    }
    if (a_len > 0 && (!a || !b)) {
        return 0;
    }
    for (size_t i = 0; i < a_len; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}
