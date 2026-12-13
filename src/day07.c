#include "files.h"

#include <assert.h>
#include <immintrin.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_TABLE_BITS 13
#define NAME_TABLE_SIZE (1 << 13)

#define MAX_EQUATIONS 2048
#define MAX_VARIABLES 2048

#define MAX_USES 8092

#define MAX_TERMS 16

typedef struct {
    size_t term_count;
    bool is_active;
    uint32_t variables[MAX_TERMS];
    double coefficients[MAX_TERMS];
    double rhs_x;
    double rhs_y;
} Equation;

typedef struct Use {
    uint32_t equation_id;
    size_t next;
} Use;

typedef struct {
    size_t variable_count;

    uint32_t name_table_keys[NAME_TABLE_SIZE];
    uint32_t name_table_values[NAME_TABLE_SIZE];

    size_t equation_count;
    Equation equations[MAX_EQUATIONS];

    size_t first_use[MAX_VARIABLES];
    size_t use_count[MAX_VARIABLES];

    size_t uses_used;
    Use uses[MAX_USES];
} State;

static inline uint32_t pack_variable_name(const char *start, size_t length) {
    uint64_t data;
    memcpy(&data, start, sizeof(data));
    uint64_t mask = (1ull << (length * 8)) - 1;
    return _pext_u64(data & mask, 0x1f1f1f1f1f1f1f1full);
}

static inline uint32_t
        get_variable_index(const char *start, size_t length, State *state) {
    uint32_t packed = pack_variable_name(start, length);

    uint32_t slot = (packed * 2654435761u) >> (32 - NAME_TABLE_BITS);
    while (state->name_table_keys[slot]) {
        if (state->name_table_keys[slot] == packed) {
            return state->name_table_values[slot];
        }
        slot = (slot + 1) % NAME_TABLE_SIZE;
    }
    state->name_table_keys[slot] = packed;
    state->name_table_values[slot] = state->variable_count;
    state->first_use[state->variable_count] = SIZE_MAX;
    state->variable_count++;
    return state->name_table_values[slot];
}

static inline uint32_t parse_variable(char **input, State *state) {
    uint64_t word;
    memcpy(&word, *input, sizeof(word));
    uint64_t not_letter_mask = ~word & 0x4040404040404040ull;
    int word_length = _tzcnt_u64(not_letter_mask) / 8;
    uint32_t variable_index = get_variable_index(*input, word_length, state);
    *input += word_length;
    return variable_index;
}

static inline int32_t parse_number(char **input) {
    int32_t sign = **input == '-' ? -1 : 1;
    *input += (**input == '-' || **input == '+');
    int32_t value = 0;
    while (**input >= '0' && **input <= '9') {
        value = value * 10 + **input - '0';
        (*input)++;
    }
    return value * sign;
}

static inline void register_using_equation(uint32_t variable_id,
                                           size_t equation_index,
                                           State *state) {
    Use *use = &state->uses[state->uses_used];
    use->next = state->first_use[variable_id];
    use->equation_id = equation_index;
    state->first_use[variable_id] = state->uses_used;
    state->uses_used++;
    state->use_count[variable_id]++;
}

static inline void init_equation(Equation *equation) {
    equation->is_active = true;
    equation->term_count = 0;
    equation->rhs_x = 0;
    equation->rhs_y = 0;
}

static inline void equation_add_term(Equation *eq,
                                     uint32_t variable_id,
                                     double coefficient) {
    eq->variables[eq->term_count] = variable_id;
    eq->coefficients[eq->term_count] = coefficient;
    eq->term_count++;
}

static inline double equation_coefficient_of(Equation *eq,
                                             uint32_t variable_id) {
    for (size_t i = 0; i < eq->term_count; i++) {
        if (eq->variables[i] != variable_id) {
            continue;
        }

        return eq->coefficients[i];
    }

    return 0;
}

static inline void equation_subtract_scaled(Equation *eq,
                                            size_t equation_index,
                                            Equation *pivot,
                                            double scale,
                                            State *state) {
    for (size_t i = 0; i < pivot->term_count; i++) {
        uint32_t variable = pivot->variables[i];

        double change = scale * pivot->coefficients[i];

        size_t variable_index = 0;
        while (variable_index < eq->term_count
               && eq->variables[variable_index] != variable) {
            variable_index++;
        }

        if (variable_index < eq->term_count) {
            eq->coefficients[variable_index] -= change;
            continue;
        }

        equation_add_term(eq, variable, -change);
        register_using_equation(variable, equation_index, state);
    }

    eq->rhs_x -= scale * pivot->rhs_x;
    eq->rhs_y -= scale * pivot->rhs_y;

    size_t kept = 0;
    for (size_t i = 0; i < eq->term_count; i++) {
        if (fabs(eq->coefficients[i]) > 0.001) {
            eq->variables[kept] = eq->variables[i];
            eq->coefficients[kept] = eq->coefficients[i];
            kept++;
        }
    }
    eq->term_count = kept;
}

