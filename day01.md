# Day 1

## Logic

Starting off simple. I only employ a few optimizations here:

1. I parse the numbers using SIMD operations to find new lines. Technically speaking
you can get away with assuming that all numbers are the same length, which they are in
the real input, but this is more general and not a whole lot slower.
2. I parse the numbers into BCD (binary coded decimal, each digit takes up exactly 4 bits in the number)
format instead of straight into an actual number. This saves on a fair number of operations.
3. I keep the counts in a sparse `counts` array indexed by the number itself, and alongside it
I keep a compact `ids` array that I can then run through to find the 3 extremes on each side.

## Runtime

Usually this takes about `14.5us` for part 1, and `3.5us` for part 2. There is no actual difference
in the code being ran for each part, so the time difference most likely comes from the branch
predictor learning the pattern of the input.

## Assumptions

- Because of the BCD logic, the numbers can't be more than 4 digits long. In the actual input they
are 3 digits each.
