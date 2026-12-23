#ifndef COMPARE_H
#define COMPARE_H

#include <stddef.h>
#include <stdint.h>

int naive_compare(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len);
int ct_compare(const uint8_t *a, size_t a_len, const uint8_t *b, size_t b_len);

#endif
