#pragma once

#include "files.h"
#include "puzzle.h"

void day12_part1(Input *input);

const static Day day12_def = {
        .name = "Day 12",
        .def =
                (InputDef){
                        .filename = "input/day12.txt",
                        .padding = 64,
                },
        .part1 = day12_part1,
        .part2 = NULL,
};
