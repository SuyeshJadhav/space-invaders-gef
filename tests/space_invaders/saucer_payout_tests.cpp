#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "saucer payout: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(fastSaucerConfig(), mode);
      const auto target = h.world.alienAt(4, 5)->entity;
      h.hold({SC::SDL_SCANCODE_LEFT}, 5); // Put the shot inside column 5.
      h.step(K(SC::SDL_SCANCODE_SPACE));
      h.hold({SC::SDL_SCANCODE_RIGHT}, 5); // Return to the gap for the saucer shot.
      h.idle(53);
      req(h.tick == 64 && !h.world.saucerActive());
      req(!h.scene.hasEntity(target) && h.world.alienAt(4, 5) == nullptr);
      req(h.world.status().score == 10 && h.world.playerBulletCount() == 0);
      req(h.scene.transform(h.world.turret()).position.x == 934.f);

      h.step(K(SC::SDL_SCANCODE_SPACE));
      req(h.world.saucerActive());
      const auto ship = h.world.saucer();
      while (h.tick < 135 && h.world.lastSaucerPrize() == 0)
        h.idle(1);
      req(h.world.lastSaucerPrize() == 50);
      req(h.world.status().score == 60 && h.world.playerShotsEnded() == 2);
      req(!h.scene.hasEntity(ship) && !h.world.saucerActive());
    }
  });
}
