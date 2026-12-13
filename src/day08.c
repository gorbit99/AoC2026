#include "files.h"

#include <assert.h>
#include <emmintrin.h>
#include <immintrin.h>
#include <smmintrin.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <tmmintrin.h>
#include <xmmintrin.h>

size_t parse_number(char **input) {
    size_t result = 0;
    while (**input >= '0' && **input <= '9') {
        result = result * 10 + **input - '0';
        *input += 1;
    }
    return result;
}

void parse_input_08(char *input,
                    char *out_seed,
                    size_t *out_pass_start,
                    size_t *out_pass_length) {
    input += strlen("Seed: ");
    char *seed_end = strchr(input, '\n');
    memcpy(out_seed, input, seed_end - input);
    out_seed[seed_end - input] = '\0';
    input = seed_end + 1;
    input += strlen("Password start: ");
    *out_pass_start = parse_number(&input);
    input += 1;
    input += strlen("Password length: ");
    *out_pass_length = parse_number(&input);
}

__m512d hop_back(__m512d positions_vec, __m512d seed_length_vec) {
    const __m512d ones = _mm512_set1_pd(1);
    const __m512d halves = _mm512_set1_pd(0.5);
    const __m512d eights = _mm512_set1_pd(8.0);
    const __m512d twos = _mm512_set1_pd(2.0);

    __mmask8 to_hop_mask =
            _mm512_cmp_pd_mask(positions_vec, seed_length_vec, _CMP_GE_OQ);

    __m512d one_minus_8_seed = _mm512_fnmadd_pd(seed_length_vec, eights, ones);

    __m512d current_steps = _mm512_sqrt_pd(
            _mm512_fmadd_pd(positions_vec, eights, one_minus_8_seed));
    __m512d previous_steps =
            _mm512_floor_pd(_mm512_fmsub_pd(current_steps, halves, halves));

    __m512d previous_lengths = _mm512_fmadd_pd(
            _mm512_mul_pd(previous_steps, _mm512_add_pd(previous_steps, ones)),
            halves,
            seed_length_vec);

    return _mm512_mask_sub_pd(
            positions_vec,
            to_hop_mask,
            _mm512_fmadd_pd(previous_steps, twos, previous_lengths),
            positions_vec);
}

void get_password(const char *seed,
                  char *password,
                  size_t pass_start,
                  size_t pass_length) {
    // Assumes password is 16 bytes at most

    size_t seed_length = strlen(seed);
    char seed_padded[16] = {0};
    memcpy(seed_padded, seed, seed_length * sizeof(char));

    __m512d seed_length_vec = _mm512_set1_pd((double)seed_length);
    __m512d first_position_vec = _mm512_set1_pd((double)pass_start - 1);

    __m512d positions_low =
            _mm512_add_pd(first_position_vec,
                          _mm512_setr_pd(0, 1, 2, 3, 4, 5, 6, 7));
    __m512d positions_high =
            _mm512_add_pd(first_position_vec,
                          _mm512_setr_pd(8, 9, 10, 11, 12, 13, 14, 15));

    while (_mm512_cmp_pd_mask(_mm512_max_pd(positions_low, positions_high),
                              seed_length_vec,
                              _CMP_GE_OQ)) {
        positions_low = hop_back(positions_low, seed_length_vec);
        positions_high = hop_back(positions_high, seed_length_vec);
    }

    __m512i seed_indices_32 = _mm512_inserti64x4(
            _mm512_castsi256_si512(_mm512_cvttpd_epi32(positions_low)),
            _mm512_cvttpd_epi32(positions_high),
            1);
    __m128i seed_indices = _mm512_cvtepi32_epi8(seed_indices_32);
    __m128i seed_letters = _mm_loadu_si128((const __m128i *)seed_padded);
    __m128i letters = _mm_shuffle_epi8(seed_letters, seed_indices);
    __mmask16 store_mask = (1u << pass_length) - 1;
    _mm_mask_storeu_epi8(password, store_mask, letters);
}

void day08_part1(Input *in) {
    char *input = in->input;
    char seed[16 + 1];
    size_t pass_start;
    size_t pass_length;
    parse_input_08(input, seed, &pass_start, &pass_length);

    char password[17] = {0};
    get_password(seed, password, pass_start, pass_length);

    printf("Part 1: %s\n", password);
}

void day08_part2(Input *in) {
    char *input = in->input;
    char seed[16 + 1];
    size_t pass_start;
    size_t pass_length;
    parse_input_08(input, seed, &pass_start, &pass_length);
    pass_start += 100000000000000;

    char password[17] = {0};
    get_password(seed, password, pass_start, pass_length);

    printf("Part 2: %s\n", password);
}
