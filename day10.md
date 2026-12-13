# Day 10

## Logic

I'm not generally a fan of A* solutions, because they feel very trial-and-error-y and this wasn't
different.

Part 1 I solve with a simple BFS implementation, partly, because this will be necessary for part 2.

For part 2 I saw someone mention [shortest common supersequences](https://en.wikipedia.org/wiki/Shortest_common_supersequence), these are a much tighter heuristic than just the maximum maze distance of the
robots, and it's a lot faster to run than for example pairwise robot solutions. First the code
solves the maze backwards starting from the shelters, keeping note of which direction each cell
gets to the goal. Then for each pair of robots it computes the length of their instructions SCS
using dynamic programming.

Some further optimizations:
- I preprocess each robots maze. I give each cell a sequential id in order of the robot reaching them,
then I construct a lookup table for `position, direction -> next position` which automatically takes
things like colliding with a wall into account.
- Because of this I can also pack the whole state of all of the robots into a single shared 64 bit number.
This makes it quick to copy and change states.

## Runtime

This is my slowest day by a lot. Part 1 only takes `42us`, but part 2 runs for almost `3.5ms`. That's
over half of the entire runtime of the year.

## Assumptions

I assume that there can only be 16 robots in any given region, though this is easy to change. The
total used bits of all robots positions also can't be more than 64 bits.
