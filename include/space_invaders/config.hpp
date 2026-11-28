#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/vec2.hpp>

namespace invaders {

/** Every tunable number of the game. Defaults follow the plan's global constraints. */
struct Config {
  int rows = 5, columns = 11;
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
  float alienBulletSpeed = 320, alienBulletFastSpeed = 400;
  int fastBulletThreshold = 8;
  std::size_t maxAlienBullets = 3;
  std::int64_t alienFireGapMax = 60, alienFireGapMin = 20;
  bool alienFireEnabled = true;
  int lives = 3;
  std::int64_t respawnDelayTicks = 120;
  std::int64_t chordWindowTicks = 4;
  int smartBombs = 3;
  std::int64_t smartBombCooldownTicks = 300;
  int smartBombColumns = 3;

  std::int64_t alienFireStartDelayTicks = 60; // ASSUMPTION: 60 game loops = 1 second.
  int shotTaskPeriodTicks = 3; // ROM runs each of its 3 shot tasks once every 3 loops.
  // ROM score thresholds map directly to points. Each reload step takes 3 ticks.
  std::array<int, 4> reloadScoreLimits{200, 1000, 2000, 3000};
  std::array<int, 5> reloadRates{48, 16, 11, 8, 7};
};

} // namespace invaders
