#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "turret: " #x)

namespace {
float turretX(Harness &h) { return h.scene.transform(h.world.turret()).position.x; }
} // namespace

int main() {
  return test::run([] {
    {
      Harness h(quietConfig());
      h.hold({SC::SDL_SCANCODE_RIGHT}, 10);
      req(turretX(h) == 974.f);
      h.hold({SC::SDL_SCANCODE_RIGHT}, 200);
      req(turretX(h) == 1356.f); // clamped at field right edge minus turret width
      h.hold({SC::SDL_SCANCODE_LEFT}, 400);
      req(turretX(h) == 512.f); // clamped at field left edge
      h.idle(1);
    }
    // second_shot_refused_both_modes
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(quietConfig(), mode);
      h.hold({SC::SDL_SCANCODE_LEFT}, 400);
      req(turretX(h) == 512.f);
      h.idle(1);
      h.step(K(SC::SDL_SCANCODE_SPACE));
      req(h.world.playerBulletCount() == 1);
      req(h.world.playerBulletAllocator().size() == 1);
      auto b = h.world.bulletEntities(BulletOwner::Player)[0];
      float y0 = h.scene.transform(b).position.y;
      req(h.scene.transform(b).position.x == 536.f);
      h.step(K());
      req(test::near(h.scene.transform(b).position.y, y0 - 16.f));
      h.step(K(SC::SDL_SCANCODE_SPACE));
      req(h.world.playerBulletCount() == 1); // refused, no throw
      req(h.world.playerBulletAllocator().size() == 1);
      h.idle(70); // x=536 misses every column
      req(h.world.playerBulletCount() == 0);
      req(h.world.playerBulletAllocator().size() == 0);
      req(h.scene.colliders().size() == 56); // the bullet entity is gone too
      h.hold({SC::SDL_SCANCODE_SPACE}, 5);
      req(h.world.playerBulletCount() == 1); // a held key fires only on press
    }
  });
}
