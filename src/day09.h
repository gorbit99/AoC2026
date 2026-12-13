#pragma once

#include "files.h"
#include "puzzle.h"

void day09_part1(Input *input);

void day09_part2(Input *input);

const static Day day09_def = {
        .name = "Day 9",
        .def =
                (InputDef){
                        .filename = "input/day09.txt",
                        .padding = 0,
                },
        .part1 = day09_part1,
        .part2 = day09_part2,
};
