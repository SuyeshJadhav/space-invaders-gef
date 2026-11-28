#pragma once

#include <space_invaders/objects.hpp>

#include <cstdint>

namespace invaders {

struct Options {
  AllocationMode mode = AllocationMode::Pool;
  std::uint32_t seed = 481;
  bool help = false;
};

/** Parses [--heap] [--seed N] [--help]; argv[0] is skipped. Throws std::invalid_argument on
 *  an unknown option, a missing value or a value that is not an unsigned 32-bit number. */
Options parseOptions(int argc, const char *const *argv);

} // namespace invaders
