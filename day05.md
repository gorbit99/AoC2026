# Day 5

## Logic

This day is the prime example of when optimizations push you towards horrible code. In
general it is a lot faster to separate out the individual operations into their own
arrays to save on operation checks.

I also utilize some smaller optimizations to make each operations as fast as possible:

- For division I instead calculate the integer based multiplication to achieve the same result.
For any given divisor `D`, doing `(x * ceil(2 << 32 / D)) >> 32` (given 64 bit numbers) gets 
the same result.
- For the the sub rule (A -> B), I generate a pair of lookup tables that I can use to convert
any number into its result. This saves on a lot of looping.

### Part 1

The biggest number achievable with only 3 button presses with constraints is `999` if the user
presses the `9` 3 times in a row. For this part I keep two arrays: a boolean one to mark, which
numbers have already been generated, and a working buffer that both acts as the input and output
buffers. For each round, I run through the input numbers in the buffer and apply the available
rules, marking down numbers I haven't seen yet. After the round, the newly generated numbers are
made the input for the next iteration.

Originally I just had a triple for loop here to run through each operation in 3 separate levels.
This doesn't (really) work with the instructions seprated like this, but even with a simpler
approach it would be slower. There is no elegant way to mark numbers "seen" with a limited
iteration number, because a number appearing again later, but on an earlier level will still
generate more possibilities. This is doable with boolean flags or counters, but it leaves a
lot of performance on the table.

### Part 2

My part 2 is the obvious BFS solution. Pop a number off the stack, generate all possible new
values coming from that, push it if it's new, repeat ad infinitum or until the numbers run out.

The only real optimization I've made here was determining ahead of time for some operations when
they'll overflow, and skipping them in that case.

## Runtime

Part 1 only takes about `4.5us` to run, while part 2 is a lot more at about `115us`.

## Assumptions

The parsing assumes the same structure as in most of the examples and the real input, with
each number being single-digit. There is a 2-digit multiplication in the problem statement,
but for most of the operations, having numbers with more than 1 digits wouldn't even make sense.
