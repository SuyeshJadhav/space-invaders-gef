#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <algorithm>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "alien fire: " #x)

int main() {
  return test::run([] {
    Config fast = arcadeFireConfig();
    fast.reloadRates = {0, 0, 0, 0, 0};
    Harness h(fast);
    h.idle(63);
    const auto first = h.world.alienShots();
    req(first.size() == 3);
    req(first[0].kind == ShotKind::Rolling && first[0].firedTick == 60 && first[0].column == 5);
    req(first[1].kind == ShotKind::Plunger && first[1].firedTick == 61 && first[1].column == 0);
    req(first[2].kind == ShotKind::Squiggly && first[2].firedTick == 62 && first[2].column == 10);
    req(h.scene.transform(first[0].entity).position.x == 932.f);

    for (const auto *alien : h.world.aliens())
      h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
    h.idle(60);
    req(h.tick == 123 && h.world.status().wave == 1 && h.world.status().aliveAliens == 0);
    for (const auto &shot : first)
      req(h.scene.hasEntity(shot.entity));
    h.idle(1); // Process WaveStart at tick 123, while all three old shots are still in bounds.
    req(h.world.status().wave == 2);
    for (const auto &shot : first)
      req(!h.scene.hasEntity(shot.entity));
    req(h.world.alienShots().empty() && h.world.alienBulletAllocator().size() == 0);
    h.idle(59); // Wave 2's fire hold ends at tick 183.
    req(h.world.alienShots().empty());
    h.idle(3);
    const auto nextWave = h.world.alienShots();
    req(nextWave.size() == 3 && nextWave[0].firedTick == 183);
    req(nextWave[1].kind == ShotKind::Plunger && nextWave[1].column == 6);
    req(nextWave[2].kind == ShotKind::Squiggly && nextWave[2].column == 0);
    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(63);
    const auto restarted = h.world.alienShots();
    req(restarted.size() == 3);
    req(restarted[0].firedTick == 247 && restarted[0].kind == ShotKind::Rolling &&
        restarted[0].column == 5);
    req(restarted[1].kind == ShotKind::Plunger && restarted[1].column == 0);
    req(restarted[2].kind == ShotKind::Squiggly && restarted[2].column == 10);

    Config alternate = arcadeFireConfig();
    alternate.shotTaskPeriodTicks = 5;
    alternate.rollingShotPhaseTick = 2;
    alternate.shotTableColumnOneIsLeftmost = false;
    alternate.reloadRates = {1, 1, 1, 1, 1};
    Harness scheduled(alternate);
    scheduled.idle(75);
    const auto scheduledShots = scheduled.world.alienShots();
    req(scheduledShots.size() == 3);
    req(scheduledShots[0].kind == ShotKind::Rolling && scheduledShots[0].firedTick == 62 &&
        scheduledShots[0].column == 5);
    req(scheduledShots[1].kind == ShotKind::Plunger && scheduledShots[1].firedTick == 68 &&
        scheduledShots[1].column == 10);
    req(scheduledShots[2].kind == ShotKind::Squiggly && scheduledShots[2].firedTick == 74 &&
        scheduledShots[2].column == 0);

    Harness one(arcadeFireConfig());
    for (int i = 0; i < 2000; ++i) {
      one.idle(1);
      req(one.world.alienBulletCount() <= 1);
    }

    Config reload = arcadeFireConfig();
    reload.reloadRates = {16, 16, 16, 16, 16};
    reload.lives = 1000;
    Harness q(reload);
    std::size_t most = 0;
    for (int i = 0; i < 3000; ++i) {
      q.idle(1);
      const auto live = q.world.alienShots();
      for (const auto &shot : live) {
        if (shot.firedTick != q.tick - 1)
          continue;
        for (const auto &other : live) {
          if (other.entity != shot.entity) {
            req(other.kind != shot.kind);
            req((shot.firedTick - other.firedTick) / 3 >= 16);
          }
        }
      }
      most = std::max(most, live.size());
    }
    req(most >= 2);

    Harness scoreBand(arcadeFireConfig());
    // Six top-row kills and one middle-row kill land on the inclusive 200-point boundary.
    for (int column = 0; column < 6; ++column)
      scoreBand.world.events().raise(
          AlienKilled{{}, scoreBand.world.alienAt(0, column)->entity}, scoreBand.tick);
    scoreBand.world.events().raise(
        AlienKilled{{}, scoreBand.world.alienAt(1, 0)->entity}, scoreBand.tick);
    scoreBand.idle(111);
    req(scoreBand.world.status().score == 200);
    const auto atLimit = scoreBand.world.alienShots();
    req(atLimit.size() == 1 && atLimit[0].kind == ShotKind::Rolling && atLimit[0].firedTick == 60);

    scoreBand.world.events().raise(
        AlienKilled{{}, scoreBand.world.alienAt(4, 1)->entity}, scoreBand.tick);
    scoreBand.idle(2);
    req(scoreBand.world.status().score == 210);
    const auto aboveLimit = scoreBand.world.alienShots();
    req(aboveLimit.size() == 2 && aboveLimit[0].entity == atLimit[0].entity);
    req(aboveLimit[1].kind == ShotKind::Plunger && aboveLimit[1].firedTick == 112 &&
        aboveLimit[1].column == 0);

    Harness heldColumns(fast);
    for (const auto *alien : heldColumns.world.aliens())
      if (alien->column == 0 || alien->column == 10)
        heldColumns.world.events().raise(AlienKilled{{}, alien->entity}, heldColumns.tick);
    heldColumns.idle(70);
    const auto heldShots = heldColumns.world.alienShots();
    req(heldShots.size() == 1 && heldShots[0].kind == ShotKind::Rolling);

    for (const auto *alien : heldColumns.world.aliens())
      heldColumns.world.events().raise(AlienKilled{{}, alien->entity}, heldColumns.tick);
    heldColumns.idle(123); // Wave 2 starts at tick 130. Its fire hold ends at 190.
    const auto retried = heldColumns.world.alienShots();
    req(retried.size() == 3);
    req(retried[0].kind == ShotKind::Rolling && retried[0].firedTick == 190);
    req(retried[1].kind == ShotKind::Plunger && retried[1].firedTick == 191 &&
        retried[1].column == 0);
    req(retried[2].kind == ShotKind::Squiggly && retried[2].firedTick == 192 &&
        retried[2].column == 10);

    Config advanceOnMiss = fast;
    advanceOnMiss.advanceShotColumnOnMiss = true;
    Harness skippedColumns(advanceOnMiss);
    for (const auto *alien : skippedColumns.world.aliens())
      if (alien->column == 0 || alien->column == 10)
        skippedColumns.world.events().raise(AlienKilled{{}, alien->entity}, skippedColumns.tick);
    skippedColumns.idle(70);
    const auto skippedShots = skippedColumns.world.alienShots();
    req(skippedShots.size() == 3);
    req(skippedShots[1].kind == ShotKind::Plunger && skippedShots[1].firedTick == 64 &&
        skippedShots[1].column == 6);
    req(skippedShots[2].kind == ShotKind::Squiggly && skippedShots[2].firedTick == 68 &&
        skippedShots[2].column == 5);

    Harness last(advanceOnMiss);
    const auto keep = last.world.alienAt(4, 0)->entity;
    for (const auto *alien : last.world.aliens())
      if (alien->entity != keep)
        last.world.events().raise(AlienKilled{{}, alien->entity}, last.tick);
    bool sawSquiggly = false;
    for (int i = 0; i < 600; ++i) {
      last.idle(1);
      for (const auto &shot : last.world.alienShots()) {
        req(shot.kind != ShotKind::Plunger);
        sawSquiggly |= shot.kind == ShotKind::Squiggly && shot.column == 0;
      }
    }
    req(sawSquiggly);

    Harness bomb(fast);
    bomb.idle(63);
    bomb.hold({SC::SDL_SCANCODE_LEFT, SC::SDL_SCANCODE_RIGHT}, 2);
    req(bomb.world.status().bombsLeft == 2 && bomb.world.alienBulletCount() == 0);
    bomb.idle(58); // Process up to tick 122, the last tick of the hold.
    req(bomb.world.alienBulletCount() == 0);

    Config shortRespawn = fast;
    shortRespawn.respawnDelayTicks = 1;
    Harness respawn(shortRespawn);
    respawn.idle(10);
    respawn.world.events().raise(PlayerHit{{}, 0}, respawn.tick);
    respawn.idle(61);
    req(respawn.world.turretAlive() && respawn.world.alienShots().empty());
    respawn.idle(1);
    const auto afterRespawn = respawn.world.alienShots();
    req(afterRespawn.size() == 1 && afterRespawn[0].firedTick == 71);
    req(afterRespawn[0].kind == ShotKind::Squiggly && afterRespawn[0].column == 10);
  });
}
