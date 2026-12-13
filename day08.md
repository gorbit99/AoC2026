# Day 8

## Logic

I solved this day by working backwards from the password's position.

We can figure out which step a given letter was appended in using the formula

```
n = sqrt((i - seedSize) * 2 + 0.25) - 0.5
```

From this we can calculate, where in that group of appended letters that given one
is in, and from this we know, what position exactly the letter came from. This procedure
can be repeated until our position falls within the seed itself.

My password was 16 characters long, so I made the assumption that all passwords are
16 characters long. This conveniently fits inside 2 AVX-512 double registers, which
allows me to do this whole "hopping back" procedure with all of the letters in the password
all at once.

## Runtime

Each iteration the index `i` goes down to `sqrt(2i)`, so it quickly reaches the acceptable
range. Part 1 takes about `1.4us`, part 2 takes about `1.3us`.

## Assumptions

Passwords can only be 16 characters at most. On my CPU at least 32 character passwords could
be handled in about the same time, but I didn't want to implement this.
