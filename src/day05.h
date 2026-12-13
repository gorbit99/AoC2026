#pragma once

#include "files.h"
#include "puzzle.h"

void day05_part1(Input *input);

void day05_part2(Input *input);

const static Day day05_def = {
        .name = "Day 5",
        .def =
                (InputDef){
                        .filename = "input/day05.txt",
                        .padding = 0,
                },
        .part1 = day05_part1,
        .part2 = day05_part2,
};
