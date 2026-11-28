#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "bunker redraw: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      for (bool emptyShield : {false, true}) {
        auto config = quietConfig();
        config.redrawBunkersEachWave = false;
        config.bunkerCount = 1;
        config.bunkerSplash = emptyShield ? kBunkerCols : 0;
        config.turretStart.x = 642.f;
        Harness h(config, mode);
        req(h.world.bunkerCellCount(0) == 74);
        const CellIndex hit{0, 7, 2};
        const CellIndex top{0, 0, 2};
        engine::EntityId topCell = 0;
        for (const auto &[id, shape] : h.scene.shapes()) {
          if (h.scene.transform(id).position == bunkerCellPosition(top, config))
            topCell = id;
        }
        req(topCell != 0);

        h.step(K(SC::SDL_SCANCODE_SPACE));
        h.idle(10);
        const auto survivingCells = emptyShield ? 0u : 73u;
        req(h.world.bunkerCellCount(0) == survivingCells && !h.world.bunkerCellAlive(hit));
        for (const auto *alien : h.world.aliens())
          h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
        h.idle(61);
        req(h.world.status().wave == 2 && h.world.status().aliveAliens == 55);
        req(h.world.bunkerCellCount(0) == survivingCells && !h.world.bunkerCellAlive(hit));
        req(h.world.bunkerCellAlive(top) == !emptyShield && h.scene.hasEntity(topCell) == !emptyShield);

        h.world.reset(h.scene, h.tick);
        req(h.world.status().wave == 1 && h.world.status().round == 1);
        req(h.world.bunkerCellCount(0) == 74 && h.world.bunkerCellAlive(hit));
        req(h.world.bunkerCellAlive(top) && !h.scene.hasEntity(topCell));
      }
    }
  });
}
