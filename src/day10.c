#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROBOTS 16

static inline void find_robots_and_goals(char *region,
                                         size_t width,
                                         size_t height,
                                         size_t *out_robot_count,
                                         size_t *out_robots,
                                         size_t *out_goals) {
    size_t robot_count = 0;
    size_t goal_count = 0;
    for (size_t i = 0; i < (width + 1) * height; i++) {
        out_robots[robot_count] = i;
        out_goals[goal_count] = i;
        goal_count += region[i] == 'S';
        robot_count += region[i] == '@';
    }

    *out_robot_count = robot_count;
}

static inline uint64_t *calc_distances(char *region,
                                       size_t goal_count,
                                       size_t *goals,
                                       size_t width,
                                       size_t height) {
    uint64_t *distances = malloc((width + 1) * height * sizeof(*distances));

    bool *pushed = calloc((width + 1) * height, sizeof(*pushed));
    size_t *open = malloc(width * height * sizeof(*open));
    size_t *write = open;
    size_t *read = open;

    for (size_t i = 0; i < goal_count; i++) {
        *write = goals[i];
        write++;
        pushed[goals[i]] = true;
        distances[goals[i]] = 0;
    }

    const ptrdiff_t offsets[] = {1, -1, width + 1, -(width + 1)};

    while (write != read) {
        size_t pos = *read;
        read++;

        for (size_t i = 0; i < 4; i++) {
            size_t new_pos = pos + offsets[i];
            if (pushed[new_pos] || region[new_pos] == '#') {
                continue;
            }

            distances[new_pos] = distances[pos] + 1;
            pushed[new_pos] = true;
            *write = new_pos;
            write++;
        }
    }

    free(open);
    free(pushed);

    return distances;
}

static inline char *next_region(char *input,
                                char **out_region,
                                size_t *out_width,
                                size_t *out_height) {
    char *newline = strchr(input, '\n');
    size_t width = newline - input;
    char *region = input;
    size_t height = 0;
    while (*input && *input != '\n') {
        input += width + 1;
        height++;
    }

    input += *input == '\n';
    *out_region = region;
    *out_width = width;
    *out_height = height;
    return input;
}

void day10_part1(Input *in) {
    char *input = in->input;

    uint64_t total = 1;
    while (*input) {
        char *region;
        size_t width;
        size_t height;
        input = next_region(input, &region, &width, &height);

        size_t robots[MAX_ROBOTS + 1];
        size_t goals[MAX_ROBOTS + 1];
        size_t robot_count;
        find_robots_and_goals(region,
                              width,
                              height,
                              &robot_count,
                              robots,
                              goals);

        uint64_t *distances =
                calc_distances(region, robot_count, goals, width, height);

        uint64_t total_distance = 0;
        for (size_t i = 0; i < robot_count; i++) {
            total_distance += distances[robots[i]];
        }

        total *= total_distance;

        free(distances);
    }

    printf("Part 1: %lu\n", total);
}

typedef uint64_t State;

typedef struct {
    State state;
    uint32_t steps;
} Entry;

typedef struct {
    Entry *entries;
    size_t count;
    size_t capacity;
} Bucket;

static inline void bucket_push(Bucket *bucket, State state, uint32_t steps) {
    if (bucket->count == bucket->capacity) {
        bucket->capacity = bucket->capacity == 0 ? 64 : bucket->capacity * 2;
        bucket->entries = realloc(bucket->entries,
                                  bucket->capacity * sizeof(*bucket->entries));
    }
    bucket->entries[bucket->count] = (Entry){.state = state, .steps = steps};
    bucket->count++;
}

typedef struct {
    State *states;
    uint32_t *steps;
    size_t capacity;
    size_t count;
} Seen;

#define NOT_SEEN UINT32_MAX

static inline size_t hash_state(State state) {
    state ^= state >> 33;
    state *= 0xff51afd7ed558ccdULL;
    state ^= state >> 33;
    return state;
}

static inline void seen_init(Seen *seen, size_t capacity) {
    seen->capacity = capacity;
    seen->count = 0;
    seen->states = malloc(capacity * sizeof(*seen->states));
    seen->steps = malloc(capacity * sizeof(*seen->steps));
    memset(seen->steps, 0xff, capacity * sizeof(*seen->steps));
}

static inline size_t seen_slot(Seen *seen, State state) {
    size_t index_mask = seen->capacity - 1;
    size_t slot = hash_state(state) & index_mask;
    while (seen->steps[slot] != NOT_SEEN && seen->states[slot] != state) {
        slot = (slot + 1) & index_mask;
    }
    return slot;
}

static inline uint32_t seen_steps(Seen *seen, State state) {
    return seen->steps[seen_slot(seen, state)];
}

