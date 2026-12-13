# What is this?

This repository is my attempt at hand optimizing the solutions for the 
[2026 Advent of Code challenge](https://adventofcode.com/). Each solution
was made without AI help, with the sole goal of getting them to run as fast
on the typical inputs as possible.

I also set myself the following requirements:

- Every day is implemented in C (I believe it's all C99 to be specific).
- No threading was used whatsoever.
- The solutions should at least work on all examples and real inputs, but not necessarily
any possible input.

File reading is not included in the time taken to solve a day, each part of each day is
solved and timed separately without any data being shared between them. The only thing
not taken into account is any possible branch prediction shenanigans.

Besides these, anything goes. A good portion of the solutions use at least some AVX-512
instructions to do large chunks of work in parallel.

# Results

The following are averaged results from running the entire solution suite on a Ryzen 9 9950X.
Each day links to an explanation of how that time was achieved.

|Day                 |Part 1|Part 2|  Total|
|:------------------:|-----:|-----:|------:|
| [Day 1](./day01.md)|14.5us| 3.5us|   18us|
| [Day 2](./day02.md)| 1.6us| 0.4us|    2us|
| [Day 3](./day03.md)|  98us| 485us|  583us|
| [Day 4](./day04.md)|  90us|   5us|   95us|
| [Day 5](./day05.md)| 4.5us| 115us|119.5us|
| [Day 6](./day06.md)|  20us|  23us|   43us|
| [Day 7](./day07.md)| 140us|  53us|  193us|
| [Day 8](./day08.md)| 1.4us| 1.3us|  2.7us|
| [Day 9](./day09.md)| 280us| 385us|  665us|
|[Day 10](./day10.md)|  42us|3500us| 3542us|
|[Day 11](./day11.md)| 5.5us| 390us|395.5us|
|[Day 12](./day12.md)| 725us|     -|  725us|

Total time: `6383.7us`
