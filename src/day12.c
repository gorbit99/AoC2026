#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_ROOM_COUNT (26 + 26 + 10)
#define MAX_ROOM_SIZE  32

#define RECURSIVE 0
#define MUNDANE   1

void gen_id_map(uint8_t map[256]) {
    for (size_t i = 0; i < 10; i++) {
        map['0' + i] = i;
    }
    for (size_t i = 0; i < 26; i++) {
        map['A' + i] = i + 10;
        map['a' + i] = i + 26 + 10;
    }
}

void parse_input_12(
        char *input,
        uint8_t rooms[MAX_ROOM_COUNT][2][MAX_ROOM_SIZE * MAX_ROOM_SIZE],
        uint8_t used_ids[MAX_ROOM_COUNT],
        uint8_t *id_map,
        size_t *out_room_size,
        size_t *out_room_count) {
    size_t room_size = 0;
    size_t room_count = 0;
    while (*input) {
        input += strlen("Room \"");
        uint8_t id = id_map[*input];
        input += strlen("c\":\n\n");

        if (room_size == 0) {
            char *newline = strchr(input, '\n');
            room_size = newline - input;
        }

        for (size_t i = 0; i < room_size * room_size; i++) {
            input += *input == '\n';
            rooms[id][RECURSIVE][i] = id_map[*input];
            input++;
        }
        input += 1;

        for (size_t i = 0; i < room_size * room_size; i++) {
            input += *input == '\n';
            rooms[id][MUNDANE][i] = *input;
            input++;
        }

        while (*input == '\n')
            input++;

        used_ids[room_count] = id;
        room_count++;
    }
    *out_room_size = room_size;
    *out_room_count = room_count;
}

typedef enum {
    LEFT = 0,
    UP,
    RIGHT,
    DOWN,
    DIR_MAX,
} Direction;

static const char *DIR_TO_STR[] = {
        "LEFT",
        "UP",
        "RIGHT",
        "DOWN",
};

Direction dir_opposite(Direction dir) {
    return (dir + 2) % DIR_MAX;
}

size_t pos_offset(size_t pos, Direction dir, size_t room_size) {
    switch (dir) {
    case LEFT:
        return pos - 1;
    case RIGHT:
        return pos + 1;
    case UP:
        return pos - room_size;
    case DOWN:
        return pos + room_size;
    default:
        assert(false);
    }
}

#define POS_TO_INDEX(x, y, room_size) ((y) * (room_size) + (x))

size_t dir_to_mid_edge(Direction dir, size_t room_size) {
    switch (dir) {
    case LEFT:
        return POS_TO_INDEX(0, room_size / 2, room_size);
    case RIGHT:
        return POS_TO_INDEX(room_size - 1, room_size / 2, room_size);
    case UP:
        return POS_TO_INDEX(room_size / 2, 0, room_size);
    case DOWN:
        return POS_TO_INDEX(room_size / 2, room_size - 1, room_size);
    default:
        assert(false);
    }
}

Direction pos_to_dir(size_t pos, size_t room_size) {
    if (pos % room_size == 0) {
        return LEFT;
    }
    if (pos % room_size == room_size - 1) {
        return RIGHT;
    }
    if (pos / room_size == 0) {
        return UP;
    }
    if (pos / room_size == room_size - 1) {
        return DOWN;
    }
    assert(false);
}

static bool conn[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX] = {false};

#define MAX_PATH (DIR_MAX * MAX_ROOM_SIZE * MAX_ROOM_SIZE)

typedef struct {
    uint16_t len;
    uint16_t cells[MAX_PATH];
} Path;
static Path paths[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX];

static bool mid_edge_lut[MAX_ROOM_SIZE * MAX_ROOM_SIZE] = {false};

