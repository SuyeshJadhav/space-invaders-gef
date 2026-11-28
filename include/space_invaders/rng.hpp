#pragma once

#include <cstdint>
#include <random>

namespace invaders {

/** Seeded generator. nextInt avoids std::uniform_int_distribution, whose sequence is
 *  implementation-defined, so a seed gives the same game on every platform. */
class Rng {
public:
  explicit Rng(std::uint32_t seed);
  /** Inclusive range [lo, hi]; requires lo <= hi. */
  int nextInt(int lo, int hi);

private:
  std::mt19937 engine_;
};

} // namespace invaders
