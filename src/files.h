#pragma once

#include <stddef.h>

typedef struct {
    const char *filename;
    size_t padding;
} InputDef;

typedef struct {
    char *input;
    size_t length;
} Input;

Input read_input(InputDef def);
void free_input(Input *input);
