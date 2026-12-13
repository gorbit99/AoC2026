#pragma once

#include "files.h"
#include "puzzle.h"

void day01_part1(Input *input);

void day01_part2(Input *input);

const static Day day01_def = {
        .name = "Day 1",
        .def =
                (InputDef){
                        .filename = "input/day01.txt",
                        .padding = 64,
                },
        .part1 = day01_part1,
        .part2 = day01_part2,
};
