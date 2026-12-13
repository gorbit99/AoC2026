#pragma once

#include "files.h"
#include "puzzle.h"

void day10_part1(Input *input);

void day10_part2(Input *input);

const static Day day10_def = {
        .name = "Day 10",
        .def =
                (InputDef){
                        .filename = "input/day10.txt",
                        .padding = 64,
                },
        .part1 = day10_part1,
        .part2 = day10_part2,
};
