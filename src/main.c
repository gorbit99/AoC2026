#include "day01.h"
#include "day02.h"
#include "day03.h"
#include "day04.h"
#include "day05.h"
#include "day06.h"
#include "day07.h"
#include "day08.h"
#include "day09.h"
#include "day10.h"
#include "day11.h"
#include "day12.h"
#include "files.h"
#include "puzzle.h"

#include <bits/time.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

double measure_run(void (*run)(Input *), Input *input) {
    struct timespec start;
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    run(input);
    clock_gettime(CLOCK_MONOTONIC, &end);

    return (double)(end.tv_sec - start.tv_sec) * 1e6
           + (end.tv_nsec - start.tv_nsec) / 1e3;
}

int main() {
    Day days[] = {day01_def,
                  day02_def,
                  day03_def,
                  day04_def,
                  day05_def,
                  day06_def,
                  day07_def,
                  day08_def,
                  day09_def,
                  day10_def,
                  day11_def,
                  day12_def};
    size_t day_count = sizeof(days) / sizeof(*days);

    Input inputs[12];
    for (size_t i = 0; i < day_count; i++) {
        inputs[i] = read_input(days[i].def);
    }

    double us_total = 0;

    const char *dashes = "------------------";
    char buf[21];

    for (size_t i = 0; i < day_count; i++) {
        strcpy(buf, dashes);
        memcpy(buf + 7, days[i].name, strlen(days[i].name) * sizeof(char));
        printf("%s\n", buf);
        double part1_us = 0;
        double part2_us = 0;
        if (days[i].part1) {
            part1_us = measure_run(days[i].part1, &inputs[i]);
        }
        if (days[i].part2) {
            part2_us = measure_run(days[i].part2, &inputs[i]);
        }
        if (days[i].part1 && days[i].part2) {
            printf("Took %.1fus for part 1, %.1fus for part2, %.1fus total\n",
                   part1_us,
                   part2_us,
                   part1_us + part2_us);
        } else {
            printf("Took %.1fus\n", part1_us + part2_us);
        }

        printf("\n");

        us_total += part1_us + part2_us;
    }

    printf("%s\n", dashes);
    double ms = us_total / 1000.0f;
    printf("Took %.1fus total (%.1fms) for all %zu days\n",
           us_total,
           ms,
           day_count);

    return 0;
}
