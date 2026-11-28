#pragma once

#include <space_invaders/config.hpp>
#include <space_invaders/objects.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace invaders {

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
