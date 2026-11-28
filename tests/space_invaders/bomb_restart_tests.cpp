#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "bomb restart: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(quietConfig(), mode);
      const auto chord = K(SC::SDL_SCANCODE_LEFT, SC::SDL_SCANCODE_RIGHT);
      h.idle(20);
      h.step(chord);
      req(h.world.status().bombsLeft == 2 && h.world.status().score == 30);
      h.step(K(SC::SDL_SCANCODE_R));
      h.step(chord); // Fresh chord on the tick that processes the restart.
      req(h.world.status().round == 1);
      req(h.world.status().bombsLeft == 2 && h.world.status().score == 30);
      req(h.world.status().aliveAliens == 52 && h.world.alienAt(4, 5) == nullptr);

      const auto nextBombTick = h.tick - 1 + h.world.config().smartBombCooldownTicks;
      h.idle(1);
      h.step(chord);
      req(h.world.status().bombsLeft == 2 && h.world.status().score == 30);
      h.idle(static_cast<int>(nextBombTick - h.tick));
      h.step(chord);
      req(h.world.status().bombsLeft == 1 && h.world.status().score == 60);
      req(h.world.status().aliveAliens == 49 && h.world.alienAt(3, 5) == nullptr);
    }
  });
}
