#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <cstdint>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "pools: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(quietConfig(), mode);
      req(h.world.aliens().size() == 55);
      req(h.world.status().aliveAliens == 55);
      req(h.world.alienAllocator().pooled() == (mode == AllocationMode::Pool));
      if (mode == AllocationMode::Pool) {
        req(h.world.alienAllocator().capacity() == 55);
        req(h.world.alienAllocator().full());
        req(h.world.playerBulletAllocator().capacity() == 1);
        req(h.world.alienBulletAllocator().capacity() == 3);
      } else {
        req(!h.world.alienAllocator().full());
        req(h.world.alienAllocator().capacity() == SIZE_MAX);
        req(!h.world.playerBulletAllocator().pooled());
        req(!h.world.alienBulletAllocator().pooled());
      }
      auto p = h.scene.transform(h.world.alienAt(0, 0)->entity).position;
      req(p.x == 584.f && p.y == 188.f);
      p = h.scene.transform(h.world.alienAt(4, 10)->entity).position;
      req(p.x == 1224.f && p.y == 444.f);
      req(h.world.alienAt(0, 0)->points == 30 && h.world.alienAt(4, 0)->points == 10);
      req(h.scene.getCollider(h.world.alienAt(2, 5)->entity)->size == glm::vec2(48.f, 32.f));
      req(h.scene.transform(h.world.turret()).position == glm::vec2(934.f, 940.f));
      req(h.world.turretAlive());

      // reset_three_times_pool_mode: a restart must not leave pooled objects alive.
      for (int i = 0; i < 3; ++i)
        h.world.reset(h.scene, h.tick); // must not throw length_error
      req(h.world.alienAllocator().size() == 55);
      req(h.world.status().round == 3);
      req(h.scene.colliders().size() == 56); // 55 aliens + turret, nothing leaked
      h.world.clear(h.scene);
      req(h.world.alienAllocator().size() == 0 && h.world.playerBulletAllocator().size() == 0 &&
          h.world.alienBulletAllocator().size() == 0);
      req(h.scene.colliders().size() == 0);
    }
  });
}
