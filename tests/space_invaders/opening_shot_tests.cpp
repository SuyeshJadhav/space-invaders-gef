#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "opening shot: " #x)

int main() {
  return test::run([] {
    const Config config;
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      for (const int startTick : {0, 1, 2}) {
        engine::Scene scene;
        InvadersWorld world(config, mode, 481);
        world.start(scene, startTick);
        for (int elapsed = 0; elapsed < config.alienFireStartDelayTicks; ++elapsed) {
          world.step(scene, {}, {}, startTick + elapsed, 1.f / 60.f);
          req(world.alienBulletCount() == 0);
        }
        world.step(scene, {}, {}, startTick + config.alienFireStartDelayTicks, 1.f / 60.f);
        const auto shots = world.alienShots();
        req(shots.size() == 1);
        req(shots.front().kind == ShotKind::Rolling);
        req(shots.front().firedTick - startTick == config.alienFireStartDelayTicks);
      }
    }
  });
}
