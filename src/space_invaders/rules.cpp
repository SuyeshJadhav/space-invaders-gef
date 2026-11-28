#include <space_invaders/rules.hpp>

#include <space_invaders/rng.hpp>

#include <algorithm>

namespace invaders {

int pointsForRow(int row, const Config &config) noexcept {
  const int last = static_cast<int>(config.alienRowScores.size()) - 1;
  return config.alienRowScores[std::clamp(row, 0, last)];
}

std::int64_t rackStepInterval(int alive) noexcept { return std::max(1, alive); }

float alienBulletSpeedFor(int alive, const Config &config) noexcept {
  return alive <= config.fastBulletThreshold ? config.alienBulletFastSpeed
                                             : config.alienBulletSpeed;
}

RackMove planRackStep(float leftmostX, float rightmostEdge, int direction,
                      const Config &config) noexcept {
  return planRackStep(leftmostX, rightmostEdge, direction, config.rackStepX, config);
}

RackMove planRackStep(float leftmostX, float rightmostEdge, int direction, float stepX,
                      const Config &config) noexcept {
  const float dx = static_cast<float>(direction) * stepX;
  const float left = config.fieldOrigin.x;
  const float right = config.fieldOrigin.x + config.fieldSize.x;
  const bool fits = direction > 0 ? rightmostEdge + dx <= right : leftmostX + dx >= left;
  if (fits)
    return {dx, 0.f, direction};
  return {0.f, config.rackDropY, -direction};
}

int pickShooterColumn(const std::vector<int> &columns, Rng &rng) {
  return columns[static_cast<std::size_t>(rng.nextInt(0, static_cast<int>(columns.size()) - 1))];
}

} // namespace invaders
