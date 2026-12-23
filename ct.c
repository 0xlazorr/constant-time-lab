#include "compare.h"

int ct_compare(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len) {
    if (a_len != b_len) {
        return 0;
    }
    if (a_len > 0 && (!a || !b)) {
        return 0;
    }
    uint32_t diff = 0;
    for (size_t i = 0; i < a_len; i++) {
        diff |= (uint32_t)(a[i] ^ b[i]);
    }
#if defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__("" : "+r"(diff) : : "memory");
#endif
    /* Branchless 1 if diff == 0 else 0 */
    return (int)(1u & ((diff - 1u) >> 8));
}
