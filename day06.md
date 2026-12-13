# Day 6

## Logic

For this day I opted to reconstruct the grid and solve the problems from there.

Reconstructing the grid isn't hard. You can place down any of the corners, then any of the
edges coming from that corner, and at that point the rest of the edges on that side can be
placed without guessing. Once the edge is placed, all the pieces right next to those edges
will also be perfectly determined. I made a write-up about this solution [on reddit](https://www.reddit.com/r/adventofcode/comments/1yek93t/2026_day_6_putting_it_all_together/).

I also employed my BCD trick here to save some parsing. Each number is at most 4 digits long,
and their value doesn't actually matter.

For part 2 the main challenge is figuring out the transformations necessary to go from the
real coordinates to the grid. There are 2 main possibilities: the grid can be flipped along
one or more of its axes, and it can be rotated.

For both we calculate (dx,dy), the vector pointing from the first grid point to the second and
(rdx,rdy), the same thing, except for the real points.

Rotations are easy to handle. Rotating the point (x,y) by 90 degrees either results in
(-y,x) or (y,-x). We can ignore the sign here, it won't be correct, but it will result in
a flip along one of the axes, which the later, flip correction will handle fine. If the
absolute value of dx isn't the same as the absolute value of dy, we swap the axes around.

Flips are also not hard, flipping (x,y) along the x axis results in (x,-y), while flipping
along the y axis results in (-x,y). We just ensure that the sign of dx is the same as the sign
of rdx, and similarly for dy and rdy.

After this the points are unrotated and unflipped, a bit of linear algebra can get the actual coordinates
of point 2026.

## Runtime

The runtimes for both parts are very similar, about `20us` to `23us` each. In practice most
of this time is parsing the input into an `id -> neighbours` map.

## Assumptions

Each number is assumed to be 4 digits at most. The real input has 1681 nodes in it, 1680 of them labelled
sequentially from 1 to 1680, and the last one labelled "2026", so this works.

