#include "files.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Input read_input(InputDef def) {
    FILE *file = fopen(def.filename, "r");
    fseek(file, 0, SEEK_END);
    size_t length = ftell(file);
    rewind(file);
    char *input = malloc((length + def.padding + 1) * sizeof(*input));
    memset(input + length, 0, (def.padding + 1) * sizeof(*input));
    fread(input, sizeof(char), length, file);
    fclose(file);

    return (Input){.input = input, .length = length};
}

void free_input(Input *input) {
    free(input->input);
}
