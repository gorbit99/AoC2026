#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHARAT(x, y)     (input[(y) * (width + 1) + (x)] == '#')
#define ARRAT(arr, x, y) (arr[(y) * width + (x)])

void day03_part1(Input *in) {
    char *input = in->input;
    size_t length = in->length;

    char *newline = strchr(input, '\n');
    size_t width = newline - input;
    size_t height = length / (width + 1);

    uint64_t squares = 0;

    for (size_t y = 0; y < height - 1; y++) {
        for (size_t x = 0; x < width - 1; x++) {
            if (!CHARAT(x, y)) {
                continue;
            }

            for (size_t x2 = x + 1; x2 < width; x2++) {
                size_t s = x2 - x;
                if (!CHARAT(x2, y) || !CHARAT(x2, y + s) || !CHARAT(x, y + s)) {
                    continue;
                }
                squares++;
            }
        }
    }

    printf("Part 1: %lu\n", squares);
}

void day03_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;

    size_t squares = 0;
    char *newline = strchr(input, '\n');
    size_t width = newline - input;
    size_t height = length / (width + 1);

    unsigned char *points;
    unsigned char *row_lengths;

    squares = 0;

    points = malloc(width * height * sizeof(unsigned char));
    row_lengths = malloc(height * sizeof(unsigned char));

    for (unsigned char y = 0; y < height; y++) {
        size_t point_count = 0;
        for (unsigned char x = 0; x < width; x++) {
            if (!CHARAT(x, y)) {
                continue;
            }

            ARRAT(points, point_count, y) = x;
            point_count++;
        }
        row_lengths[y] = point_count;
    }

    for (size_t y = 0; y < height - 1; y++) {
        unsigned char count1 = row_lengths[y];
        for (size_t i = 0; i < count1; i++) {
            unsigned char x = ARRAT(points, i, y);
            if (x == width) {
                break;
            }

            for (size_t y2 = y + 1; y2 < height; y2++) {
                unsigned char dy = y2 - y;
                if (x + dy >= width) {
                    break;
                }

                unsigned char count2 = row_lengths[y2];
                for (size_t j = 0; j < count2; j++) {
                    unsigned char x2 = ARRAT(points, j, y2);
                    if (x2 > x) {
                        break;
                    }
                    unsigned char dx = x - x2;
                    if (y2 + dx >= height) {
                        continue;
                    }

                    squares +=
                            CHARAT(x + dy, y + dx) & CHARAT(x2 + dy, y2 + dx);
                }
            }
        }
    }

    printf("Part 2: %lu\n", squares);
    free(row_lengths);
    free(points);
}
