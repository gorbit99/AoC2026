#pragma once

#include "files.h"
#include "puzzle.h"

void day07_part1(Input *input);

void day07_part2(Input *input);

const static Day day07_def = {
        .name = "Day 7",
        .def =
                (InputDef){
                        .filename = "input/day07.txt",
                        .padding = 8,
                },
        .part1 = day07_part1,
        .part2 = day07_part2,
};
