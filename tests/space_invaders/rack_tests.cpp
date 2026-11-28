#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "rack: " #x)

int main() {
  return test::run([] {
    Harness h(quietConfig());
    auto x00 = [&] { return h.scene.transform(h.world.alienAt(0, 0)->entity).position; };
    h.idle(55); // ticks 0..54
    req(x00().x == 584.f);
    h.idle(1); // stepped at tick 55
    req(x00().x == 592.f);
    h.idle(55); // tick 110
    req(x00().x == 600.f);
    // The right edge starts at 1272; 17 moves reach 1408, so the first drop is the 18th
    // step, at tick 55*18 = 990.
    while (h.tick <= 990)
      h.idle(1);
    req(x00().x == 720.f && x00().y == 220.f);
    req(h.world.rackDirection() == -1);
    // the whole rack moves together: the last column kept its offset
    req(h.scene.transform(h.world.alienAt(4, 10)->entity).position.x == 720.f + 640.f);
    req(h.scene.transform(h.world.alienAt(4, 10)->entity).position.y == 444.f + 32.f);
    while (h.tick <= 1045)
      h.idle(1);
    req(x00().x == 712.f);

    // invasion: the bottom row's bottom edge is 908; one drop reaches the turret row, 940
    Config c = quietConfig();
    c.rackOrigin.y = 620.f;
    Harness v(c);
    while (v.tick <= 989)
      v.idle(1);
    req(v.world.status().state == RoundState::Playing);
    v.idle(1);
    req(v.world.status().state == RoundState::Lost);
    v.idle(200);
    req(v.scene.transform(v.world.alienAt(0, 0)->entity).position.x == 720.f); // frozen
  });
}
