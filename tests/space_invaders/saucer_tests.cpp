#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "saucer: " #x)

int main() {
  return test::run([] {
    Harness standard(quietConfig());
    while (standard.tick <= 2524) {
      standard.idle(1);
      req(!standard.world.saucerActive());
    }
    standard.idle(1);
    req(standard.world.saucerActive() && standard.world.saucerDirection() == -1);
    const auto ship = standard.world.saucer();
    req(standard.scene.transform(ship).position == glm::vec2(1344.f, 92.f));
    req(standard.scene.getCollider(ship) && standard.scene.getCollider(ship)->size == glm::vec2(64.f, 28.f));
    const auto *shape = standard.scene.getShape(ship);
    req(shape && shape->size == glm::vec2(64.f, 28.f) && !shape->texture);
    req(shape->color.r == 230 && shape->color.g == 40 && shape->color.b == 40 && shape->color.a == 255);
    standard.idle(1);
    req(standard.scene.transform(ship).position.x == 1336.f);
    standard.idle(103);
    req(standard.world.saucer() == ship && standard.scene.transform(ship).position.x == 512.f);
    standard.idle(1);
    req(!standard.world.saucerActive() && !standard.scene.hasEntity(ship));
    req(standard.world.saucerDirection() == 0);
    standard.idle(1535);
    req(!standard.world.saucerActive());
    standard.idle(1);
    req(standard.world.saucerActive() && standard.world.saucerDirection() == -1);

    auto stationary = quietConfig();
    stationary.rackStepX = 0.f;
    Harness noDrop(stationary);
    noDrop.idle(5000);
    req(noDrop.world.rackReference().y == 188.f && !noDrop.world.saucerActive());

    const auto launchWith = [](int keepCount) {
      Harness h(fastSaucerConfig());
      int kept = 0;
      for (const auto *alien : h.world.aliens())
        if (kept++ >= keepCount)
          h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
      h.idle(65);
      req(h.world.status().aliveAliens == keepCount && h.world.rackReference().y > 188.f);
      return h.world.saucerActive();
    };
    req(!launchWith(7) && launchWith(8));

    Harness odd(fastSaucerConfig(), AllocationMode::Heap);
    odd.step(K(SC::SDL_SCANCODE_SPACE));
    odd.idle(63);
    req(odd.world.playerShotsEnded() == 1 && !odd.world.saucerActive());
    odd.idle(1);
    req(odd.world.saucerActive() && odd.world.saucerDirection() == 1);
    const auto oldShip = odd.world.saucer();
    req(odd.scene.transform(oldShip).position == glm::vec2(512.f, 92.f));
    odd.idle(1);
    req(odd.scene.transform(oldShip).position.x == 520.f);
    for (const auto *alien : odd.world.aliens())
      odd.world.events().raise(AlienKilled{{}, alien->entity}, odd.tick);
    odd.idle(60);
    req(odd.world.status().wave == 1 && odd.world.saucer() == oldShip);
    odd.idle(1);
    req(odd.world.status().wave == 2 && !odd.scene.hasEntity(oldShip));
    odd.idle(8);
    req(!odd.world.saucerActive());
    odd.idle(1);
    req(odd.world.saucerActive() && odd.world.saucerDirection() == 1);
    const auto waveTwoShip = odd.world.saucer();
    odd.world.reset(odd.scene, odd.tick);
    req(!odd.world.saucerActive() && !odd.scene.hasEntity(waveTwoShip));
    odd.idle(64);
    req(!odd.world.saucerActive());
    odd.idle(1);
    req(odd.world.saucerActive() && odd.world.saucerDirection() == -1);

    auto disabled = fastSaucerConfig();
    disabled.saucerEnabled = false;
    Harness off(disabled);
    off.idle(100);
    req(off.world.rackReference().y == 220.f && !off.world.saucerActive());
  });
}
