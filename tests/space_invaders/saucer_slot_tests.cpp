#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <algorithm>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "saucer slot: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      auto config = fastSaucerConfig();
      config.alienFireEnabled = true;
      config.reloadRates = {0, 0, 0, 0, 0};
      config.alienBulletSpeed = 315.f;
      Harness h(config, mode);
      h.idle(116);
      const auto before = h.world.alienShots();
      const auto squiggly = std::ranges::find(before, ShotKind::Squiggly, &AlienShotInfo::kind);
      req(squiggly != before.end() && squiggly->firedTick == 62 && squiggly->column == 10);
      req(h.scene.hasEntity(squiggly->entity) && h.world.bunkerCellAlive({3, 0, 7}));
      req(!h.world.saucerActive());

      h.idle(1); // Tick 116 is a Squiggly firing tick and the old shot hits bunker 3.
      req(!h.scene.hasEntity(squiggly->entity) && !h.world.bunkerCellAlive({3, 0, 7}));
      req(h.world.saucerActive() && h.world.saucerDirection() == -1);
      const auto after = h.world.alienShots();
      req(std::ranges::find(after, ShotKind::Squiggly, &AlienShotInfo::kind) == after.end());

      config.saucerIntervalTicks = 11;
      config.alienFireStartDelayTicks = 65;
      Harness expiresNow(config, mode);
      expiresNow.idle(66); // First expiry and first shot attempt share tick 65.
      const auto sameTick = expiresNow.world.alienShots();
      req(sameTick.size() == 1 && sameTick[0].kind == ShotKind::Squiggly);
      req(sameTick[0].firedTick == 65 && !expiresNow.world.saucerActive());
    }
  });
}
