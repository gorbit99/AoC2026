#include "files.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int64_t parse_number_11(char **input) {
    int64_t sign = **input == '-' ? -1 : 1;
    int64_t value = 0;
    *input += **input == '-' || **input == '+';
    while (**input >= '0' && **input <= '9') {
        value = value * 10 + **input - '0';
        *input += 1;
    }
    return value * sign;
}

int64_t parse_number_back(char **input) {
    int64_t value = 0;
    int64_t mult = 1;
    while (**input >= '0' && **input <= '9') {
        value += mult * (**input - '0');
        mult *= 10;
        *input -= 1;
    }
    if (**input == '-') {
        value *= -1;
    }
    *input -= **input == '-' || **input == '+';
    return value;
}

void day11_part1(Input *in) {
    char *input = in->input;

    int64_t id = 2026;

    while (*input) {
        input += strlen("acc = ");
        int64_t new_value;
        if (*input == 'a') {
            input += strlen("acc + ");
            int64_t value = parse_number_11(&input);
            new_value = id + value;
        } else {
            new_value = parse_number_11(&input) - id;
            input += strlen(" - acc");
        }

        if (*input == '\n' || *input == '\0') {
            id = new_value;
        } else {
            input += strlen(" if acc ");
            bool gt = *input == '>';
            input += 2;
            int64_t compare = parse_number_11(&input);

            if ((gt && id > compare) || (!gt && id < compare)) {
                id = new_value;
            }
        }

        input += *input == '\n';
    }

    printf("Part 1: %lu\n", id);
}

typedef struct {
    int64_t min;
    int64_t max;
} Range;

typedef struct {
    char op;
    int64_t operand;
    char comparator;
    int64_t comparison;
} Statement;

typedef struct {
    bool flipped;
    int64_t change;
} Pending;

Range statement_to_range(Statement statement, bool flipped) {
    if (!flipped) {
        int64_t min = statement.comparator == '>' ? statement.comparison + 1
                                                  : INT64_MIN;
        int64_t max = statement.comparator == '<' ? statement.comparison - 1
                                                  : INT64_MAX;
        return (Range){.min = min, .max = max};
    } else {
        int64_t min =
                statement.comparator == '<' ? statement.comparison : INT64_MIN;
        int64_t max =
                statement.comparator == '>' ? statement.comparison : INT64_MAX;
        return (Range){.min = min, .max = max};
    }
}

