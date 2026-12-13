# Day 2

## Logic

Obviously this day breaks into two *very* different parts.

### Part 1

For part 1 I only count the wrap-arounds in the input. I transform each letter into
their index in the `roygbv` string (r = 0, o = 1, ...). Every time a smaller index follows
a bigger one, that's a wrap-around. Each of those adds 6 to the result, then the remaining
amount can be determined by the difference of the first and last colours.

This is the first appearance of `permutexvar`. This SIMD instruction can map a whole
512-bit register of values to a different set of values based on their last 6 binary digits.
Thankfully it just so happens that the characters in `roygbv` (and some other important ones
like `?`) differ in their last 6 binary digits.

### Part 2

It's fairly well-known that this problem can be solved by just calculating `6 * length - 5`.
This is because the optimal configuration for any given input will have all the same letters
grouped together like `rrr...rrrggg...ggg....`. Each jump between letters will therefore add
6 to the counter, except when a colour change happens. Regardless of what colours are present,
as long as `o` is in the input at least once, `6 * length - 5` will hold. This won't work for
some example inputs however, so I wanted to generalize this further. How much needs to be
subtracted depends on which the last present character in the string `rvbgyo`, if the string has
an `o`, you subtract, 5, if it doesn't, but it has `y`, you subtract 4, 3 if g is the last from that
string present, etc. Part 2 is mainly code to find this value as fast as possible.

## Runtime

Part 1 here is obviously a lot slower at `1.6us`, while part 2 runs in about `0.4us`.

## Assumptions

All possible inputs should work.
