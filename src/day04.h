#pragma once

#include "files.h"
#include "puzzle.h"

void day04_part1(Input *input);

void day04_part2(Input *input);

const static Day day04_def = {
        .name = "Day 4",
        .def =
                (InputDef){
                        .filename = "input/day04.txt",
                        .padding = 64,
                },
        .part1 = day04_part1,
        .part2 = day04_part2,
};
