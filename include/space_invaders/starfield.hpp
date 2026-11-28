#pragma once

#include <glm/vec2.hpp>

#include <cstdint>
#include <vector>

namespace invaders {

/** One background star: a size x size square at `position`, grey level `brightness`. */
struct Star {
  glm::vec2 position;
  float size;
  std::uint8_t brightness;
};

/** `count` stars inside the rectangle (origin, size), the same sky for the same seed. Sizes are
 *  2 or 4 game units and brightness 90..220, so stars stay dimmer than the sprites. */
std::vector<Star> makeStarfield(std::uint32_t seed, int count, glm::vec2 origin, glm::vec2 size);

} // namespace invaders
