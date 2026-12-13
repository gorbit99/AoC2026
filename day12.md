# Day 12

## Logic

It took me a bit of time to realize the trick, that only the center cells of each room
can be entered. This solution in turn makes the most of this optimization.

As a first step I "solve" the mundane versions of the rooms. I determine for every pair of
edges, if, when entering from one of them, if the other can be reached, and in how many steps
if yes.

After that instead of recursing, I go up the tree. For each recursive room, I take the
calculated distances from the previous run (or from the mundane rooms for the first run)
and I determine the new distances from each edge to all other edges. I then repeat this
for all 8 layers, then once more for the outermost T room.

I actually take a huge shortcut by not calculating pathing anymore after the first run. It just
so happens that each recursive level takes the exact same path regardless of their depth, so I
can reuse the paths I've already found and just calculate the necessary steps.

## Runtime

The whole solution takes about `725us` total to run on my machine.

## Assumptions

The only assumption I make is that the input is similarly "nice" as the real one. With
each room only being enterable in the very middle of each edge and the recursive rooms
sharing the same path each level.
