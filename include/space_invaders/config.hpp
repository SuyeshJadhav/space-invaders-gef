#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/vec2.hpp>

namespace invaders {

/** Every tunable number of the game. Defaults follow the plan's global constraints. */
struct Config {
  int rows = 5, columns = 11;
  // ROM scores in points, from top to bottom. Extra rows reuse the last entry.
  std::array<int, 5> alienRowScores{30, 20, 20, 10, 10};
  float cellPitch = 64;
  glm::vec2 alienSize{48, 32};
  glm::vec2 fieldOrigin{512, 28}, fieldSize{896, 1024};
  glm::vec2 rackOrigin{576, 188};
  float rackStepX = 8, rackDropY = 32;
  glm::vec2 turretSize{52, 32}, turretStart{934, 940};
  float turretStepX = 4;
  glm::vec2 playerBulletSize{4, 16};
  float playerBulletSpeed = 960;
  std::size_t maxPlayerBullets = 1;
  glm::vec2 alienBulletSize{8, 24};
  // ROM: 4 or 5 native px per 3 loops, scaled by 4 units/px at 60 loops/s.
  float alienBulletSpeed = 320, alienBulletFastSpeed = 400;
  int fastBulletThreshold = 8; // ASSUMPTION: faster at 8 aliens or fewer.
  std::size_t maxAlienBullets = 3;
  bool alienFireEnabled = true;
  int lives = 3;
  std::int64_t respawnDelayTicks = 120; // ROM: 128 interrupts, approximated as 2 s at 60 Hz.
  std::int64_t chordWindowTicks = 4;
  int smartBombs = 3;
  std::int64_t smartBombCooldownTicks = 300;
  int smartBombColumns = 3;

  std::int64_t alienFireStartDelayTicks = 60; // ASSUMPTION: 60 game loops = 1 second.
  int shotTaskPeriodTicks = 3; // ROM: each task runs once per 3 loops. Minimum 3 ticks.
  int rollingShotPhaseTick = 0; // ASSUMPTION: Rolling runs in the first slot of each cycle.
  bool shotTableColumnOneIsLeftmost = true; // ASSUMPTION: native column 1 maps to the left edge.
  bool advanceShotColumnOnMiss = false; // ROM table advances on firing, per the spec.
  // ROM table stores 1-based columns. Lookup converts them to zero-based game columns.
  std::array<int, 21> shotColumnTable{
      1, 7, 1, 1, 1, 4, 11, 1, 6, 3, 1, 1, 11, 9, 2, 8, 2, 11, 4, 7, 10};
  // ROM cursor windows use inclusive zero-based table indices.
  std::array<int, 2> plungerColumnRange{0, 15};
  std::array<int, 2> squigglyColumnRange{6, 20};
  // ROM score thresholds map directly to points. Each reload step takes one task cycle.
  std::array<int, 4> reloadScoreLimits{200, 1000, 2000, 3000};
  std::array<int, 5> reloadRates{48, 16, 11, 8, 7};

  float lastAlienStepX = 12; // ROM: 3 native px per step × 4 units/px.
  // ASSUMPTION: native drops {0, 24, 40, 48, 48, 48, 56, 56, 56} × 4 units/px.
  std::array<float, 9> waveStartDrops{0, 96, 160, 192, 192, 192, 224, 224, 224};
  std::int64_t waveDelayTicks = 60; // ASSUMPTION: 60 loops = 1 second between waves.
  int extraLifeScore = 1500; // ROM: 1500 points. A value of 0 or less disables the award.

  bool saucerEnabled = true;
  std::int64_t saucerIntervalTicks = 1536; // ROM: 0x0600 loops, one tick per loop.
  int saucerMinAliens = 8; // ROM: 8 living aliens minimum.
  bool saucerTimerPausesInFlight = true; // ASSUMPTION: flight does not advance the countdown.
  bool saucerTimerRearmsBelowMinAliens = true; // ASSUMPTION: restart an expired timer below the minimum.
  float saucerSpeedX = 8; // ASSUMPTION: 2 native px per loop × 4 units/px.
  glm::vec2 saucerSize{64, 28}; // ASSUMPTION: 16 × 7 native px × 4 units/px.
  float saucerY = 92; // ASSUMPTION: field origin 28 + 16 native px × 4 units/px.
  bool saucerOddShotsGoRight = true; // ASSUMPTION: odd player-shot count points right.
  // ROM table in tens of points. The ROM wraps after 15 of its 16 entries.
  std::array<int, 16> saucerPrizes{100, 50, 50, 100, 150, 100, 100, 50,
                                  300, 100, 100, 100, 50, 150, 100, 50};
  int saucerPrizeCycle = 15;
  std::int64_t saucerScoreShowTicks = 60; // ASSUMPTION: 60 loops = 1 second.

  int bunkerCount = 4; // Arcade has 4 shields.
  // ASSUMPTION: our layout for shields measuring 22 × 16 native px (88 × 64 units).
  glm::vec2 bunkerOrigin{646, 812};
  float bunkerPitchX = 180;
  int bunkerSplash = 1; // ASSUMPTION: 1 cell of splash around the hit yields a 3×3 grid.
  bool rackErasesBunkers = true; // ASSUMPTION: rack contact erodes shields.
  bool redrawBunkersEachWave = true; // ASSUMPTION: player-one shields redraw with each new rack.

  std::size_t maxEffects = 8; // Effects pool capacity chosen for this game.
  std::int64_t alienBlastTicks = 16; // ASSUMPTION: 16 loops, one tick per loop.
  bool rackPausesForAlienBlast = true;
  std::int64_t puffTicks = 8; // ASSUMPTION: 8 loops, one tick per loop.
  glm::vec2 shotPuffSize{16, 16}; // ASSUMPTION: 4 × 4 native px × 4 units/px.
  bool shotCancelsAlienShot = true;
  std::int64_t playerBlowUpTicks = 60; // ASSUMPTION: 60 loops = 1 second.
  std::int64_t blowUpFrameTicks = 8; // ASSUMPTION: one frame per 8 loops.
  bool freezeWhilePlayerDead = true;
};

} // namespace invaders
