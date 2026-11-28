#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <vector>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "world start: " #x)

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Heap, AllocationMode::Pool}) {
      Harness h(arcadeFireConfig(), mode);
      h.world.events().raise(AlienKilled{{}, h.world.alienAt(0, 0)->entity}, h.tick);
      h.idle(61);
      req(h.world.status().score == 30 && h.world.status().hiScore == 30);
      req(h.world.tryFirePlayer(h.scene, h.tick));
      req(h.world.alienBulletCount() == 1);
      const auto oldPlayerShot = h.world.bulletEntities(BulletOwner::Player).front();
      const auto oldAlienShot = h.world.bulletEntities(BulletOwner::Alien).front();
      const auto oldTurret = h.world.turret();
      std::vector<engine::EntityId> oldAliens;
      for (const auto *alien : h.world.aliens())
        oldAliens.push_back(alien->entity);

      h.step(K(SC::SDL_SCANCODE_R));
      h.world.events().raise(PlayerHit{{}, 0}, h.tick);
      h.world.start(h.scene, h.tick);

      req(h.world.status().aliveAliens == 55 && h.world.alienAllocator().size() == 55);
      req(h.scene.colliders().size() == 56);
      req(h.world.status().wave == 1 && h.world.status().round == 1);
      req(h.world.status().score == 0 && h.world.status().hiScore == 30);
      req(h.world.status().lives == 3 && h.world.status().bombsLeft == 3);
      req(!h.scene.hasEntity(oldTurret));
      req(!h.scene.hasEntity(oldPlayerShot) && !h.scene.hasEntity(oldAlienShot));
      req(h.world.playerBulletAllocator().size() == 0 &&
          h.world.alienBulletAllocator().size() == 0);
      for (const auto id : oldAliens)
        req(!h.scene.hasEntity(id));
      const auto newTurret = h.world.turret();
      req(h.scene.transform(newTurret).position == glm::vec2(934.f, 940.f));
      h.idle(1);
      req(h.world.turret() == newTurret && h.world.turretAlive());
      req(h.world.status().round == 1 && h.world.status().lives == 3);
    }
  });
}
