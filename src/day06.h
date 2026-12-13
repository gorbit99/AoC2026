#pragma once

#include "files.h"
#include "puzzle.h"

void day06_part1(Input *input);

void day06_part2(Input *input);

const static Day day06_def = {
        .name = "Day 6",
        .def =
                (InputDef){
                        .filename = "input/day06.txt",
                        .padding = 512,
                },
        .part1 = day06_part1,
        .part2 = day06_part2,
};
