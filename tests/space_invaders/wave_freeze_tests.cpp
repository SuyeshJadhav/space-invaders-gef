#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "wave freeze: " #x)

namespace {

void waveStartsOnRespawn(AllocationMode mode, std::int64_t waveDelay) {
  auto config = fastSaucerConfig();
  config.waveDelayTicks = waveDelay;
  config.respawnDelayTicks = 10;
  config.saucerTimerPausesInFlight = false;
  Harness h(config, mode);
  h.idle(65);
  const auto ship = h.world.saucer();
  req(ship != 0);

  for (const Alien *alien : h.world.aliens())
    h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
  h.idle(1);
  req(h.world.status().wave == 1 && h.world.status().aliveAliens == 0);

  const auto position = h.scene.transform(ship).position;
  const auto timer = h.world.saucerTicksRemaining();
  const auto rack = h.world.rackReference();
  const auto respawn = h.tick + config.respawnDelayTicks;
  h.world.events().raise(PlayerHit{{}, h.world.status().round}, h.tick);
  while (h.tick < respawn) {
    h.idle(1);
    req(h.world.frozen() && h.world.status().lives == 2);
    req(h.world.status().wave == 1 && h.world.status().aliveAliens == 0);
    req(h.world.saucer() == ship && h.scene.hasEntity(ship));
    req(h.scene.transform(ship).position == position && h.world.saucerTicksRemaining() == timer);
    req(h.world.rackReference() == rack);
  }
  h.idle(1);
  req(h.world.turretAlive() && !h.world.frozen());
  req(h.world.status().wave == 2 && h.world.status().aliveAliens == 55);
  req(!h.world.saucerActive() && !h.scene.hasEntity(ship));
  req(h.world.rackReference() == glm::vec2(584.f, 284.f));
  req(h.world.status().score == 990 && h.world.status().lives == 2);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      waveStartsOnRespawn(mode, 2); // WaveStart is due during the freeze.
      waveStartsOnRespawn(mode, 11); // WaveStart and PlayerRespawn are due on the same tick.
    }
  });
}
