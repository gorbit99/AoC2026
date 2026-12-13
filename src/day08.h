#pragma once

#include "files.h"
#include "puzzle.h"

void day08_part1(Input *input);

void day08_part2(Input *input);

const static Day day08_def = {
        .name = "Day 8",
        .def =
                (InputDef){
                        .filename = "input/day08.txt",
                        .padding = 0,
                },
        .part1 = day08_part1,
        .part2 = day08_part2,
};
