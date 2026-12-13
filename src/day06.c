#include "files.h"

#include <assert.h>
#include <immintrin.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NODE 0x2026

#define GRIDAT(x, y) grid[(y) * width + (x)]

uint16_t parse_bcd(char *start, size_t number_length) {
    uint64_t data;
    memcpy(&data, start, sizeof(data));
    data <<= (8 - number_length) * 8;
    return _pext_u64(__builtin_bswap64(data), 0xf0f0f0full);
}

void parse_input(char *input,
                 size_t length,
                 size_t *out_width,
                 uint8_t neighbour_counts[MAX_NODE + 1],
                 uint16_t neighbours[MAX_NODE + 1][4]) {
    __m512i zeros = _mm512_set1_epi8('0');

    size_t number_start = 0;
    uint16_t node = 0;
    size_t delim_count = 0;
    size_t lines = 0;
    size_t row_node_count = 0;
    bool next_is_node = true;
    for (size_t pos = 0; pos < length; pos += 64) {
        __m512i chunk = _mm512_loadu_si512(input + pos);
        uint64_t delimiters = _mm512_cmplt_epi8_mask(chunk, zeros);

        if (length - pos < 64) {
            delimiters &= (1ull << (length - pos)) - 1;
        }

        delim_count += __builtin_popcountll(delimiters);

        while (delimiters) {
            size_t delim_pos = pos + __builtin_ctzll(delimiters);
            delimiters &= delimiters - 1;

            char delimiter = input[delim_pos];
            if (delimiter == '\0') {
                break;
            }

            uint64_t number =
                    parse_bcd(input + number_start, delim_pos - number_start);

            if (next_is_node) {
                neighbour_counts[node] = row_node_count;

                node = number;
                row_node_count = neighbour_counts[node];
                lines++;
            } else {
                neighbours[node][row_node_count] = number;
                row_node_count++;
                neighbours[number][neighbour_counts[number]] = node;
                neighbour_counts[number]++;
            }

            next_is_node = delimiter == '\n';
            number_start = delim_pos + 1;
        }
    }

    neighbour_counts[node] = row_node_count;

    size_t edges = delim_count - lines;
    *out_width = (1 + (size_t)sqrt(1 + 2 * edges)) / 2;
}

void day06_part1(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    size_t width;
    uint8_t neighbour_counts[MAX_NODE + 1] = {0};
    uint16_t neighbours[MAX_NODE + 1][4];

    parse_input(input, length, &width, neighbour_counts, neighbours);

    uint16_t grid[MAX_NODE];

    bool used[MAX_NODE + 1] = {0};

    uint16_t first_corner;
    for (size_t i = 1; i <= MAX_NODE; i++) {
        if (neighbour_counts[i] == 2) {
            first_corner = i;
            break;
        }
    }

    used[first_corner] = true;
    GRIDAT(0, 0) = first_corner;
    for (size_t x = 1; x < width; x++) {
        uint16_t prev = GRIDAT(x - 1, 0);
        for (uint8_t n = 0; n < neighbour_counts[prev]; n++) {
            uint16_t neighbour = neighbours[prev][n];
            if (neighbour_counts[neighbour] == 4 || used[neighbour]) {
                continue;
            }

            used[neighbour] = true;
            GRIDAT(x, 0) = neighbour;
            break;
        }
    }

    for (size_t y = 1; y <= width / 2; y++) {
        for (size_t x = y; x < width - y; x++) {
            uint16_t prev = GRIDAT(x, y - 1);
            for (uint8_t n = 0; n < neighbour_counts[prev]; n++) {
                uint16_t neighbour = neighbours[prev][n];
                if (used[neighbour]) {
                    continue;
                }

                used[neighbour] = true;
                GRIDAT(x, y) = neighbour;
                break;
            }
        }
    }

    uint16_t center = GRIDAT(width / 2, width / 2);
    uint16_t result = (center & 0x000f) + ((center & 0x00f0) >> 4) * 10
                      + ((center & 0x0f00) >> 8) * 100 + (center >> 12) * 1000;

    printf("Part 1: %u\n", result);
}

void day06_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    size_t width;
    uint8_t neighbour_counts[MAX_NODE + 1] = {0};
    uint16_t neighbours[MAX_NODE + 1][4];

    parse_input(input, length, &width, neighbour_counts, neighbours);

    uint16_t grid[MAX_NODE];

    bool used[MAX_NODE + 1] = {0};

    uint16_t first_corner;
    for (size_t i = 1; i <= MAX_NODE; i++) {
        if (neighbour_counts[i] == 2) {
            first_corner = i;
            break;
        }
    }

    int point1_x;
    int point1_y;
    int point2_x;
    int point2_y;
    int point2026_x;
    int point2026_y;
    uint8_t placed = 0;

    used[first_corner] = true;
    GRIDAT(0, 0) = first_corner;
    for (size_t x = 1; x < width; x++) {
        uint16_t prev = GRIDAT(x - 1, 0);
        for (uint8_t n = 0; n < neighbour_counts[prev]; n++) {
            uint16_t neighbour = neighbours[prev][n];
            if (neighbour_counts[neighbour] == 4 || used[neighbour]) {
                continue;
            }

            used[neighbour] = true;
            GRIDAT(x, 0) = neighbour;

            if (neighbour == 0x0001) {
                point1_x = x;
                point1_y = 0;
                placed |= 0x1;
            }
            if (neighbour == 0x0002) {
                point2_x = x;
                point2_y = 0;
                placed |= 0x2;
            }
            if (neighbour == 0x2026) {
                point2026_x = x;
                point2026_y = 0;
                placed |= 0x4;
            }
            break;
        }
    }

    for (size_t y = 1; y < width && placed != 0x7; y++) {
        for (size_t x = 0; x < width && placed != 0x7; x++) {
            uint16_t prev = GRIDAT(x, y - 1);
            for (uint8_t n = 0; n < neighbour_counts[prev]; n++) {
                uint16_t neighbour = neighbours[prev][n];
                if (used[neighbour]) {
                    continue;
                }

                used[neighbour] = true;
                GRIDAT(x, y) = neighbour;

                if (neighbour == 0x0001) {
                    point1_x = x;
                    point1_y = y;
                    placed |= 0x1;
                }
                if (neighbour == 0x0002) {
                    point2_x = x;
                    point2_y = y;
                    placed |= 0x2;
                }
                if (neighbour == 0x2026) {
                    point2026_x = x;
                    point2026_y = y;
                    placed |= 0x4;
                }

                break;
            }
        }
    }

    uint16_t real1_x = 47;
    uint16_t real1_y = 30;
    uint16_t real2_x = 29;
    uint16_t real2_y = 59;

    int dx = point2_x - point1_x;
    int dy = point2_y - point1_y;
    int real_dx = real2_x - real1_x;
    int real_dy = real2_y - real1_y;

    if (abs(dx) != abs(real_dx)) {
        int temp = point1_x;
        point1_x = point1_y;
        point1_y = temp;

        temp = point2_x;
        point2_x = point2_y;
        point2_y = temp;

        temp = point2026_x;
        point2026_x = point2026_y;
        point2026_y = temp;

        temp = dx;
        dx = dy;
        dy = temp;
    }

    point1_x *= real_dx / dx;
    point1_y *= real_dy / dy;
    point2_x *= real_dx / dx;
    point2_y *= real_dy / dy;
    point2026_x *= real_dx / dx;
    point2026_y *= real_dy / dy;

    int x_coord = real1_x + (point2026_x - point1_x);
    int y_coord = real1_y + (point2026_y - point1_y);

    printf("Part 2: %d,%d\n", x_coord, y_coord);
}
