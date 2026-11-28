#include <space_invaders/arcade_rules.hpp>

#include <algorithm>

namespace invaders {

int reloadRateForScore(int score, const Config &config) noexcept {
  const auto &limits = config.reloadScoreLimits;
  return config.reloadRates[std::lower_bound(limits.begin(), limits.end(), score) - limits.begin()];
}

ShotKind shotKindForTick(std::int64_t tick, const Config &) noexcept {
  // ASSUMPTION: the three shot tasks start with Rolling at tick zero.
  return static_cast<ShotKind>(tick % 3);
}

int shotSteps(std::int64_t firedTick, std::int64_t now, const Config &config) noexcept {
  return static_cast<int>((now - firedTick) / std::max(1, config.shotTaskPeriodTicks));
}

bool reloadAllows(const std::vector<int> &otherLiveSteps, int reloadRate) noexcept {
  return std::all_of(otherLiveSteps.begin(), otherLiveSteps.end(),
                     [reloadRate](int steps) { return steps >= reloadRate; });
}

int nextTableColumn(ColumnCursor &cursor) noexcept {
  const int column = kShotColumnTable[cursor.index] - 1;
  cursor.index = cursor.index == cursor.last ? cursor.first : cursor.index + 1;
  return column;
}

int columnUnder(float x, float rackLeftX, const Config &config) noexcept {
  const float column = (x - rackLeftX) / config.cellPitch;
  if (column >= 0.f && column < config.columns)
    return static_cast<int>(column);
  return -1;
}

} // namespace invaders