static inline bool equation_solves_target(Equation *eq,
                                          uint32_t target,
                                          int32_t *out_x,
                                          int32_t *out_y) {
    if (eq->term_count != 1 || eq->variables[0] != target) {
        return false;
    }

    *out_x = (int)lround(eq->rhs_x / eq->coefficients[0]);
    *out_y = (int)lround(eq->rhs_y / eq->coefficients[0]);
    return true;
}

void parse_input_07(char *input, State *state) {
    while (*input) {
        uint32_t variable_index = parse_variable(&input, state);

        Equation *equation = &state->equations[state->equation_count];
        init_equation(equation);

        equation_add_term(equation, variable_index, 1);
        register_using_equation(variable_index, state->equation_count, state);

        input += strlen(" is ");
        if (*input == 'a') { // A is at X,Y
            input += strlen("at ");
            int32_t x = parse_number(&input);
            input += 1;
            int32_t y = parse_number(&input);

            equation->rhs_x = x;
            equation->rhs_y = y;
        } else if (*input == 'b') { // A is between B and C
            input += strlen("between ");
            uint32_t param1_index = parse_variable(&input, state);
            input += strlen(" and ");
            uint32_t param2_index = parse_variable(&input, state);

            equation_add_term(equation, param1_index, -0.5);
            equation_add_term(equation, param2_index, -0.5);

            register_using_equation(param1_index, state->equation_count, state);
            register_using_equation(param2_index, state->equation_count, state);
        } else { // A is X,Y from B
            int32_t x = parse_number(&input);
            input += 1;
            int32_t y = parse_number(&input);

            input += strlen(" from ");

            uint32_t param_index = parse_variable(&input, state);

            equation_add_term(equation, param_index, -1);
            equation->rhs_x = x;
            equation->rhs_y = y;

            register_using_equation(param_index, state->equation_count, state);
        }

        state->equation_count++;

        input++;
    }
}

void find_point(char *input,
                const char *point,
                int32_t *out_x,
                int32_t *out_y) {
    State state = {
            .variable_count = 0,
            .name_table_keys = {0},
            .name_table_values = {0},

            .equation_count = 0,

            .uses_used = 0,
    };

    parse_input_07(input, &state);

    uint32_t target = get_variable_index(point, strlen(point), &state);

    bool found = false;
    for (size_t eq = 0; eq < state.equation_count; eq++) {
        Equation *pivot = &state.equations[eq];
        if (!pivot->is_active) {
            continue;
        }

        pivot->is_active = false;

        size_t pivot_variable;
        uint32_t min_uses = UINT32_MAX;
        double pivot_coefficient;
        for (size_t i = 0; i < pivot->term_count; i++) {
            uint32_t variable = pivot->variables[i];
            if (variable != target && state.use_count[variable] < min_uses) {
                min_uses = state.use_count[variable];
                pivot_variable = variable;
                pivot_coefficient = pivot->coefficients[i];
            }
        }

        for (size_t use = state.first_use[pivot_variable]; use != SIZE_MAX;
             use = state.uses[use].next) {
            size_t other_index = state.uses[use].equation_id;
            Equation *other = &state.equations[other_index];

            if (!other->is_active) {
                continue;
            }

            double other_coefficient =
                    equation_coefficient_of(other, pivot_variable);
            if (other_coefficient == 0) {
                continue;
            }

            equation_subtract_scaled(other,
                                     other_index,
                                     pivot,
                                     other_coefficient / pivot_coefficient,
                                     &state);

            if (other->term_count == 0) {
                other->is_active = false;
                continue;
            }

            if (equation_solves_target(other, target, out_x, out_y)) {
                found = true;
                break;
            }
        }

        if (found) {
            break;
        }
    }
}

void day07_part1(Input *in) {
    char *input = in->input;
    int32_t x;
    int32_t y;
    find_point(input, "SHOVEL", &x, &y);

    printf("Part 1: %d,%d\n", x, y);
}

void day07_part2(Input *in) {
    char *input = in->input;
    int32_t x;
    int32_t y;
    find_point(input, "X", &x, &y);

    printf("Part 2: %d,%d\n", x, y);
}
