#ifndef TYPES_H
#define TYPES_H

// A pair of floating-point coordinates. Used throughout the game for
// positions, sizes, velocities, and camera positions (in pixels), and
// for other pairs of floating-point values such as parallax factors.
//
// Members:
//   x: the horizontal component.
//   y: the vertical component.
//
// Author: Levi Schoonover.
struct Coords {
  double x;
  double y;
};

#endif  // TYPES_H