static inline bool seen_improve(Seen *seen, State state, uint32_t steps);

static inline void seen_grow(Seen *seen) {
    Seen old = *seen;
    seen_init(seen, old.capacity * 2);
    for (size_t slot = 0; slot < old.capacity; slot++) {
        if (old.steps[slot] != NOT_SEEN) {
            seen_improve(seen, old.states[slot], old.steps[slot]);
        }
    }
    free(old.steps);
    free(old.states);
}

static inline bool seen_improve(Seen *seen, State state, uint32_t steps) {
    if ((seen->count + 1) * 2 > seen->capacity) {
        seen_grow(seen);
    }

    size_t slot = seen_slot(seen, state);
    if (seen->steps[slot] != NOT_SEEN && seen->steps[slot] <= steps) {
        return false;
    }

    if (seen->steps[slot] == NOT_SEEN) {
        seen->states[slot] = state;
        seen->count++;
    }

    seen->steps[slot] = steps;
    return true;
}

typedef struct {
    size_t robot_count;
    uint32_t shift[MAX_ROBOTS];
    uint64_t mask[MAX_ROBOTS];
    size_t cell_count[MAX_ROBOTS];
    uint16_t (*next[MAX_ROBOTS])[4];
    uint16_t *dist[MAX_ROBOTS];
    uint16_t *parent[MAX_ROBOTS];
    uint8_t *dir[MAX_ROBOTS];

    uint16_t *scs[MAX_ROBOTS][MAX_ROBOTS];
} MazeTree;

static inline uint16_t robot_cell(MazeTree *tree, State state, size_t robot) {
    return (state >> tree->shift[robot]) & tree->mask[robot];
}

static inline void build_tree(MazeTree *tree,
                              char *region,
                              size_t width,
                              size_t height,
                              size_t robot_count,
                              size_t *robots,
                              uint64_t *distances) {
    size_t grid_size = (width + 1) * height;
    const ptrdiff_t offsets[] = {1, -1, width + 1, -(width + 1)};
    uint16_t *cell_number = malloc(grid_size * sizeof(*cell_number));
    size_t *grid_position = malloc(grid_size * sizeof(*grid_position));

    tree->robot_count = robot_count;
    uint32_t total_bits = 0;

    for (size_t r = 0; r < robot_count; r++) {
        memset(cell_number, 0xff, grid_size * sizeof(*cell_number));
        size_t n = 0;
        grid_position[n] = robots[r];
        cell_number[robots[r]] = n;
        n++;
        for (size_t queue = 0; queue < n; queue++) {
            for (size_t dir = 0; dir < 4; dir++) {
                size_t pos = grid_position[queue] + offsets[dir];
                if (region[pos] == '#' || cell_number[pos] != UINT16_MAX) {
                    continue;
                }

                cell_number[pos] = n;
                grid_position[n] = pos;
                n++;
            }
        }

        uint32_t bits = n > 1 ? 64 - __builtin_clzll(n - 1) : 1;
        tree->shift[r] = total_bits;
        tree->mask[r] = (1ull << bits) - 1;
        total_bits += bits;

        tree->cell_count[r] = n;
        tree->next[r] = malloc(n * sizeof(*tree->next[r]));
        tree->dist[r] = malloc(n * sizeof(*tree->dist[r]));
        tree->parent[r] = malloc(n * sizeof(*tree->parent[r]));
        tree->dir[r] = malloc(n * sizeof(*tree->dir[r]));

        for (size_t c = 0; c < n; c++) {
            size_t pos = grid_position[c];
            tree->dist[r][c] = distances[pos];
            tree->parent[r][c] = c;

            for (size_t dir = 0; dir < 4; dir++) {
                size_t neighbour = pos + offsets[dir];
                if (region[neighbour] == '#') {
                    tree->next[r][c][dir] = c;
                    continue;
                }
                tree->next[r][c][dir] = cell_number[neighbour];

                if (distances[neighbour] + 1 == distances[pos]) {
                    tree->parent[r][c] = cell_number[neighbour];
                    tree->dir[r][c] = dir;
                }
            }
        }
    }

    for (size_t a = 0; a < robot_count - 1; a++) {
        for (size_t b = a + 1; b < robot_count; b++) {
            tree->scs[a][b] = calloc(tree->cell_count[a] * tree->cell_count[b],
                                     sizeof(*tree->scs[a][b]));
        }
    }

    free(cell_number);
    free(grid_position);
}

static inline void tree_free(MazeTree *tree) {
    for (size_t r = 0; r < tree->robot_count; r++) {
        free(tree->next[r]);
        free(tree->dist[r]);
        free(tree->parent[r]);
        free(tree->dir[r]);

        for (size_t b = r + 1; b < tree->robot_count; b++) {
            free(tree->scs[r][b]);
        }
    }
}

