# Day 4

## Logic

Back to the rainbow. This is one of my more complex optimizations.

The trick that makes this work is assigning a binary flag to each colour. `r` gets `0x01`,
`o` gets `0x02`, and so on. Question marks are assigned a `0`. This makes it so OR-ing
"colours" together will result in a number with at most **1** set bit if there was only
one colour in there (it can be 0 set bits, if all of them were question marks).
A popcount call can then easily figure out if the period is suitable.

### Part 1

Part 1 takes this idea and just applies it in the most basic form, looping through all 
possible periods and returning the first one that matches for each line.

### Part 2

This one is a lot more complicated, there are a lot of heuristic checks that reject all but the
correct period, which is then verified via a heavily SIMD-d version of part 1.

The main heuristic actually flips the problem on its head, eliminating 64 periods at once each run.

For the first 32 "known" colours in the input I create "probes". For any given period p..p+64, I can
compare the probe from position c to the known colours in the period p+c..p+c+64. If any of those
checks fails (aka any of those have a non-compatible colour), I can immediately reject that period.
If I do this for all probes and collect the results, I end up crossing out a lot of potential options.
In theory I can then go through the remaining periods and check them in detail, but in practice up
until my actual answer all periods are eliminated with this method.

## Runtime

Part 1 takes on average `90us`, while part 2 only takes about `5us`.

## Assumptions

All possible inputs should work.
