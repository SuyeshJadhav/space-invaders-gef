#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "arcade config: " #x)

namespace {

void configuredScores(AllocationMode mode) {
  auto config = quietConfig();
  config.rows = 6;
  config.alienRowScores = {37, 21, 23, 7, 9};
  Harness h(config, mode);
  req(h.world.alienAt(0, 0)->points == 37 && h.world.alienAt(2, 0)->points == 23);
  req(h.world.alienAt(3, 0)->points == 7 && h.world.alienAt(5, 0)->points == 9);
  for (int row = 0; row < 6; ++row)
    h.world.events().raise(AlienKilled{{}, h.world.alienAt(row, 0)->entity}, h.tick);
  h.idle(1);
  req(h.world.status().score == 106 && h.world.status().hiScore == 106);
}

void configuredShotColumns(AllocationMode mode) {
  auto config = arcadeFireConfig();
  config.alienFireStartDelayTicks = 0;
  config.alienBulletSpeed = 60000.f; // Each shot clears before the next task fires.
  config.plungerColumnRange = {2, 3};
  config.squigglyColumnRange = {4, 5};
  config.shotColumnTable = {1, 7, 4, 5, 8, 9, 11, 1, 6, 3, 1, 1, 11, 9, 2, 8, 2, 11, 4, 7, 10};
  Harness h(config, mode);
  const auto checkShot = [&](ShotKind kind, std::int64_t tick, int column) {
    req(h.tick == tick);
    h.idle(1);
    const auto shots = h.world.alienShots();
    req(shots.size() == 1 && shots[0].kind == kind);
    req(shots[0].firedTick == tick && shots[0].column == column);
  };

  h.idle(1);
  checkShot(ShotKind::Plunger, 1, 3);
  checkShot(ShotKind::Squiggly, 2, 7);
  h.idle(1);
  checkShot(ShotKind::Plunger, 4, 4);
  checkShot(ShotKind::Squiggly, 5, 8);
  h.idle(1);
  checkShot(ShotKind::Plunger, 7, 3);
  checkShot(ShotKind::Squiggly, 8, 7);
  h.step(K(SC::SDL_SCANCODE_R));
  checkShot(ShotKind::Rolling, 10, 6);
  req(h.world.status().round == 1);
  checkShot(ShotKind::Plunger, 11, 3);
  checkShot(ShotKind::Squiggly, 12, 7);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      configuredScores(mode);
      configuredShotColumns(mode);
    }
  });
}
