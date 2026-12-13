#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline void find_size(char *input, size_t *width, size_t *height) {
    char *newline = strchr(input, '\n');
    *width = newline - input;
    *height = 0;
    while (*input) {
        input += *width + 1;
        (*height)++;
    }
}

#define LEFT  0b1000
#define RIGHT 0b0100
#define UP    0b0010
#define DOWN  0b0001

typedef struct {
    size_t width;
    size_t height;
    size_t stride;
    size_t size;
    uint8_t *connections;
    uint8_t *edges;
    uint32_t *end_pairs;
    size_t empty_count;

    uint32_t *worklist;
    size_t worklist_len;
    uint8_t *queued;

    ptrdiff_t neighbour_offsets[0b10000][2];

    bool track_ends;
    bool setup;
} State;

#define EMPTY   0b10000
#define NO_PAIR UINT32_MAX

#define ALLOWED(x)  ((x) & 0x0f)
#define REQUIRED(x) ((x) >> 4)

static inline uint64_t calc_cost(State *state) {
    static const uint64_t costs[EMPTY + 1] = {
            [UP | DOWN] = 2,
            [LEFT | RIGHT] = 3,
            [RIGHT | DOWN] = 5,
            [LEFT | DOWN] = 7,
            [RIGHT | UP] = 11,
            [LEFT | UP] = 13,
    };

    uint64_t cost = 0;
    for (size_t y = 0; y < state->height; y++) {
        uint8_t *row = state->connections + (y + 1) * state->stride;
        for (size_t x = 0; x < state->width; x++) {
            uint64_t pos_factor = y + x * 1000 + 1;
            cost += pos_factor * costs[row[x]];
        }
    }
    return cost;
}

static inline void set_cell(State *state, size_t index, uint8_t constraint);

static inline void push(State *state, size_t index) {
    if (state->setup) {
        return;
    }
    uint8_t add = (state->connections[index] == EMPTY) & !state->queued[index];
    state->worklist[state->worklist_len] = index;
    state->worklist_len += add;
    state->queued[index] |= add;
}

static inline size_t extend_pair_at(State *state, size_t index, size_t origin) {
    if (state->end_pairs[index] == NO_PAIR
        || state->end_pairs[index] == origin) {
        return index;
    }

    set_cell(state, index, REQUIRED(state->edges[index]));

    return state->end_pairs[index];
}

static inline void
        disallow_closing_loops(State *state, size_t pos1, size_t pos2) {
    if (state->empty_count <= 2) {
        return;
    }

    uint8_t dir1 = 0;
    uint8_t dir2 = 0;

    if (pos1 == pos2 - 1) {
        dir1 += RIGHT * (pos1 == pos2 - 1);
        dir2 += LEFT * (pos1 == pos2 - 1);
    } else if (pos1 == pos2 + 1) {
        dir1 += LEFT * (pos1 == pos2 + 1);
        dir2 += RIGHT * (pos1 == pos2 + 1);
    } else if (pos1 == pos2 - state->stride) {
        dir1 += DOWN * (pos1 == pos2 - state->stride);
        dir2 += UP * (pos1 == pos2 - state->stride);
    } else if (pos1 == pos2 + state->stride) {
        dir1 += UP * (pos1 == pos2 + state->stride);
        dir2 += DOWN * (pos1 == pos2 + state->stride);
    } else {
        return;
    }

    state->edges[pos1] &= ~dir1;
    state->edges[pos2] &= ~dir2;
    push(state, pos1);
    push(state, pos2);
}

static inline void update_neighbour(State *state,
                                    size_t index,
                                    uint8_t constraint,
                                    uint8_t dir,
                                    uint8_t opposite) {
    uint8_t connects = (constraint & dir) != 0;
    state->edges[index] |= (opposite << 4) * connects;
    state->edges[index] &= ~(opposite * !connects);
    push(state, index);
}

static inline void set_cell(State *state, size_t index, uint8_t constraint) {
    if (state->connections[index] != EMPTY) {
        return;
    }

    state->empty_count--;
    state->connections[index] = constraint;

    update_neighbour(state, index - 1, constraint, LEFT, RIGHT);
    update_neighbour(state, index + 1, constraint, RIGHT, LEFT);
    update_neighbour(state, index - state->stride, constraint, UP, DOWN);
    update_neighbour(state, index + state->stride, constraint, DOWN, UP);

    if (constraint == 0) {
        return;
    }

    if (!state->track_ends) {
        return;
    }

    size_t neighbours[2] = {
            index + state->neighbour_offsets[constraint][0],
            index + state->neighbour_offsets[constraint][1],
    };

    if (state->connections[neighbours[0]] != EMPTY
        && state->connections[neighbours[1]] != EMPTY) {
        return;
    }

    if (state->connections[neighbours[0]] != EMPTY) {
        neighbours[0] = state->end_pairs[index];
    }
    if (state->connections[neighbours[1]] != EMPTY) {
        neighbours[1] = state->end_pairs[index];
    }

    neighbours[0] = extend_pair_at(state, neighbours[0], index);
    neighbours[1] = extend_pair_at(state, neighbours[1], index);
    state->end_pairs[neighbours[0]] = neighbours[1];
    state->end_pairs[neighbours[1]] = neighbours[0];

    disallow_closing_loops(state, neighbours[0], neighbours[1]);
}

