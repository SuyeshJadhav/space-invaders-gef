#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "rack speed: " #x)

int main() {
  return test::run([] {
    Harness h(quietConfig());
    req(h.world.rackReference() == glm::vec2(584.f, 188.f));
    const auto keep = h.world.alienAt(2, 5)->entity;
    for (const auto *alien : h.world.aliens())
      if (alien->entity != keep)
        h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);

    h.idle(55);
    req(h.scene.transform(keep).position.x == 904.f);
    h.idle(1); // The original rack schedule is due at tick 55.
    req(h.scene.transform(keep).position.x == 916.f);
    h.idle(1); // The last alien steps every tick.
    req(h.scene.transform(keep).position.x == 928.f);
    req(h.world.rackReference().x == 608.f);

    Harness full(quietConfig());
    full.idle(991);
    req(full.world.rackReference() == glm::vec2(720.f, 220.f));
  });
}
