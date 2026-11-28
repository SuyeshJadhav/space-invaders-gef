#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "shot sweep: " #x)

namespace {

void shotsCross(AllocationMode mode, float speed, int leftTicks, bool enabled, bool cancel) {
  auto config = arcadeFireConfig();
  config.playerBulletSpeed = speed;
  config.shotCancelsAlienShot = enabled;
  Harness h(config, mode);
  h.hold({SC::SDL_SCANCODE_LEFT}, leftTicks);
  h.idle(61 - leftTicks);
  const auto shots = h.world.alienShots();
  req(shots.size() == 1 && shots[0].kind == ShotKind::Rolling && shots[0].firedTick == 60);
  const auto rolling = shots[0].entity;
  req(h.scene.transform(rolling).position == glm::vec2(932.f, 477.f));
  req(h.world.tryFirePlayer(h.scene, h.tick));
  const auto player = h.world.bulletEntities(BulletOwner::Player).front();
  req(h.scene.transform(player).position.y == 923.f);
  h.idle(1);
  req(!h.scene.hasEntity(rolling) == cancel);
  if (!cancel)
    return;

  req(!h.scene.hasEntity(player) && h.world.playerShotsEnded() == 1);
  req(h.world.status().score == 0 && h.world.effectCount() == 1);
  for (const auto &[id, shape] : h.scene.shapes()) {
    if (shape.size == config.shotPuffSize && !h.scene.getCollider(id)) {
      const auto position = h.scene.transform(id).position;
      req(position.x == 938.f && position.y > 501.f && position.y < 507.f);
      return;
    }
  }
  req(false);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      shotsCross(mode, 36000.f, 5, true, true);
      shotsCross(mode, 72000.f, 5, true, true); // The player bolt also leaves the field.
      shotsCross(mode, 36000.f, 8, true, false); // The bolts pass in different lanes.
      shotsCross(mode, 36000.f, 5, false, false);
    }
  });
}
