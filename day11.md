# Day 11

## Logic

Part 1 I do the obvious way, I just start with 2026 and run through the
instructions.

For part 2 I use ranges going backwards like most people. 
 
Because of the way this language works, when going backwards, conditional
statements split the number line into two halves: the half where the condition
is true will only have cases where the calculation was applied and had to be
undone. The other half of the number line will only have numbers where the
operation got skipped. 

It's also important to notice that the two operations, `A + X` and `X - A`
don't change the relative order of the ranges. Addition only shifts it around,
while subtraction shifts and flips. This two together mean that if you collect
the two scenarios, when the operation was ran and when it got skipped, you can
then merge them together, and provided the ranges were sorted to begin with,
will remain sorted afterwards. This also allows for a binary search to be done,
so this cut off point can be found easier.

For merging, neither of the two operations change the size of gaps between ranges,
so the only concern is the middle of the range at the cut point.

## Runtime

Part 1 takes only about `5.5us`, while part 2 takes about `390us`.

## Assumptions

All possible inputs should work.
