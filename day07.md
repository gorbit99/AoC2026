# Day 7

## Logic

This is the first time I ever implemented gaussian elimination. The input is nice in a way
that it keeps the resulting matrix extremely sparse, even during the elimination. Because
of this I'm using sparse gaussian elimination, I only store for each row the variables used
in the equation and their coefficients. Each step I eliminate the variable that will most
likely have the smallest effect on the rest of the equations, so the matrix stays sparse.

I run this algorithm for both parts, part 1 is faster when done "normally", but I this
is already a lot of code.

## Runtime

Part 1 finishes in `140us`, part 2 takes `53us`.

## Assumptions

I have some sane limits on the equations. I only allow 2048 of them, with also at most
2048 variables. Each equation can only have at most 16 terms at any time during the
calculation, and in total I only allow 8092 terms across all equations.
