#pragma once

#include <space_invaders/config.hpp>

#include <cstdint>
#include <vector>

namespace invaders {

class Rng;

/** Score for killing an alien in the given row (0 is the top row). */
int pointsForRow(int row) noexcept;
/** Ticks between rack steps: one per living alien, never less than 1. */
std::int64_t rackStepInterval(int alive) noexcept;
/** Ticks between alien shots; falls linearly from the max (full rack) to the min (1 alive). */
std::int64_t alienFireGap(int alive, const Config &) noexcept;
/** Alien bullet speed in px/s; faster when few aliens remain. */
float alienBulletSpeedFor(int alive, const Config &) noexcept;

struct RackMove {
  float dx;
  float dy;
  int direction;
};
/** One rack step: sideways if the new edge stays inside the field (bounds inclusive),
 *  otherwise a drop and a reversal. */
RackMove planRackStep(float leftmostX, float rightmostEdge, int direction,
                      const Config &) noexcept;
RackMove planRackStep(float leftmostX, float rightmostEdge, int direction, float stepX,
                      const Config &) noexcept;

/** Picks one column out of a non-empty list. Implemented with the Rng. */
int pickShooterColumn(const std::vector<int> &columns, Rng &);

} // namespace invaders
