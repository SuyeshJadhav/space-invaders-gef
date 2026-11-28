#include <space_invaders/starfield.hpp>

#include <random>

namespace invaders {

std::vector<Star> makeStarfield(std::uint32_t seed, int count, glm::vec2 origin, glm::vec2 size) {
  std::vector<Star> stars;
  if (count <= 0)
    return stars;
  stars.reserve(static_cast<std::size_t>(count));
  // Raw mt19937 output, not a std distribution, so the sky is identical on every standard library.
  std::mt19937 random(seed);
  const std::uint32_t spanX = static_cast<std::uint32_t>(size.x) - 4 + 1;
  const std::uint32_t spanY = static_cast<std::uint32_t>(size.y) - 4 + 1;
  for (int i = 0; i < count; ++i) {
    const float x = origin.x + static_cast<float>(random() % spanX);
    const float y = origin.y + static_cast<float>(random() % spanY);
    const float starSize = (random() % 4 == 0) ? 4.f : 2.f;
    const auto brightness = static_cast<std::uint8_t>(90 + random() % 131);
    stars.push_back({{x, y}, starSize, brightness});
  }
  return stars;
}

} // namespace invaders
