#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "shot bunker order: " #x)

namespace {

Config shotShieldConfig(float alienSpeed) {
  auto config = arcadeFireConfig();
  config.bunkerCount = 1;
  config.bunkerOrigin.x = 922.f;
  config.bunkerSplash = 0;
  config.playerBulletSpeed = 36000.f;
  config.alienBulletSpeed = alienSpeed;
  return config;
}

void shotAndShield(const Config &config, AllocationMode mode, float alienY, bool cancel,
                   bool bottomHit, bool topHit) {
  Harness h(config, mode);
  h.hold({SC::SDL_SCANCODE_LEFT}, 5);
  h.idle(56);
  const auto shots = h.world.alienShots();
  req(shots.size() == 1 && shots[0].kind == ShotKind::Rolling && shots[0].firedTick == 60);
  const auto rolling = shots[0].entity;
  req(h.scene.transform(rolling).position == glm::vec2(932.f, 477.f));
  h.scene.transform(rolling).position.y = alienY;

  req(h.world.tryFirePlayer(h.scene, h.tick));
  const auto player = h.world.bulletEntities(BulletOwner::Player).front();
  req(h.scene.transform(player).position == glm::vec2(938.f, 923.f));
  req(h.world.bunkerCellAlive({0, 7, 2}) && h.world.bunkerCellAlive({0, 0, 2}));
  h.idle(1);

  req(h.scene.hasEntity(rolling) == !(cancel || topHit));
  req(!h.scene.hasEntity(player) && h.world.playerShotsEnded() == 1);
  req(h.world.bunkerCellAlive({0, 7, 2}) == !bottomHit);
  req(h.world.bunkerCellAlive({0, 0, 2}) == !topHit);
  req(h.world.bunkerCellCount() == 74u - bottomHit - topHit);
  req(h.world.effectCount() == static_cast<unsigned>(cancel + bottomHit + topHit));
  req(h.world.status().score == 0 && h.world.turretAlive());
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      // Bolts meet below the shield, or the player bolt reaches it first.
      shotAndShield(shotShieldConfig(320.f), mode, 895.f, true, false, false);
      shotAndShield(shotShieldConfig(320.f), mode, 760.f, false, true, false);
      // Both bolts hit opposite faces before they can cancel.
      shotAndShield(shotShieldConfig(12000.f), mode, 787.f, false, true, true);
      // The bolts still overlap at the endpoint, where the alien bolt would already hit the shield.
      auto endpoint = shotShieldConfig(2100.f);
      endpoint.playerBulletSpeed = 60.f;
      endpoint.bunkerOrigin.y = 945.f;
      shotAndShield(endpoint, mode, 890.f, true, false, false);
    }
  });
}
