# Day 9

## Logic

For the connections, I keep for each cell a "required edges" and "allowed edges" map.
An edge is "required" if the cell in that direction connects to this cell, and any
direction with a wall or a known, but not-connecting cell in that direction is disallowed.
I keep connections and edges as bit flags, this makes it very easy and fast to apply constraints.

Part 1 is obvious, I keep a worklist of all the cells that might need an update, I go
through them each iteration, if any gets updated, I propagate that knowledge to its
neighbours and add those to the worklist.

For part 2 I additionally keep track of the ends of connected groups. This can be done
incrementally as new cells are added in fairly easily with only a couple rules to follow.
This lets me add an additional constraint, where if two of these ends are next to each other
(and there are still multiple connected regions on the board) then they aren't allowed to connect
and their shared edge is marked as not-allowed. This is enough to fill the board completely
without guessing.

## Runtime

My part 1 takes about `280us`, and my part 2 takes about `385us`.

## Assumptions

I don't have any guessing or backtracking implemented, if a grid isn't solvable with the above
steps deterministically, it fails.
