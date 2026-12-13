#include "day01.h"

#include "files.h"

#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define ID_MAX 0x10000

static inline uint64_t parse_bcd(char *start, size_t length) {
    uint64_t data;
    memcpy(&data, start, sizeof(data));
    data <<= (8 - length) * 8;
    return _pext_u64(__builtin_bswap64(data), 0xf0f0f0full);
}

static inline uint64_t bcd_to_number(uint16_t bcd) {
    return (bcd & 0x000f) + ((bcd & 0x00f0) >> 4) * 10
           + ((bcd & 0x0f00) >> 8) * 100 + (bcd >> 12) * 1000;
}

void collect_ids(char *input,
                 size_t length,
                 size_t *out_id_count,
                 uint8_t counts[ID_MAX],
                 uint16_t ids[ID_MAX]) {
    size_t id_count = 0;

    __m512i zeros = _mm512_set1_epi8('0');
    size_t number_start = 0;
    for (size_t chunk_start = 0; chunk_start < length; chunk_start += 64) {
        __m512i chunk = _mm512_loadu_si512(input + chunk_start);
        uint64_t delimiters = _mm512_cmplt_epi8_mask(chunk, zeros);

        while (delimiters) {
            size_t delim_pos = chunk_start + __builtin_ctzll(delimiters);
            delimiters &= delimiters - 1;

            char delimiter = input[delim_pos];
            if (delimiter == '\0') {
                break;
            }

            uint64_t number =
                    parse_bcd(input + number_start, delim_pos - number_start);

            ids[id_count] = number;
            id_count += counts[number] == 0;
            counts[number]++;

            number_start = delim_pos + 1;
        }
    }

    *out_id_count = id_count;
}

void top3(Input *in, bool want_most, uint16_t out[3]) {
    uint8_t counts[ID_MAX] = {0};
    uint16_t ids[ID_MAX];
    size_t id_count;
    collect_ids(in->input, in->length, &id_count, counts, ids);

    uint32_t best_count[3];
    uint16_t best_id[3] = {0};

    for (size_t k = 0; k < 3; k++) {
        best_count[k] = want_most ? 0 : UINT32_MAX;
    }

    for (size_t i = 0; i < id_count; i++) {
        uint16_t id = ids[i];
        uint32_t count = counts[id];

        if (want_most && count <= best_count[2]
            || !want_most && count >= best_count[2]) {
            continue;
        }

        size_t k = 2;
        while (k > 0
               && (want_most && count > best_count[k - 1]
                   || !want_most && count < best_count[k - 1])) {
            best_count[k] = best_count[k - 1];
            best_id[k] = best_id[k - 1];
            k--;
        }

        best_count[k] = count;
        best_id[k] = id;
    }

    for (size_t k = 0; k < 3; k++) {
        out[k] = best_id[k];
    }
}

void day01_part1(Input *in) {
    uint16_t biggest[3];
    top3(in, true, biggest);

    uint64_t result = bcd_to_number(biggest[0]) * bcd_to_number(biggest[1])
                      * bcd_to_number(biggest[2]);
    printf("Part 1: %lu\n", result);
}

void day01_part2(Input *in) {
    uint16_t smallest[3];
    top3(in, false, smallest);

    uint64_t result = bcd_to_number(smallest[0]) * bcd_to_number(smallest[1])
                      * bcd_to_number(smallest[2]);
    printf("Part 2: %lu\n", result);
}
