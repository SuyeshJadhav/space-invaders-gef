#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "bunker sweep: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      for (float speed : {8400.f, 60000.f}) {
        auto config = quietConfig();
        config.turretStart.x = 642.f;
        config.playerBulletSpeed = speed;
        config.bunkerSplash = 0;
        Harness h(config, mode);
        req(h.world.tryFirePlayer(h.scene, h.tick));
        const auto shot = h.world.bulletEntities(BulletOwner::Player).front();
        const auto start = h.scene.transform(shot).position;
        const float endBottom = start.y - speed / 60.f + config.playerBulletSize.y;
        const auto firstCell = bunkerCellPosition({0, 7, 2}, config);
        req(start.x >= firstCell.x &&
            start.x + config.playerBulletSize.x <= firstCell.x + kBunkerCellSize);
        req(start.y > firstCell.y + kBunkerCellSize && endBottom < config.bunkerOrigin.y);
        req((endBottom < config.fieldOrigin.y) == (speed == 60000.f));

        h.idle(1);
        req(!h.world.bunkerCellAlive({0, 7, 2}));
        req(h.world.bunkerCellAlive({0, 6, 2}) && h.world.bunkerCellCount(0) == 73);
        req(!h.scene.hasEntity(shot) && h.world.playerShotsEnded() == 1);
        req(h.world.status().score == 0);
      }
    }
  });
}
