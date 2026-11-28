#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <space_invaders/arcade_rules.hpp>
#include <space_invaders/rules.hpp>

#include <array>
#include <utility>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "arcade acceptance: " #x)

namespace {

void kill(Harness &h, const Alien &alien) {
  h.world.events().raise(AlienKilled{{}, alien.entity}, h.tick);
}

void advanceToNextWave(Harness &h) {
  const int wave = h.world.status().wave;
  h.idle(60);
  req(h.world.status().wave == wave && h.world.status().aliveAliens == 0);
  h.idle(1);
  req(h.world.status().wave == wave + 1 && h.world.status().aliveAliens == 55);
}

// A1 and A2 use default timing and rack motion with alien fire disabled.
void saucerTimingAndThreshold() {
  Harness standard(quietConfig(), AllocationMode::Pool, 481);
  while (standard.tick <= 2524) {
    standard.idle(1);
    req(!standard.world.saucerActive());
  }
  standard.idle(1);
  req(standard.world.saucerActive() && standard.world.saucerDirection() == -1);
  req(standard.scene.transform(standard.world.saucer()).position == glm::vec2(1344.f, 92.f));

  for (int keep : {7, 8}) {
    Harness limited(quietConfig(), AllocationMode::Pool, 1234);
    // Keep adjacent top-row aliens so invasion does not truncate the observation.
    for (const Alien *alien : limited.world.aliens())
      if (alien->row != 0 || alien->column >= keep)
        kill(limited, *alien);
    bool sawSaucer = false;
    while (limited.tick < 6000) {
      limited.idle(1);
      if (limited.world.saucerActive()) {
        req(limited.world.rackReference().y > 188.f);
        sawSaucer = true;
      }
    }
    req(limited.world.status().state == RoundState::Playing);
    req(limited.world.status().aliveAliens == keep && limited.world.rackReference().y > 188.f);
    req(sawSaucer == (keep == 8));
  }
}

void prizeReloadAndSpeedRules() {
  const Config config;
  // A3: three complete cycles, excluding the unused sixteenth entry.
  constexpr std::array prizes{100, 50, 50, 100, 150, 100, 100, 50, 300, 100, 100, 100, 50, 150, 100};
  for (int shot = 0; shot < 45; ++shot)
    req(saucerPrize(shot, config) == prizes[shot % prizes.size()]);

  // A4: both sides of every score boundary.
  constexpr std::array reload{std::pair{200, 48}, std::pair{201, 16}, std::pair{1000, 16},
                              std::pair{1001, 11}, std::pair{2000, 11}, std::pair{2001, 8},
                              std::pair{3000, 8}, std::pair{3001, 7}};
  for (const auto &[score, rate] : reload)
    req(reloadRateForScore(score, config) == rate);

  // A8: the last alien steps 12 units each tick, and shots speed up at eight.
  req(alienBulletSpeedFor(9, config) == 320.f && alienBulletSpeedFor(8, config) == 400.f);
  Harness last(quietConfig(), AllocationMode::Pool, 481);
  const auto survivor = last.world.alienAt(2, 5)->entity;
  for (const Alien *alien : last.world.aliens())
    if (alien->entity != survivor)
      kill(last, *alien);
  last.idle(55);
  req(last.scene.transform(survivor).position.x == 904.f);
  last.idle(1);
  req(last.scene.transform(survivor).position.x == 916.f);
  last.idle(1);
  req(last.scene.transform(survivor).position.x == 928.f);
}

// A5: kills are handled one at a time across the first four waves.
void extraLifeOnceAt1500() {
  Harness h(quietConfig(), AllocationMode::Pool, 481);
  int expectedScore = 0;
  for (int wave = 1; wave <= 4; ++wave) {
    req(h.world.status().wave == wave);
    while (h.world.status().aliveAliens > 0) {
      const Alien *alien = h.world.aliens().front();
      expectedScore += alien->points;
      kill(h, *alien);
      h.idle(1);
      req(h.world.status().score == expectedScore && h.world.status().hiScore == expectedScore);
      req(h.world.status().lives == (expectedScore < 1500 ? 3 : 4));
      req(h.world.status().extraLifeAwarded == (expectedScore >= 1500));
    }
    if (wave < 4) {
      h.idle(59); // The last kill already processed the first tick of the wave gap.
      h.idle(1);
    }
  }
  req(h.world.status().score == 3960 && h.world.status().lives == 4);
}

// A6 and A9: erode a shield, observe the next ten racks, then reset three times.
void tenWavesThreeResetsPool() {
  Harness h(quietConfig(), AllocationMode::Pool, 1234);
  h.hold({SC::SDL_SCANCODE_LEFT}, 73);
  h.step(K(SC::SDL_SCANCODE_SPACE));
  h.idle(10);
  req(!h.world.bunkerCellAlive({0, 7, 2}) && h.world.bunkerCellCount(0) == 69);
  req(h.world.playerShotsEnded() == 1);

  constexpr std::array startY{284.f, 348.f, 380.f, 380.f, 380.f, 412.f, 412.f, 412.f,
                              284.f, 348.f};
  for (float y : startY) {
    for (const Alien *alien : h.world.aliens())
      kill(h, *alien);
    advanceToNextWave(h);
    req(h.scene.transform(h.world.alienAt(0, 0)->entity).position == glm::vec2(584.f, y));
    req(h.world.bunkerCellAlive({0, 7, 2}) && h.world.bunkerCellCount() == 296);
    req(h.world.effectCount() == 0 && !h.world.saucerActive());
  }
  req(h.world.status().wave == 11 && h.world.status().score == 9900);
  for (int round = 1; round <= 3; ++round) {
    const auto oldTurret = h.world.turret();
    h.world.reset(h.scene, h.tick);
    req(!h.scene.hasEntity(oldTurret) && h.world.turretAlive());
    req(h.world.status().round == round && h.world.status().wave == 1);
    req(h.world.rackReference() == glm::vec2(584.f, 188.f));
    const auto usage = h.world.poolUsage();
    req(usage.pooled && usage.aliens == 55 && usage.cells == 296 && usage.effects == 0);
    req(!h.world.saucerActive() && h.world.playerShotsEnded() == 0);
    req(h.world.status().score == 0 && h.world.status().hiScore == 9900);
  }
}

// A7: an invasion ends the round with every life intact.
void invasionEndsTheRound() {
  auto config = quietConfig();
  config.rackOrigin.y = 620.f;
  Harness h(config, AllocationMode::Pool, 481);
  h.idle(990); // The rack reaches the turret row on the first edge drop.
  req(h.world.rackReference().y == 620.f);
  req(h.world.status().state == RoundState::Playing && h.world.status().lives == 3);
  h.idle(1);
  req(h.world.rackReference().y == 652.f);
  req(h.world.status().state == RoundState::Lost && h.world.status().lives == 3);
}

// A10: alternate Space for exactly 5000 ticks with bunkers and alien fire enabled.
void poolHeapIdentical5000Ticks() {
  auto config = arcadeFireConfig();
  config.bunkerCount = 4;
  config.lives = 1000;
  Harness pool(config, AllocationMode::Pool, 1234);
  Harness heap(config, AllocationMode::Heap, 1234);
  bool sawAlienShot = false;
  const auto fire = K(SC::SDL_SCANCODE_SPACE);
  while (pool.tick < 5000) {
    const auto keyboard = pool.tick % 2 == 0 ? fire : K();
    pool.step(keyboard);
    heap.step(keyboard);
    req(pool.world.status().score == heap.world.status().score);
    req(pool.world.status().lives == heap.world.status().lives);
    req(pool.world.status().wave == heap.world.status().wave);
    req(pool.world.bunkerCellCount() == heap.world.bunkerCellCount());
    req(pool.world.effectCount() == heap.world.effectCount());
    req(pool.world.saucerActive() == heap.world.saucerActive());
    const auto pooledShots = pool.world.alienShots();
    const auto heapShots = heap.world.alienShots();
    req(pooledShots.size() == heapShots.size());
    sawAlienShot |= !pooledShots.empty();
    for (std::size_t i = 0; i < pooledShots.size(); ++i) {
      req(pooledShots[i].entity == heapShots[i].entity && pooledShots[i].kind == heapShots[i].kind);
      req(pooledShots[i].firedTick == heapShots[i].firedTick &&
          pooledShots[i].column == heapShots[i].column);
    }
  }
  req(sawAlienShot && pool.world.playerShotsEnded() > 0);
}

} // namespace

int main() {
  return test::run([] {
    saucerTimingAndThreshold();
    prizeReloadAndSpeedRules();
    extraLifeOnceAt1500();
    tenWavesThreeResetsPool();
    invasionEndsTheRound();
    poolHeapIdentical5000Ticks();
  });
}
