#include <space_invaders/arcade_rules.hpp>

#include <algorithm>

namespace invaders {

namespace {

constexpr int kShotKindCount = static_cast<int>(ShotKind::Squiggly) + 1;

int shotTaskPeriod(const Config &config) noexcept {
  return std::max(kShotKindCount, config.shotTaskPeriodTicks);
}

} // namespace

int reloadRateForScore(int score, const Config &config) noexcept {
  const auto &limits = config.reloadScoreLimits;
  return config.reloadRates[std::lower_bound(limits.begin(), limits.end(), score) - limits.begin()];
}

std::optional<ShotKind> shotKindForTick(std::int64_t tick, const Config &config) noexcept {
  const auto period = shotTaskPeriod(config);
  const auto phase = (tick % period - config.rollingShotPhaseTick % period) % period;
  const auto slot = phase < 0 ? phase + period : phase;
  if (slot >= kShotKindCount)
    return std::nullopt;
  return static_cast<ShotKind>(slot);
}

int shotSteps(std::int64_t firedTick, std::int64_t now, const Config &config) noexcept {
  return static_cast<int>((now - firedTick) / shotTaskPeriod(config));
}

bool reloadAllows(const std::vector<int> &otherLiveSteps, int reloadRate) noexcept {
  return std::all_of(otherLiveSteps.begin(), otherLiveSteps.end(),
                     [reloadRate](int steps) { return steps >= reloadRate; });
}

int nextTableColumn(ColumnCursor &cursor, const Config &config) noexcept {
  const int column = config.shotColumnTable[cursor.index];
  cursor.index = cursor.index == cursor.last ? cursor.first : cursor.index + 1;
  return config.shotTableColumnOneIsLeftmost ? column - 1 : config.columns - column;
}

int columnUnder(float x, float rackLeftX, const Config &config) noexcept {
  const float column = (x - rackLeftX) / config.cellPitch;
  if (column >= 0.f && column < config.columns)
    return static_cast<int>(column);
  return -1;
}

float waveStartDrop(int wave, const Config &config) noexcept {
  const int entries = static_cast<int>(config.waveStartDrops.size());
  if (wave <= entries)
    return config.waveStartDrops[std::max(1, wave) - 1];
  // The first height is used only once. Loop through the remaining entries.
  return config.waveStartDrops[1 + (wave - 2) % (entries - 1)];
}

int saucerPrize(int playerShotsEnded, const Config &config) noexcept {
  const int cycle =
      std::clamp(config.saucerPrizeCycle, 1, static_cast<int>(config.saucerPrizes.size()));
  return config.saucerPrizes[playerShotsEnded % cycle];
}

int saucerDirectionFor(int playerShotsEnded, const Config &config) noexcept {
  const bool odd = playerShotsEnded % 2 != 0;
  return odd == config.saucerOddShotsGoRight ? 1 : -1;
}

bool saucerTimerRuns(float rackTopY, const Config &config) noexcept {
  return rackTopY > config.rackOrigin.y;
}

bool extraLifeDue(int score, bool alreadyAwarded, const Config &config) noexcept {
  return config.extraLifeScore > 0 && !alreadyAwarded && score >= config.extraLifeScore;
}

float rackStepXFor(int alive, const Config &config) noexcept {
  return alive == 1 ? config.lastAlienStepX : config.rackStepX;
}

} // namespace invaders