void parse_line_back(char **input, Statement *out_statement) {
    if (**input == 'c') {
        *input -= strlen(" - acc");
        out_statement->operand = parse_number_back(input);
        out_statement->op = '-';
        out_statement->comparator = 0;
        *input -= strlen("acc = ") + 1;
        return;
    }

    int64_t number = parse_number_back(input);
    *input -= 1;
    if (**input == '+') {
        out_statement->op = '+';
        out_statement->operand = number;
        *input -= strlen("acc = acc +") + 1;
        out_statement->comparator = 0;
        return;
    }

    out_statement->comparator = **input;
    out_statement->comparison = number;
    *input -= strlen(" if acc >");

    if (**input == 'c') {
        *input -= strlen(" - acc");
        out_statement->operand = parse_number_back(input);
        out_statement->op = '-';
        *input -= strlen("acc = ") + 1;
        return;
    }

    number = parse_number_back(input);
    *input -= strlen("acc = acc + ") + 1;
    out_statement->op = '+';
    out_statement->operand = number;
    return;
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

Range real_range(Range *ranges, size_t range_count, Pending pending, size_t i) {
    Range range;
    if (pending.flipped) {
        Range stored = ranges[range_count - i - 1];
        range.min = pending.change - stored.max;
        range.max = pending.change - stored.min;
    } else {
        range = ranges[i];
        range.min += pending.change;
        range.max += pending.change;
    }
    return range;
}

void find_overlapping(Range *ranges,
                      size_t range_count,
                      Pending pending,
                      Range limits,
                      size_t *begin,
                      size_t *end) {
    size_t low = 0;
    size_t high = range_count;

    while (low < high) {
        size_t middle = (low + high) / 2;
        Range range = real_range(ranges, range_count, pending, middle);

        if (range.max >= limits.min) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    *begin = low;

    high = range_count;
    while (low < high) {
        size_t middle = (low + high) / 2;
        Range range = real_range(ranges, range_count, pending, middle);
        if (range.min > limits.max) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    *end = low;
}

Range add_bound(Range range, int64_t change) {
    if (range.min != INT64_MIN) {
        range.min += change;
    }
    if (range.max != INT64_MAX) {
        range.max += change;
    }
    return range;
}

Range ran_result(Range *ranges,
                 size_t range_count,
                 Pending pending,
                 Statement statement,
                 size_t ran_first,
                 size_t ran_end,
                 Range limits,
                 size_t i) {
    size_t r = statement.op == '-' ? ran_end - 1 - i : ran_first + i;
    Range range = real_range(ranges, range_count, pending, r);

    if (statement.op == '+') {
        range.min -= statement.operand;
        range.max -= statement.operand;
    } else {
        int64_t r_max = range.max;
        range.max = statement.operand - range.min;
        range.min = statement.operand - r_max;
    }

    range.min = MAX(range.min, limits.min);
    range.max = MIN(range.max, limits.max);
    return range;
}

Range skipped_result(Range *ranges,
                     size_t range_count,
                     Pending pending,
                     size_t skipped_first,
                     Range limits,
                     size_t i) {
    Range range = real_range(ranges, range_count, pending, skipped_first + i);
    range.min = MAX(range.min, limits.min);
    range.max = MIN(range.max, limits.max);
    return range;
}

void day11_part2(Input *in) {
    char *input = in->input;
    size_t length = in->length;
    length--;

    static Range ranges_a[1 << 17];
    static Range ranges_b[1 << 17];

    Range *ranges = ranges_a;
    Range *buffer = ranges_b;
    ranges[0].min = 2026;
    ranges[0].max = 2026;
    size_t range_count = 1;

    Pending pending = {0};

    char *rem = input + length - 1;
    while (rem >= input) {
        Statement statement;
        parse_line_back(&rem, &statement);

        if (!statement.comparator) {
            if (statement.op == '+') {
                pending.change -= statement.operand;
            } else {
                pending.flipped = !pending.flipped;
                pending.change = statement.operand - pending.change;
            }
            continue;
        }

        Range ran_limits = statement_to_range(statement, false);
        Range skipped_limits = statement_to_range(statement, true);

        Range ran_from_limits;
        if (statement.op == '+') {
            ran_from_limits = add_bound(ran_limits, statement.operand);
        } else {
            ran_from_limits.min = ran_limits.max == INT64_MAX
                                          ? INT64_MIN
                                          : statement.operand - ran_limits.max;
            ran_from_limits.max = ran_limits.min == INT64_MIN
                                          ? INT64_MAX
                                          : statement.operand - ran_limits.min;
        }

        size_t ran_begin;
        size_t ran_end;
        find_overlapping(ranges,
                         range_count,
                         pending,
                         ran_from_limits,
                         &ran_begin,
                         &ran_end);
        size_t ran_count = ran_end - ran_begin;

        size_t skipped_begin;
        size_t skipped_end;
        find_overlapping(ranges,
                         range_count,
                         pending,
                         skipped_limits,
                         &skipped_begin,
                         &skipped_end);
        size_t skipped_count = skipped_end - skipped_begin;

        bool ran_is_low = statement.comparator != '>';
        size_t low_count = ran_is_low ? ran_count : skipped_count;
        size_t high_count = ran_is_low ? skipped_count : ran_count;

        for (size_t i = 0; i < low_count; i++) {
            buffer[i] = ran_is_low ? ran_result(ranges,
                                                range_count,
                                                pending,
                                                statement,
                                                ran_begin,
                                                ran_end,
                                                ran_limits,
                                                i)
                                   : skipped_result(ranges,
                                                    range_count,
                                                    pending,
                                                    skipped_begin,
                                                    skipped_limits,
                                                    i);
        }

        size_t high_from = 0;
        if (low_count > 0 && high_count > 0) {
            Range first = ran_is_low ? skipped_result(ranges,
                                                      range_count,
                                                      pending,
                                                      skipped_begin,
                                                      skipped_limits,
                                                      0)
                                     : ran_result(ranges,
                                                  range_count,
                                                  pending,
                                                  statement,
                                                  ran_begin,
                                                  ran_end,
                                                  ran_limits,
                                                  0);
            if (buffer[low_count - 1].max + 1 >= first.min) {
                buffer[low_count - 1].max = first.max;
                high_from = 1;
            }
        }

        for (size_t i = high_from; i < high_count; i++) {
            buffer[low_count + i - high_from] =
                    ran_is_low ? skipped_result(ranges,
                                                range_count,
                                                pending,
                                                skipped_begin,
                                                skipped_limits,
                                                i)
                               : ran_result(ranges,
                                            range_count,
                                            pending,
                                            statement,
                                            ran_begin,
                                            ran_end,
                                            ran_limits,
                                            i);
        }
        high_count -= high_from;

        Range *swap = ranges;
        ranges = buffer;
        buffer = swap;
        range_count = low_count + high_count;

        pending.change = 0;
        pending.flipped = false;
    }

    uint64_t total = 0;
    for (size_t r = 0; r < range_count; r++) {
        total += ranges[r].max - ranges[r].min + 1;
    }
    printf("Part 2: %lu\n", total);
}
