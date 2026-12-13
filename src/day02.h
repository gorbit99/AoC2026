#pragma once

#include "files.h"
#include "puzzle.h"

void day02_part1(Input *input);

void day02_part2(Input *input);

const static Day day02_def = {
        .name = "Day 2",
        .def =
                (InputDef){
                        .filename = "input/day02.txt",
                        .padding = 64,
                },
        .part1 = day02_part1,
        .part2 = day02_part2,
};
