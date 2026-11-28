#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <algorithm>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "saucer prize: " #x)

namespace {

void fireAtLaunch(Harness &h, int direction) {
  req(h.tick == 64 && !h.world.saucerActive());
  h.step(K(SC::SDL_SCANCODE_SPACE));
  req(h.world.saucerActive() && h.world.saucerDirection() == direction);
  const auto ship = h.world.saucer();
  while (h.tick < 135 && h.world.status().score == 0)
    h.idle(1);
  req(h.world.status().score == (direction < 0 ? 100 : 50));
  req(h.world.lastSaucerPrize() == h.world.status().score);
  req(!h.world.saucerActive() && !h.scene.hasEntity(ship));
  req(h.world.playerBulletCount() == 0);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      auto bonus = fastSaucerConfig();
      bonus.extraLifeScore = 100;
      Harness first(bonus, mode);
      first.idle(64);
      req(first.world.playerShotsEnded() == 0);
      fireAtLaunch(first, -1);
      req(first.world.playerShotsEnded() == 1 && first.world.status().hiScore == 100);
      req(first.world.status().lives == 4 && first.world.status().extraLifeAwarded);
      first.idle(10);
      req(first.world.saucerActive());
      const auto nextShip = first.world.saucer();
      first.world.events().raise(SaucerHit{{}, nextShip, 300, first.world.status().round - 1},
                                 first.tick);
      first.idle(1);
      req(first.world.saucer() == nextShip && first.world.status().score == 100);
      for (int i = 0; i < 2; ++i)
        first.world.events().raise(SaucerHit{{}, nextShip, 50, first.world.status().round},
                                   first.tick);
      first.idle(1);
      req(first.world.status().score == 150 && first.world.lastSaucerPrize() == 50);
      req(!first.scene.hasEntity(nextShip) && first.world.playerShotsEnded() == 1);
      first.world.reset(first.scene, first.tick);
      req(first.world.lastSaucerPrize() == 0 && first.world.status().hiScore == 150);

      Harness second(fastSaucerConfig(), mode);
      second.step(K(SC::SDL_SCANCODE_SPACE));
      second.idle(63);
      req(second.world.playerShotsEnded() == 1 && second.world.status().score == 0);
      fireAtLaunch(second, 1);
      req(second.world.playerShotsEnded() == 2 && second.world.status().hiScore == 50);

      auto fire = fastSaucerConfig();
      fire.alienFireEnabled = true;
      fire.reloadRates = {0, 0, 0, 0, 0};
      Harness waiting(fire, mode);
      waiting.idle(65);
      const auto shots = waiting.world.alienShots();
      const auto squiggly = std::ranges::find(shots, ShotKind::Squiggly, &AlienShotInfo::kind);
      req(squiggly != shots.end() && squiggly->firedTick == 62 && squiggly->column == 10);
      req(!waiting.world.saucerActive());
      while (waiting.tick < 200 && waiting.scene.hasEntity(squiggly->entity)) {
        req(!waiting.world.saucerActive());
        waiting.idle(1);
      }
      req(!waiting.scene.hasEntity(squiggly->entity));
      req(waiting.world.saucerActive() && waiting.world.saucerDirection() == -1);

      fire.alienFireStartDelayTicks = 65; // The first eligible shot is Squiggly.
      Harness flying(fire, mode);
      flying.idle(65);
      req(flying.world.saucerActive() && flying.world.alienBulletCount() == 0);
      const auto ship = flying.world.saucer();
      flying.idle(1); // Tick 65 would fire Squiggly if the saucer did not occupy its task.
      req(flying.world.saucer() == ship && flying.world.alienBulletCount() == 0);
      flying.idle(1);
      const auto rolling = flying.world.alienShots();
      req(rolling.size() == 1 && rolling[0].kind == ShotKind::Rolling && rolling[0].firedTick == 66);
      flying.hold({SC::SDL_SCANCODE_LEFT}, 20); // Move out of the rolling shot's path.
      while (flying.tick <= 169) {
        const auto live = flying.world.alienShots();
        req(std::ranges::find(live, ShotKind::Squiggly, &AlienShotInfo::kind) == live.end());
        flying.idle(1);
      }
      req(!flying.world.saucerActive() && flying.world.turretAlive());
      flying.idle(1);
      const auto afterFlight = flying.world.alienShots();
      const auto resumed = std::ranges::find(afterFlight, ShotKind::Squiggly, &AlienShotInfo::kind);
      req(resumed != afterFlight.end() && resumed->firedTick == 170 && resumed->column == 10);
      req(!flying.world.saucerActive());
    }
  });
}
