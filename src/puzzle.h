#pragma once

#include "files.h"

typedef struct {
    const char *name;
    InputDef def;
    void (*part1)(Input *);
    void (*part2)(Input *);
} Day;
