# Day 3

## Logic

This was the very first puzzle I really optimized, so it's not as optimal as it could be, but it's plenty
fast enough. 

### Part 1

Part 1 just runs through every row in the input, and for every row, every pair of points.
Two points uniquely determine a square, so I just need to check the other two corners.

### Part 2

Here I first gather gather all the points into an array. Each row gets a separate container
with each value being the x coordinate of a point. I then iterate over every point, and pick
a second one strictly from the left-bottom region compared to the first one (with the vertical
column included, but the row excluded). Because each row is a separate array, I can quickly
bail out from rows where there are no more points to check.

## Runtime

Part 1 usually takes `98us` on my machine, with part 2 being closer to `485us`. Both parts have
much faster solutions, but ultimately it's barely anything compared to other days.

## Assumptions

All possible inputs should work.