static inline uint16_t
        scs(MazeTree *tree, size_t a, size_t b, uint16_t ca, uint16_t cb) {
    uint16_t *memo = &tree->scs[a][b][ca * tree->cell_count[b] + cb];

    if (*memo != 0) {
        return *memo - 1;
    }

    uint16_t length;
    if (tree->dist[a][ca] == 0) {
        length = tree->dist[b][cb];
    } else if (tree->dist[b][cb] == 0) {
        length = tree->dist[a][ca];
    } else if (tree->dir[a][ca] == tree->dir[b][cb]) {
        length = 1 + scs(tree, a, b, tree->parent[a][ca], tree->parent[b][cb]);
    } else {
        uint16_t a_first = scs(tree, a, b, tree->parent[a][ca], cb);
        uint16_t b_first = scs(tree, a, b, ca, tree->parent[b][cb]);
        length = 1 + (a_first < b_first ? a_first : b_first);
    }

    *memo = length + 1;
    return length;
}

static inline uint32_t lower_bound(MazeTree *tree, State state) {
    uint16_t cells[MAX_ROBOTS];
    for (size_t r = 0; r < tree->robot_count; r++) {
        cells[r] = robot_cell(tree, state, r);
    }

    if (tree->robot_count == 1) {
        return tree->dist[0][cells[0]];
    }

    uint32_t max = 0;
    for (size_t a = 0; a < tree->robot_count - 1; a++) {
        for (size_t b = a + 1; b < tree->robot_count; b++) {
            uint16_t stored =
                    tree->scs[a][b][cells[a] * tree->cell_count[b] + cells[b]];
            uint16_t length = stored != 0 ? stored - 1
                                          : scs(tree, a, b, cells[a], cells[b]);
            if (length > max) {
                max = length;
            }
        }
    }
    return max;
}

#define MAX_ESTIMATE (1 << 16)

static inline uint64_t solve_region(char *region, size_t width, size_t height) {
    size_t robots[MAX_ROBOTS + 1];
    size_t goals[MAX_ROBOTS + 1];
    size_t robot_count;
    Bucket buckets[MAX_ESTIMATE] = {0};
    find_robots_and_goals(region, width, height, &robot_count, robots, goals);

    uint64_t *distances =
            calc_distances(region, robot_count, goals, width, height);
    MazeTree tree = {0};
    build_tree(&tree, region, width, height, robot_count, robots, distances);
    free(distances);

    State start = 0;
    Seen seen;
    seen_init(&seen, 1 << 16);
    seen_improve(&seen, start, 0);

    size_t estimate = lower_bound(&tree, start);
    size_t lowest_used = estimate;
    size_t higest_used = estimate;
    bucket_push(&buckets[estimate], start, 0);

    uint64_t result = UINT64_MAX;
    while (true) {
        while (estimate <= higest_used && buckets[estimate].count == 0) {
            estimate++;
        }

        if (estimate > higest_used) {
            break;
        }

        Bucket *bucket = &buckets[estimate];
        bucket->count--;
        Entry current = bucket->entries[bucket->count];

        if (current.steps > seen_steps(&seen, current.state)) {
            continue;
        }

        if (estimate == current.steps) {
            result = current.steps;
            break;
        }

        uint32_t next_steps = current.steps + 1;
        for (size_t dir = 0; dir < 4; dir++) {
            State next = 0;
            for (size_t r = 0; r < tree.robot_count; r++) {
                uint16_t cell = robot_cell(&tree, current.state, r);
                next |= (State)tree.next[r][cell][dir] << tree.shift[r];
            }

            if (next == current.state) {
                continue;
            }

            if (!seen_improve(&seen, next, next_steps)) {
                continue;
            }

            size_t next_estimate = next_steps + lower_bound(&tree, next);
            if (next_estimate > higest_used) {
                higest_used = next_estimate;
            }
            bucket_push(&buckets[next_estimate], next, next_steps);
        }
    }

    for (size_t i = lowest_used; i <= higest_used; i++) {
        buckets[i].count = 0;
        buckets[i].capacity = 0;
        free(buckets[i].entries);
        buckets[i].entries = NULL;
    }

    free(seen.states);
    free(seen.steps);
    tree_free(&tree);

    return result;
}

void day10_part2(Input *in) {
    char *input = in->input;

    uint64_t total = 1;

    while (*input) {
        char *region;
        size_t width;
        size_t height;
        input = next_region(input, &region, &width, &height);

        total *= solve_region(region, width, height);
    }

    printf("Part 2: %lu\n", total);
}
