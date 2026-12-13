#include "files.h"

#include <assert.h>
#include <immintrin.h>
#include <popcntintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void day02_part1(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    length--;

    static const char *colours = "roygbv";
    uint8_t code_map[64] = {0};
    for (size_t i = 0; colours[i]; i++) {
        code_map[colours[i] & 0x3f] = i;
    }

    const __m512i lut = _mm512_loadu_si512(code_map);
    uint64_t wraparounds = input[0] == 'r';

    size_t i = 1;
    for (; i + 64 < length; i += 64) {
        __m512i previous_chunk = _mm512_loadu_si512(input + i - 1);
        __m512i current_chunk = _mm512_loadu_si512(input + i);
        __m512i previous_mapped = _mm512_permutexvar_epi8(previous_chunk, lut);
        __m512i current_mapped = _mm512_permutexvar_epi8(current_chunk, lut);

        wraparounds += _mm_popcnt_u64(
                _mm512_cmple_epu8_mask(current_mapped, previous_mapped));
    }

    if (i < length) {
        __mmask64 mask = (1ull << (length - i)) - 1;
        __m512i previous_chunk = _mm512_maskz_loadu_epi8(mask, input + i - 1);
        __m512i current_chunk = _mm512_maskz_loadu_epi8(mask, input + i);
        __m512i previous_mapped = _mm512_permutexvar_epi8(previous_chunk, lut);
        __m512i current_mapped = _mm512_permutexvar_epi8(current_chunk, lut);
        wraparounds +=
                _mm_popcnt_u64(_mm512_mask_cmple_epu8_mask(mask,
                                                           current_mapped,
                                                           previous_mapped));
    }

    uint64_t diff = strchr(colours, input[length - 1]) - colours;
    uint64_t result = wraparounds * 6 + diff;

    printf("Part 1: %ld\n", result);
}

int calc_to_subtract(char *input, size_t length) {
    static const char *colours_in_order = "oygbvr";

    uint8_t code_map[64] = {0};
    memset(code_map, 0xff, sizeof(code_map));
    for (size_t i = 0; colours_in_order[i]; i++) {
        code_map[colours_in_order[i] & 0x3f] = i;
    }
    __m512i lut = _mm512_loadu_si512(code_map);

    __m512i min = _mm512_set1_epi8(0xff);

    size_t i = 0;
    for (; i + 64 < length; i += 64) {
        const char *chunk = input + i;
        min = _mm512_min_epu8(
                min,
                _mm512_permutexvar_epi8(_mm512_loadu_si512(chunk), lut));

        if (_mm512_testn_epi8_mask(min, min)) {
            return 5;
        }
    }

    if (i < length) {
        size_t left = length - i;
        __mmask64 mask = left >= 64 ? -1ull : (1ull << left) - 1;
        min = _mm512_min_epu8(min,
                              _mm512_permutexvar_epi8(
                                      _mm512_maskz_loadu_epi8(mask, input + i),
                                      lut));
    }

    for (size_t i = 0; i < 6; i++) {
        if (_mm512_cmpeq_epu8_mask(min, _mm512_set1_epi8(i))) {
            return 5 - i;
        }
    }

    return 0;
}

void day02_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    length--;

    int to_subtract = calc_to_subtract(input, length);
    uint64_t result = 6 * length - to_subtract;

    printf("Part 2: %ld\n", result);
}
