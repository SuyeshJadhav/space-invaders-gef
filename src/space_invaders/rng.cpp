#include <space_invaders/rng.hpp>

namespace invaders {

Rng::Rng(std::uint32_t seed) : engine_(seed) {}

int Rng::nextInt(int lo, int hi) {
  const std::uint32_t span = static_cast<std::uint32_t>(hi - lo) + 1u;
  return lo + static_cast<int>(engine_() % span);
}

} // namespace invaders