#define CHARAT(x, y) input[(y) * (state->width + 1) + (x)]

static inline void initialize_constraints(State *state, char *input) {
    static const uint8_t CONSTRAINTS[256] = {
            ['-'] = LEFT | RIGHT,
            ['|'] = UP | DOWN,
            ['F'] = RIGHT | DOWN,
            ['7'] = LEFT | DOWN,
            ['L'] = RIGHT | UP,
            ['J'] = LEFT | UP,
            ['.'] = EMPTY,
            ['#'] = 0,
            ['\n'] = 0,
    };

    size_t start = state->stride;
    size_t end = (state->height + 1) * state->stride;

    memset(state->connections, 0, start);
    memset(state->connections + start,
           EMPTY,
           (end - start) * sizeof(*state->connections));
    memset(state->connections + end,
           0,
           (state->size - end) * sizeof(*state->connections));
    memset(state->edges, 0x0f, state->size * sizeof(*state->edges));
    if (state->track_ends) {
        memset(state->end_pairs, 0xff, state->size * sizeof(*state->end_pairs));
    }

    for (size_t x = 0; x < state->width; x++) {
        state->edges[start + x] &= ~UP;
        state->edges[end - state->stride + x] &= ~DOWN;
    }

    state->edges[start] &= ~LEFT;

    uint32_t *cells = state->worklist;
    size_t count = 0;
    for (size_t i = start; i < end; i++) {
        cells[count] = i;
        count += input[i - start] != '.';
    }

    for (size_t i = 0; i < count; i++) {
        size_t k = cells[i];
        set_cell(state, k, CONSTRAINTS[input[k - start]]);
    }
}

static inline State create_state(char *input, bool track_ends) {
    State state;
    find_size(input, &state.width, &state.height);
    state.stride = state.width + 1;
    state.size = (state.width + 1) * (state.height + 2);

    state.connections = malloc(state.size * sizeof(*state.connections));
    state.edges = malloc(state.size * sizeof(*state.edges));
    state.end_pairs =
            track_ends ? malloc(state.size * sizeof(*state.end_pairs)) : NULL;
    state.empty_count = state.stride * state.height;
    state.track_ends = track_ends;
    state.worklist = malloc((state.size + 1) * sizeof(*state.worklist));
    state.worklist_len = 0;
    state.queued = calloc(state.size, sizeof(*state.queued));

    state.neighbour_offsets[LEFT | RIGHT][0] = -1;
    state.neighbour_offsets[LEFT | RIGHT][1] = +1;
    state.neighbour_offsets[UP | DOWN][0] = -state.stride;
    state.neighbour_offsets[UP | DOWN][1] = +state.stride;
    state.neighbour_offsets[RIGHT | DOWN][0] = +state.stride;
    state.neighbour_offsets[RIGHT | DOWN][1] = +1;
    state.neighbour_offsets[LEFT | DOWN][0] = +state.stride;
    state.neighbour_offsets[LEFT | DOWN][1] = -1;
    state.neighbour_offsets[RIGHT | UP][0] = -state.stride;
    state.neighbour_offsets[RIGHT | UP][1] = +1;
    state.neighbour_offsets[LEFT | UP][0] = -state.stride;
    state.neighbour_offsets[LEFT | UP][1] = -1;

    state.setup = true;

    initialize_constraints(&state, input);

    state.setup = false;

    return state;
}

static inline void free_state(State *state) {
    free(state->connections);
    free(state->edges);
    free(state->end_pairs);
    free(state->worklist);
    free(state->queued);
}

static inline void solve(State *state) {
    size_t end = (state->height + 1) * state->stride;
    for (size_t i = state->stride; i < end; i++) {
        push(state, i);
    }

    while (state->worklist_len > 0) {
        size_t i = state->worklist[state->worklist_len - 1];
        state->worklist_len--;

        state->queued[i] = 0;
        if (state->connections[i] != EMPTY) {
            continue;
        }

        uint8_t edge = state->edges[i];
        if (__builtin_popcount(REQUIRED(edge)) == 2) {
            set_cell(state, i, REQUIRED(edge));
        } else if (__builtin_popcount(ALLOWED(edge)) == 2) {
            set_cell(state, i, ALLOWED(edge));
        }
    }
}

static inline void pretty_print(State *state) {
    static const char *CHAR_MAP[EMPTY + 1] = {
            [LEFT | RIGHT] = "─",
            [UP | DOWN] = "│",
            [RIGHT | DOWN] = "┌",
            [LEFT | DOWN] = "┐",
            [RIGHT | UP] = "└",
            [LEFT | UP] = "┘",
            [0] = "#",
            [EMPTY] = ".",
    };

    for (size_t y = 0; y < state->height; y++) {
        uint8_t *row = state->connections + (y + 1) * state->stride;
        for (size_t x = 0; x < state->width; x++) {
            printf("%s", CHAR_MAP[row[x]]);
        }
        printf("\n");
    }
}

void day09_part1(Input *in) {
    State state = create_state(in->input, false);

    solve(&state);

    uint64_t cost = calc_cost(&state);
    printf("Part 1: %lu\n", cost);

    free_state(&state);
}

void day09_part2(Input *in) {
    State state = create_state(in->input, true);

    solve(&state);

    uint64_t cost = calc_cost(&state);
    printf("Part 2: %lu\n", cost);

    free_state(&state);
}