void solve_mundane_from(uint8_t *room,
                        size_t room_size,
                        Direction from,
                        int64_t results[DIR_MAX][DIR_MAX]) {
    bool seen[MAX_ROOM_SIZE * MAX_ROOM_SIZE] = {0};
    for (size_t i = 0; i < room_size * room_size; i++) {
        seen[i] = room[i] == '#';
    }

    size_t start = dir_to_mid_edge(from, room_size);
    seen[start] = true;

    size_t open[MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    int64_t open_distance[MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    open[0] = start;
    open_distance[0] = 0;
    size_t open_count = 1;
    size_t open_pos = 0;
    while (open_count > open_pos) {
        size_t pos = open[open_pos];
        int64_t steps = open_distance[open_pos];
        open_pos++;

        if (mid_edge_lut[pos] && pos != start) {
            Direction dir = pos_to_dir(pos, room_size);
            results[from][dir] = steps;
            results[dir][from] = steps;
            continue;
        }

        for (Direction dir = 0; dir < DIR_MAX; dir++) {
            if (pos == start && dir == from) {
                continue;
            }
            size_t new_pos = pos_offset(pos, dir, room_size);

            if (seen[new_pos]) {
                continue;
            }

            seen[new_pos] = true;

            open[open_count] = new_pos;
            open_distance[open_count] = steps + 1;
            open_count++;
        }
    }
}

void solve_mundane(uint8_t *room,
                   size_t room_size,
                   int64_t results[DIR_MAX][DIR_MAX]) {
    solve_mundane_from(room, room_size, LEFT, results);
    solve_mundane_from(room, room_size, UP, results);
    solve_mundane_from(room, room_size, DOWN, results);
}

void solve_recursive_from(uint8_t *room,
                          size_t room_size,
                          Direction from,
                          int64_t distances[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX],
                          int64_t results[DIR_MAX][DIR_MAX],
                          Path room_paths[DIR_MAX][DIR_MAX]) {
    bool seen[MAX_ROOM_SIZE * MAX_ROOM_SIZE][DIR_MAX] = {0};

    uint32_t parent[MAX_PATH];

    size_t start = dir_to_mid_edge(from, room_size);

    uint32_t start_state = start * DIR_MAX + dir_opposite(from);

    size_t open[4 * DIR_MAX * MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    Direction open_dir[4 * DIR_MAX * MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    int64_t open_distance[4 * DIR_MAX * MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    uint32_t open_parent[4 * DIR_MAX * MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    open[0] = start;
    open_dir[0] = dir_opposite(from);
    open_distance[0] = 0;
    open_parent[0] = start_state;
    size_t open_count = 1;
    while (open_count > 0) {
        size_t min_index = 0;
        for (size_t i = 1; i < open_count; i++) {
            if (open_distance[i] < open_distance[min_index]) {
                min_index = i;
            }
        }
        size_t pos = open[min_index];
        Direction in_dir = open_dir[min_index];
        int64_t steps = open_distance[min_index];
        uint32_t popped_parent = open_parent[min_index];
        open_count--;
        open[min_index] = open[open_count];
        open_distance[min_index] = open_distance[open_count];
        open_dir[min_index] = open_dir[open_count];
        open_parent[min_index] = open_parent[open_count];

        if (seen[pos][in_dir]) {
            continue;
        }
        seen[pos][in_dir] = true;

        uint32_t state = pos * DIR_MAX + in_dir;
        parent[state] = popped_parent;

        uint8_t sub_room = room[pos];
        if (mid_edge_lut[pos] && pos != start) {
            Direction dir = pos_to_dir(pos, room_size);
            int64_t exit_cost = distances[sub_room][dir_opposite(in_dir)][dir];
            int64_t actual_cost = steps + exit_cost;

            if (exit_cost != -1
                && (results[from][dir] == -1
                    || results[from][dir] > actual_cost)) {
                results[from][dir] = actual_cost;
                results[dir][from] = actual_cost;

                Path *path = &room_paths[from][dir];
                uint16_t len = 0;
                path->cells[len] =
                        sub_room * 16 + dir_opposite(in_dir) * 4 + dir;
                len++;
                uint32_t c = state;
                while (c != start_state) {
                    uint32_t p = parent[c];
                    path->cells[len] = room[p / DIR_MAX] * 16
                                       + dir_opposite(p % DIR_MAX) * 4
                                       + c % DIR_MAX;
                    len++;
                    c = p;
                }

                path->len = len;
                room_paths[dir][from].len = len;
                memcpy(room_paths[dir][from].cells,
                       path->cells,
                       len * sizeof(*path->cells));
            }
        }

        for (Direction dir = 0; dir < DIR_MAX; dir++) {
            size_t x = pos % room_size, y = pos / room_size;
            if ((dir == LEFT && x == 0) || (dir == RIGHT && x == room_size - 1)
                || (dir == UP && y == 0) || (dir == DOWN && y == room_size - 1))
                continue;

            size_t new_pos = pos_offset(pos, dir, room_size);

            if (seen[new_pos][dir]) {
                continue;
            }

            int64_t cross = distances[sub_room][dir_opposite(in_dir)][dir];

            if (cross == -1) {
                continue;
            }

            open[open_count] = new_pos;
            open_dir[open_count] = dir;
            open_distance[open_count] = steps + cross + 1;
            open_parent[open_count] = state;
            open_count++;
        }
    }
}

void solve_recursive(uint8_t *room,
                     size_t room_size,
                     int64_t distances[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX],
                     int64_t results[DIR_MAX][DIR_MAX],
                     bool room_conn[DIR_MAX][DIR_MAX],
                     Path room_paths[DIR_MAX][DIR_MAX]) {
    for (Direction from = 0; from < DIR_MAX; from++) {
        bool needed = false;
        for (Direction to = 0; to < DIR_MAX; to++) {
            if (room_conn[from][to] && results[from][to] == -1) {
                needed = true;
                break;
            }
        }

        if (needed) {
            solve_recursive_from(room,
                                 room_size,
                                 from,
                                 distances,
                                 results,
                                 room_paths);
        }
    }
}

void replay_room(int64_t distances[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX],
                 bool room_conn[DIR_MAX][DIR_MAX],
                 Path room_paths[DIR_MAX][DIR_MAX],
                 int64_t results[DIR_MAX][DIR_MAX]) {
    int64_t *flat = &distances[0][0][0];

    for (Direction a = 0; a < DIR_MAX; a++) {
        for (Direction b = a + 1; b < DIR_MAX; b++) {
            if (!room_conn[a][b]) {
                continue;
            }

            Path *path = &room_paths[a][b];
            int64_t sum = path->len - 1;
            for (uint16_t i = 0; i < path->len; i++) {
                sum += flat[path->cells[i]];
            }
            results[a][b] = sum;
            results[b][a] = sum;
        }
    }
}

void day12_part1(Input *in) {
    char *input = in->input;

    uint8_t id_map[256];
    gen_id_map(id_map);

    static uint8_t used_ids[MAX_ROOM_COUNT];
    static uint8_t rooms[MAX_ROOM_COUNT][2][MAX_ROOM_SIZE * MAX_ROOM_SIZE];
    size_t room_size;
    size_t room_count;
    parse_input_12(input, rooms, used_ids, id_map, &room_size, &room_count);

    int64_t distances1[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX];
    int64_t distances2[MAX_ROOM_COUNT][DIR_MAX][DIR_MAX];

    int64_t (*distances)[DIR_MAX][DIR_MAX] = distances1;
    memset(distances, 0xff, sizeof(distances1));

    mid_edge_lut[room_size / 2] = true;
    mid_edge_lut[(room_size - 1) * room_size + room_size / 2] = true;
    mid_edge_lut[(room_size / 2) * room_size] = true;
    mid_edge_lut[(room_size / 2) * room_size + room_size - 1] = true;

    for (size_t i = 0; i < room_count; i++) {
        uint8_t id = used_ids[i];
        solve_mundane(rooms[id][MUNDANE], room_size, distances[id]);
    }

    for (size_t i = 0; i < room_count; i++) {
        uint8_t id = used_ids[i];
        for (Direction a = 0; a < DIR_MAX; a++) {
            for (Direction b = 0; b < DIR_MAX; b++) {
                conn[id][a][b] = a != b && distances[id][a][b] != -1;
            }
        }
    }

    int64_t (*results)[DIR_MAX][DIR_MAX] = distances2;
    memset(results, 0xff, sizeof(distances1));
    for (size_t i = 0; i < 8; i++) {
        for (size_t r = 0; r < room_count; r++) {
            uint8_t id = used_ids[r];
            if (i == 0) {
                solve_recursive(rooms[id][RECURSIVE],
                                room_size,
                                distances,
                                results[id],
                                conn[id],
                                paths[id]);
            } else {
                replay_room(distances, conn[id], paths[id], results[id]);
            }
        }

        int64_t (*temp)[DIR_MAX][DIR_MAX] = results;
        results = distances;
        distances = temp;
        memset(results, 0xff, sizeof(distances1));
    }

    uint8_t t_index = id_map['T'];
    replay_room(distances, conn[t_index], paths[t_index], results[t_index]);

    uint64_t result = results[t_index][LEFT][RIGHT];
    printf("Part 1: %lu\n", result);
}
