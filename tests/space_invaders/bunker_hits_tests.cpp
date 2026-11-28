#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "bunker hits: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness player(quietConfig(), mode);
      player.hold({SC::SDL_SCANCODE_LEFT}, 73);
      req(player.scene.transform(player.world.turret()).position.x == 642.f);
      player.step(K(SC::SDL_SCANCODE_SPACE));
      player.idle(10);
      req(!player.world.bunkerCellAlive({0, 7, 2}));
      req(!player.world.bunkerCellAlive({0, 6, 3}) && player.world.bunkerCellAlive({0, 5, 2}));
      req(player.world.playerBulletCount() == 0 && player.world.status().score == 0);
      req(player.world.bunkerCellCount(0) == 69);
      req(player.world.playerShotsEnded() == 1);

      player.step(K(SC::SDL_SCANCODE_SPACE));
      player.idle(10);
      req(player.world.bunkerCellCount(0) == 63 && !player.world.bunkerCellAlive({0, 5, 2}));
      for (const auto *alien : player.world.aliens())
        player.world.events().raise(AlienKilled{{}, alien->entity}, player.tick);
      player.idle(60);
      req(player.world.bunkerCellCount(0) == 63 && player.world.status().wave == 1);
      player.idle(1);
      req(player.world.status().wave == 2 && player.world.bunkerCellCount() == 296);
      req(player.world.bunkerCellAlive({0, 7, 2}) && player.world.bunkerCellAlive({0, 5, 2}));
      req(player.world.playerShotsEnded() == 2);
      player.world.reset(player.scene, player.tick);
      req(player.world.playerShotsEnded() == 0);

      Config fire = quietConfig();
      fire.alienFireEnabled = true;
      fire.rackStepX = 0.f;
      fire.reloadRates = {0, 0, 0, 0, 0};
      fire.alienFireStartDelayTicks = 120;
      Harness enemy(fire, mode);
      enemy.hold({SC::SDL_SCANCODE_LEFT}, 110);
      enemy.idle(13);
      const auto shots = enemy.world.alienShots();
      req(shots.size() == 2 && shots[1].kind == ShotKind::Squiggly && shots[1].column == 10);
      enemy.idle(77);
      req(!enemy.scene.hasEntity(shots[1].entity));
      req(!enemy.world.bunkerCellAlive({3, 0, 7}) && enemy.world.bunkerCellAlive({3, 2, 7}));
      req(enemy.world.bunkerCellCount(3) == 68 && enemy.world.bunkerCellCount(2) == 74);
      req(enemy.world.playerShotsEnded() == 0);

      Config lowRack = quietConfig();
      lowRack.rackOrigin.y = 560.f;
      Harness rack(lowRack, mode);
      rack.idle(56);
      req(rack.world.rackReference() == glm::vec2(592.f, 560.f));
      req(rack.world.bunkerCellCount() < 296);
      bool overlapped = false;
      for (const auto *alien : rack.world.aliens()) {
        const auto pos = rack.scene.transform(alien->entity).position;
        for (const auto &cell : cellsOverlapping(pos, lowRack.alienSize, +1, lowRack)) {
          overlapped = true;
          req(!rack.world.bunkerCellAlive(cell));
        }
      }
      req(overlapped && rack.world.bunkerCellAlive({0, 7, 2}));

      lowRack.rackErasesBunkers = false;
      Harness protectedCells(lowRack, mode);
      protectedCells.idle(56);
      req(protectedCells.world.rackReference() == rack.world.rackReference());
      req(protectedCells.world.bunkerCellCount() == 296);
    }
  });
}
