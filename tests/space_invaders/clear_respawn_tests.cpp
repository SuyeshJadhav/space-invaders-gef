#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "clear respawn: " #x)

int main() {
  return test::run([] {
    auto config = quietConfig();
    config.respawnDelayTicks = 5;
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(config, mode);
      const int oldRound = h.world.status().round;
      h.world.events().raise(PlayerHit{{}, oldRound}, h.tick);
      h.idle(1);
      req(!h.world.turretAlive() && h.world.status().lives == 2);

      h.world.clear(h.scene);
      h.world.start(h.scene, h.tick);
      req(h.world.turretAlive() && h.world.status().lives == 3);
      h.world.events().raise(PlayerHit{{}, h.world.status().round}, h.tick);
      h.idle(1);
      req(!h.world.turretAlive() && h.world.status().lives == 2);

      h.idle(4); // Through tick 5, the first cannon's respawn deadline.
      req(!h.world.turretAlive());
      req(h.scene.getCollider(h.world.turret()) == nullptr);
      h.idle(1); // Tick 6 is the second cannon's own deadline.
      req(h.world.turretAlive() && h.scene.getCollider(h.world.turret()));
      req(h.world.status().round == oldRound + 1 && h.world.status().lives == 2);
    }
  });
}
