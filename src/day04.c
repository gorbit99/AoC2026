#include "files.h"

#include <assert.h>
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROBES 32

size_t determine_period(char *line, size_t length) {
    static const uint8_t char_map[256] = {
            ['r'] = 0x01,
            ['o'] = 0x02,
            ['y'] = 0x04,
            ['g'] = 0x08,
            ['b'] = 0x10,
            ['v'] = 0x20,
    };

    for (size_t period = 1; period <= length; period++) {
        size_t repeats = (length + period - 1) / period;
        bool good = true;
        for (size_t i = 0; i < period; i++) {
            uint8_t seen = 0;
            for (size_t j = 0; j < repeats; j++) {
                if (j * period + i >= length) {
                    break;
                }
                seen |= char_map[line[j * period + i]];
            }

            if (__builtin_popcount(seen) > 1) {
                good = false;
                break;
            }
        }

        if (!good) {
            continue;
        }

        return period;
    }
    return 0;
}

void day04_part1(Input *in) {
    char *input = in->input;
    size_t length = in->length;

    uint64_t sum = 0;

    __m512i question_marks = _mm512_set1_epi8('?');
    size_t line_start = 0;
    for (size_t chunk_start = 0; chunk_start < length; chunk_start += 64) {
        __m512i chunk = _mm512_loadu_si512(input + chunk_start);
        uint64_t delimiters = _mm512_cmplt_epi8_mask(chunk, question_marks);

        while (delimiters) {
            size_t delim_pos = chunk_start + __builtin_ctzll(delimiters);
            delimiters &= delimiters - 1;

            char delimiter = input[delim_pos];

            sum += determine_period(input + line_start, delim_pos - line_start);

            line_start = delim_pos + 1;

            if (delimiter == '\0') {
                break;
            }
        }
    }

    printf("Part 1: %lu\n", sum);
}

bool is_period_valid(size_t period, uint8_t *code, size_t code_length) {
    const __m512i ones512 = _mm512_set1_epi8(1);
    for (size_t column = 0; column < period; column += 64) {
        size_t width = period - column <= 64 ? period - column : 64;
        __mmask64 column_mask = width == 64 ? -1ull : (1ull << width) - 1;
        __m512i known_colours = _mm512_setzero_si512();
        for (size_t start = column; start < code_length; start += period) {
            size_t bytes_left = code_length - start;
            __mmask64 period_mask =
                    bytes_left >= 64 ? column_mask
                                     : column_mask & ((1ull << bytes_left) - 1);
            known_colours = _mm512_or_si512(
                    known_colours,
                    _mm512_maskz_loadu_epi8(period_mask, code + start));
        }

        __m512i conflicts =
                _mm512_and_si512(known_colours,
                                 _mm512_sub_epi8(known_colours, ones512));
        if (_mm512_test_epi8_mask(conflicts, conflicts)) {
            return false;
        }
    }
    return true;
}

void day04_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    size_t result;

    static const char code_map[64] = {
            [0b110010] = 0x01, // r
            [0b101111] = 0x02, // o
            [0b111001] = 0x04, // y
            [0b100111] = 0x08, // g
            [0b100010] = 0x10, // b
            [0b110110] = 0x20, // v
    };
    const __m512i code_lut = _mm512_loadu_epi8(code_map);
    const __m512i newline_vector = _mm512_set1_epi8('\n');

    uint8_t *code = malloc((length + 64) * sizeof(char));
    size_t code_length = 0;
    __m512i colours_used_vec = _mm512_setzero_si512();
    for (size_t chunk_start = 0; chunk_start < length; chunk_start += 64) {
        size_t bytes_left = length - chunk_start;
        __mmask64 mask = bytes_left >= 64 ? -1ull : (1ull << bytes_left) - 1;

        __m512i chars = _mm512_maskz_loadu_epi8(mask, input + chunk_start);
        __mmask64 newline_mask =
                _mm512_mask_cmpneq_epi8_mask(mask, chars, newline_vector);
        __m512i mapped_colours = _mm512_permutexvar_epi8(chars, code_lut);
        colours_used_vec = _mm512_or_si512(colours_used_vec, mapped_colours);

        _mm512_mask_compressstoreu_epi8(code + code_length,
                                        newline_mask,
                                        mapped_colours);
        code_length += __builtin_popcountll(newline_mask);
    }

    uint32_t probe_positions[MAX_PROBES];
    __m512i probe_colour[MAX_PROBES];
    int probe_count = 0;
    for (size_t i = 0; i < code_length && probe_count < MAX_PROBES; i++) {
        if (!code[i]) {
            continue;
        }

        probe_positions[probe_count] = i;
        probe_colour[probe_count] = _mm512_set1_epi8(code[i]);
        probe_count++;
    }
    size_t last_probe = probe_count > 0 ? probe_positions[probe_count - 1] : 0;

    const __m512i ones512 = _mm512_set1_epi8(1);

    size_t period = 1;
    while (period < code_length) {
        if (period + last_probe + 64 < code_length) {
            uint64_t rejected = 0;
            for (int k = 0; k < probe_count; k++) {
                __m512i later =
                        _mm512_loadu_si512(code + probe_positions[k] + period);
                __m512i colours = _mm512_or_si512(later, probe_colour[k]);
                // x & (x - 1)
                __m512i conflicts =
                        _mm512_and_si512(colours,
                                         _mm512_sub_epi8(colours, ones512));
                rejected |= _mm512_test_epi8_mask(conflicts, conflicts);
                if (rejected == -1) {
                    break;
                }
            }

            bool found = false;
            for (uint64_t to_check = ~rejected; to_check != 0;
                 to_check &= to_check - 1) {
                size_t candidate = period + __builtin_ctzll(to_check);
                if (is_period_valid(candidate, code, code_length)) {
                    result = candidate;
                    found = true;
                    break;
                }
            }

            if (found) {
                break;
            }

            period += 64;
        } else {
            if (is_period_valid(period, code, code_length)) {
                result = period;
                break;
            }
            period++;
        }
    }

    printf("Part 2: %lu\n", result);
    free(code);
}
