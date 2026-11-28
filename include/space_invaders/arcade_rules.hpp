#pragma once

#include <space_invaders/config.hpp>
#include <space_invaders/objects.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace invaders {

// ROM table in native 1-based column order.
inline constexpr std::array<int, 21> kShotColumnTable{
    1, 7, 1, 1, 1, 4, 11, 1, 6, 3, 1, 1, 11, 9, 2, 8, 2, 11, 4, 7, 10};

struct ColumnCursor {
  int index;
  int first;
  int last;
};

int reloadRateForScore(int score, const Config &) noexcept;
std::optional<ShotKind> shotKindForTick(std::int64_t tick, const Config &) noexcept;
int shotSteps(std::int64_t firedTick, std::int64_t now, const Config &) noexcept;
bool reloadAllows(const std::vector<int> &otherLiveSteps, int reloadRate) noexcept;
int nextTableColumn(ColumnCursor &, const Config &) noexcept;
int columnUnder(float x, float rackLeftX, const Config &) noexcept;

float waveStartDrop(int wave, const Config &) noexcept;
int saucerPrize(int playerShotsEnded, const Config &) noexcept;
int saucerDirectionFor(int playerShotsEnded, const Config &) noexcept;
bool saucerTimerRuns(float rackTopY, const Config &) noexcept;
bool extraLifeDue(int score, bool alreadyAwarded, const Config &) noexcept;
float rackStepXFor(int alive, const Config &) noexcept;

} // namespace invaders
