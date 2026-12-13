#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PUSH(n) \
    if (!seen[n]) { \
        seen[n] = true; \
        open[open_count] = n; \
        open_count++; \
        sum += n; \
    }

static inline void build_sub_table(uint8_t from,
                                   uint8_t to,
                                   uint8_t *out_padded,
                                   uint8_t *out_unpadded) {
    for (int x = 0; x < 100; x++) {
        int high = x / 10;
        int low = x % 10;
        int high_replaced = high == from ? to : high;
        int low_replaced = low == from ? to : low;

        out_padded[x] = high_replaced * 10 + low_replaced;
        out_unpadded[x] = x < 10 ? low_replaced : out_padded[x];
    }
}

static inline uint64_t div_to_multiplier(uint8_t a) {
    return ((1ull << 32) + a - 1) / a;
}

static inline void token_to_op(char *token,
                               bool *has_bksp,
                               bool *has_oct,
                               size_t *app_count,
                               uint8_t *app,
                               size_t *sub_count,
                               uint8_t sub_padded[10][100],
                               uint8_t sub_unpadded[10][100],
                               uint8_t *zero_sub,
                               size_t *mul_count,
                               uint8_t *mul,
                               size_t *div_count,
                               uint64_t *div) {
    if (token[1] == '-') {
        build_sub_table(token[0] - '0',
                        token[3] - '0',
                        sub_padded[*sub_count],
                        sub_unpadded[*sub_count]);
        if (token[0] == '0') {
            *zero_sub = token[3] - '0';
        }
        (*sub_count)++;
        return;
    }

    switch (token[0]) {
    case '*':
        mul[*mul_count] = token[1] - '0';
        (*mul_count)++;
        return;
    case '/':
        div[*div_count] = div_to_multiplier(token[1] - '0');
        (*div_count)++;
        return;
    case 'o':
        *has_oct = true;
        return;
    case 'b':
        *has_bksp = true;
        return;
    default:
        app[*app_count] = token[0] - '0';
        (*app_count)++;
        return;
    }
}

static inline void parse_input(char *input,
                               size_t length,
                               bool *has_bksp,
                               bool *has_oct,
                               size_t *app_count,
                               uint8_t *app,
                               size_t *sub_count,
                               uint8_t sub_padded[10][100],
                               uint8_t sub_unpadded[10][100],
                               uint8_t *zero_sub,
                               size_t *mul_count,
                               uint8_t *mul,
                               size_t *div_count,
                               uint64_t *div) {
    input = strdup(input);
    char *original = input;
    input[length - 1] = '\0';
    input++;
    char *token = strtok(input, "]");
    while (token) {
        token_to_op(token,
                    has_bksp,
                    has_oct,
                    app_count,
                    app,
                    sub_count,
                    sub_padded,
                    sub_unpadded,
                    zero_sub,
                    mul_count,
                    mul,
                    div_count,
                    div);

        token = strtok(NULL, "]");
        token += (token != NULL) * 2;
    }

    free(original);
}

static inline uint16_t apply_oct(uint16_t number) {
    return (number % 8) + ((number / 8) % 8) * 10 + ((number / 8 / 8) % 8) * 100
           + (number / 8 / 8 / 8) * 1000;
}

#define RECORD(n) \
    if (!seen[n]) { \
        sum += (n) * !seen[n]; \
        seen[n] = true; \
        results[round_start + round_result_count] = n; \
        round_result_count++; \
    }

void day05_part1(Input *in) {
    char *input = in->input;
    size_t length = in->length;

    bool has_bksp = false;
    bool has_oct = false;
    size_t app_count = 0;
    uint8_t app[10];
    size_t mul_count = 0;
    uint8_t mul[10];
    size_t div_count = 0;
    uint64_t div[10];
    size_t sub_count = 0;
    uint8_t sub_padded[10][100];
    uint8_t sub_unpadded[10][100];
    uint8_t zero_sub = 0;
    parse_input(input,
                length,
                &has_bksp,
                &has_oct,
                &app_count,
                app,
                &sub_count,
                sub_padded,
                sub_unpadded,
                &zero_sub,
                &mul_count,
                mul,
                &div_count,
                div);
    bool seen[1000] = {0};
    seen[0] = true;

    uint64_t sum = 0;
    uint16_t results[1000] = {0};
    size_t input_start = 0;
    size_t input_length = 1;
    size_t round_start = 1;

    for (size_t round = 0; round < 3; round++) {
        size_t round_result_count = 0;
        for (size_t in = 0; in < input_length; in++) {
            uint16_t top = results[input_start + in];

            if (has_bksp) {
                RECORD(top / 10);
            }

            if (has_oct) {
                uint16_t converted = apply_oct(top);
                RECORD(converted);
            }

            for (size_t i = 0; i < app_count; i++) {
                RECORD(top * 10 + app[i]);
            }

            for (size_t i = 0; i < mul_count; i++) {
                RECORD(top * mul[i]);
            }

            for (size_t i = 0; i < div_count; i++) {
                uint16_t result = (top * div[i]) >> 32;
                RECORD(result);
            }

            uint8_t high = top / 100;
            uint8_t low = top % 100;
            if (high) {
                for (int i = 0; i < sub_count; i++) {
                    RECORD(sub_unpadded[i][high] * 100 + sub_padded[i][low]);
                }
            } else {
                for (int i = 0; i < sub_count; i++) {
                    RECORD(sub_unpadded[i][low]);
                }
            }
        }

        input_start = round_start;
        input_length = round_result_count;
        round_start = input_start + input_length;
    }

    printf("Part 1: %lu\n", sum);
}

void day05_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;

    bool has_bksp = false;
    bool has_oct = false;
    size_t app_count = 0;
    uint8_t app[10];
    size_t mul_count = 0;
    uint8_t mul[10];
    size_t div_count = 0;
    uint64_t div[10];
    size_t sub_count = 0;
    uint8_t sub_padded[10][100];
    uint8_t sub_unpadded[10][100];
    uint8_t zero_sub = 0;
    parse_input(input,
                length,
                &has_bksp,
                &has_oct,
                &app_count,
                app,
                &sub_count,
                sub_padded,
                sub_unpadded,
                &zero_sub,
                &mul_count,
                mul,
                &div_count,
                div);
    bool seen[10000] = {0};
    seen[0] = true;

    uint16_t open[10000];
    open[0] = 0;
    size_t open_count = 1;
    uint64_t sum = 0;

    while (open_count > 0) {
        open_count--;
        uint64_t top = open[open_count];

        if (has_bksp) {
            PUSH(top / 10);
        }

        if (has_oct && top < 4096) {
            uint16_t converted = apply_oct(top);
            PUSH(converted);
        }

        if (top < 1000) {
            for (size_t i = 0; i < app_count; i++) {
                PUSH(top * 10 + app[i]);
            }
        }

        for (size_t i = 0; i < mul_count; i++) {
            uint32_t result = top * mul[i];
            if (result > 9999) {
                continue;
            }
            PUSH(result);
        }

        for (size_t i = 0; i < div_count; i++) {
            uint16_t result = (top * div[i]) >> 32;
            PUSH(result);
        }

        uint8_t high = top / 100;
        uint8_t low = top % 100;
        if (high) {
            for (int i = 0; i < sub_count; i++) {
                PUSH(sub_unpadded[i][high] * 100 + sub_padded[i][low]);
            }
        } else {
            for (int i = 0; i < sub_count; i++) {
                PUSH(sub_unpadded[i][low]);
            }
        }
    }

    printf("Part 2: %ld\n", sum);
}
