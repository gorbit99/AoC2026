#pragma once

#include "files.h"
#include "puzzle.h"

void day11_part1(Input *input);

void day11_part2(Input *input);

const static Day day11_def = {
        .name = "Day 11",
        .def =
                (InputDef){
                        .filename = "input/day11.txt",
                        .padding = 0,
                },
        .part1 = day11_part1,
        .part2 = day11_part2,
};
