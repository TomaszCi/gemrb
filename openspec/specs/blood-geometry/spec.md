# blood-geometry Specification

## Purpose

Defines points, regions, orientations and polygons, the geometry that areas, actors and the GUI are built on.

## Requirements

### Requirement: R14 Geometry and orientation
The `gemrb.geom` package SHALL provide the points, sizes, regions, distances, intersections,
circles, ellipses and orientations of `Region.h`, `Geometry.h` and `Orientation.h`.

#### Scenario: T32 Ported orientation test passes
- **GIVEN** the test of `Test_Orient.cpp`, ported as `OrientationTest.GetOrient`
- **WHEN** `blood test` runs
- **THEN** a point facing itself gives S, and the 16 directions give the 16 expected orientations

#### Scenario: T33 Geometry equals the C++ code
- **GIVEN** the vectors that the C++ code printed for 1000 pseudo-random inputs per function and for the corner cases below
- **WHEN** a Blood test computes the same calls
- **THEN** all integers, booleans, points and orientations are equal, and angles differ by at most 0.000001
- **AND** the distance from (0, 0) to (3, 4) is 5, and the segments (0, 0)-(10, 10) and (0, 10)-(10, 0) meet at (5, 5)
- **AND** the segments (0, 0)-(10, 10) and (10, 10)-(20, 0) do not meet, because they share only an endpoint
- **AND** a circle of radius 0 has 8 points and of radius 3 has 24, and an ellipse in a region of 9 by 5 has 20 points and in 0 by 5 has none

#### Scenario: T34 Region borders
- **GIVEN** the region at (0, 0) with size 10 by 10
- **WHEN** a Blood test asks for the points (0, 0), (9, 9), (10, 9) and (-1, 0), and intersects it with the regions at (10, 0) and (9, 9) with the same size
- **THEN** the first two points are inside and the others outside, and only the second region intersects, in the region at (9, 9) with size 1 by 1

#### Scenario: T60 Ellipse of one pixel, unlike in C++ (D5)
- **GIVEN** the regions at (7, 9) with size 1 by 1 and with size 2 by 2
- **WHEN** a Blood test asks for the ellipse of each
- **THEN** each has 8 points, all (7, 9) for the first and all (8, 10) for the second
- **AND** the C++ vectors record more than 8 points for the first

#### Scenario: T61 Mirrored south, unlike in C++ (D6)
- **GIVEN** the 16 orientations
- **WHEN** a Blood test mirrors each at the vertical axis
- **THEN** S gives S, N gives N, SSW gives SSE, W gives E, and mirroring twice gives the first orientation for all 16
- **AND** the C++ vectors record 16 for S

### Requirement: R15 Polygons
The package SHALL answer point, rectangle and baseline questions about polygons like
`Polygon.h`, and MUST refuse a polygon that C++ asserts against.

#### Scenario: T35 Points in polygons
- **GIVEN** the square (0,0) (10,0) (10,10) (0,10), the "U" (0,0) (10,0) (10,20) (20,20) (20,0) (30,0) (30,30) (0,30), and the self-crossing polygon (0,0) (20,20) (20,0) (0,20)
- **WHEN** a Blood test asks for points of each
- **THEN** the square contains (0,0), (5,5) and (9,8), but not (10,5), (5,9), (5,10) and (-1,5)
- **AND** the "U" contains (5,5) and (15,25), but not (15,5), and not (25,5), as in C++
- **AND** the self-crossing polygon contains (2,10), (10,10) and (18,10), but not (10,3) and (10,17)

#### Scenario: T36 Rectangles and polygons
- **GIVEN** the square of T35
- **WHEN** a Blood test asks for the intersection with the regions at (5,5) size 2 by 2, at (-5,2) size 30 by 3, at (20,20) size 5 by 5, and at (-5,-5) size 30 by 30
- **THEN** the answers are true, true, false, and false, as in C++

#### Scenario: T37 Polygons equal the C++ code
- **GIVEN** the vectors that the C++ code printed for 100 pseudo-random polygons of 3 to 12 corners, with every point of the bounding box and its border of 1 pixel
- **WHEN** a Blood test asks for the same points
- **THEN** all answers are equal

#### Scenario: T38 Degenerate polygons are refused
- **GIVEN** the corner lists (0,0) (1,1), and (0,0) (5,0) (9,0), and (0,0) (0,5) (0,9)
- **WHEN** a Blood test makes a polygon of each
- **THEN** all calls fail with an invalid-polygon error

#### Scenario: T63 Polygons with bounds from the file
- **GIVEN** the vectors that the C++ code printed for 100 pseudo-random polygons whose bounds are given and not computed, some smaller and some larger than the polygon
- **WHEN** a Blood test asks for the same points and rectangles
- **THEN** all answers are equal

#### Scenario: T64 Far corners do not stop the program
- **GIVEN** the square of the corners (-32768,-32768) (32767,-32768) (32767,32767) (-32768,32767), the same corners in the self-crossing order, and three corners at the limits of `i32`
- **WHEN** a Blood test makes a polygon of each
- **THEN** the first contains (0,0), the second is made without a trap, and the third fails with an invalid-polygon error
- **AND** a triangle whose given bounds end past the limit of `i32` fails with an invalid-polygon error
- **AND** the side of a point, collinear points, the crossing of far diagonals and the sum of far points are calculated without a trap, sums wrap around as in C++, and a region at x 2147483647 with size 5 by 5 does not intersect the square (0,0) (10,0) (10,10) (0,10)

#### Scenario: T39 Wall baseline
- **GIVEN** a wall polygon with the baseline flag and the baseline (20,10)-(0,10), given in this order and in reverse
- **WHEN** a Blood test asks whether (10,5), (10,10) and (10,15) are behind the wall, and asks again with the wall disabled
- **THEN** both orders give true, false, false, and the disabled wall gives false three times
