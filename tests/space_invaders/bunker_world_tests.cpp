#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "bunker world: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(quietConfig(), mode);
      const auto &allocator = h.world.bunkerCellAllocator();
      req(h.world.bunkerCellCount() == 296 && h.world.bunkerCellCount(2) == 74);
      req(h.world.bunkerCellAlive({0, 0, 2}) && !h.world.bunkerCellAlive({0, 0, 1}));
      req(h.world.bunkerCellCount(-1) == 0 && !h.world.bunkerCellAlive({4, 0, 2}));
      req(allocator.pooled() == (mode == AllocationMode::Pool));
      req(allocator.capacity() == (mode == AllocationMode::Pool ? 296 : SIZE_MAX));
      req(allocator.full() == (mode == AllocationMode::Pool));
      req(h.world.poolUsage().cells == 296 && h.world.poolUsage().cellCapacity == allocator.capacity());
      req(h.scene.colliders().size() == 56);

      const auto turretX = h.scene.transform(h.world.turret()).position.x;
      req(turretX >= 914.f && turretX + h.world.config().turretSize.x <= 1006.f);
      engine::EntityId corner = 0;
      for (const auto &[id, shape] : h.scene.shapes()) {
        if (h.scene.transform(id).position != glm::vec2(662.f, 812.f))
          continue;
        req(shape.size == glm::vec2(8.f, 8.f) && !shape.texture);
        req(shape.color.r == 72 && shape.color.g == 220 && shape.color.b == 90 && shape.color.a == 255);
        req(h.scene.getCollider(id) == nullptr);
        corner = id;
      }
      req(corner != 0);

      for (int i = 0; i < 3; ++i)
        h.world.reset(h.scene, h.tick);
      req(!h.scene.hasEntity(corner));
      req(h.world.bunkerCellCount() == 296 && allocator.size() == 296);
      req(h.scene.shapes().size() == 352);
      h.world.clear(h.scene);
      req(allocator.size() == 0 && h.scene.shapes().empty() && h.scene.transforms().empty());

      auto none = quietConfig();
      none.bunkerCount = 0;
      Harness disabled(none, mode);
      req(disabled.world.bunkerCellCount() == 0 && disabled.scene.shapes().size() == 56);
    }
  });
}
