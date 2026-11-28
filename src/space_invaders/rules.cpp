#include <space_invaders/rules.hpp>

#include <space_invaders/rng.hpp>

#include <algorithm>

namespace invaders {

int pointsForRow(int row) noexcept {
  if (row <= 0)
    return 30;
  if (row <= 2)
    return 20;
  return 10;
}

std::int64_t rackStepInterval(int alive) noexcept { return std::max(1, alive); }

std::int64_t alienFireGap(int alive, const Config &config) noexcept {
  const int total = config.rows * config.columns;
  const std::int64_t clamped = std::clamp(alive, 1, std::max(1, total));
  if (total <= 1)
    return config.alienFireGapMin;
  return config.alienFireGapMin +
         (config.alienFireGapMax - config.alienFireGapMin) * (clamped - 1) / (total - 1);
}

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
