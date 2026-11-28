#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "saucer timer: " #x)

int main() {
  return test::run([] {
    for (bool pause : {true, false}) {
      auto config = fastSaucerConfig();
      config.saucerTimerPausesInFlight = pause;
      Harness h(config);
      h.idle(65);
      req(h.world.saucerActive() && h.world.saucerTicksRemaining() == 10);
      const auto ship = h.world.saucer();

      h.idle(1);
      req(h.world.saucer() == ship && h.world.saucerTicksRemaining() == (pause ? 10 : 9));
      h.idle(103);
      req(h.world.saucer() == ship && h.scene.transform(ship).position.x == 512.f);
      h.idle(1);
      req(!h.world.saucerActive() && !h.scene.hasEntity(ship));
      req(h.world.saucerTicksRemaining() == (pause ? 10 : 0));
      h.idle(1);
      req(h.world.saucerActive() == !pause);
      req(h.world.saucerTicksRemaining() == (pause ? 9 : 10));
    }

    for (bool rearm : {true, false}) {
      auto config = fastSaucerConfig();
      config.saucerMinAliens = 56;
      config.saucerTimerRearmsBelowMinAliens = rearm;
      Harness h(config);
      h.idle(64);
      req(h.world.status().aliveAliens == 55 && h.world.saucerTicksRemaining() == 1);
      h.idle(1);
      req(!h.world.saucerActive() && h.world.saucerTicksRemaining() == (rearm ? 10 : 0));
      h.idle(1);
      req(!h.world.saucerActive() && h.world.saucerTicksRemaining() == (rearm ? 9 : 0));
    }
  });
}
