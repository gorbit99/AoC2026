#pragma once

#include "files.h"
#include "puzzle.h"

void day03_part1(Input *input);

void day03_part2(Input *input);

const static Day day03_def = {
        .name = "Day 3",
        .def =
                (InputDef){
                        .filename = "input/day03.txt",
                        .padding = 0,
                },
        .part1 = day03_part1,
        .part2 = day03_part2,
};
