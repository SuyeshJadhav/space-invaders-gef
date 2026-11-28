#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "chord: " #x)

int main() {
  return test::run([] {
    constexpr auto L = SC::SDL_SCANCODE_LEFT;
    constexpr auto R = SC::SDL_SCANCODE_RIGHT;
    {
      // chord_window_cooldown_charges, part 1: Right goes down 4 ticks after Left (inside window 4)
      Harness h(quietConfig());
      h.idle(10);
      h.hold({L}, 4);      // ticks 10..13: the first key's solo action, a 16 px move left
      h.hold({L, R}, 6);   // Right goes down at tick 14 (14 - 10 = 4, inside the window)
      req(h.world.status().bombsLeft == 2);
      req(h.world.status().aliveAliens == 52);
      req(h.world.status().score == 30);
      // The turret is at x=918 when the chord fires (934 - 4*4), so its centre is 944
      // (the plan said 942 in one place; 944 is the real value). Column centres are
      // 608 + 64c while the rack has not stepped (before tick 55): c5 928 is 16 away,
      // c6 992 is 48, c4 864 is 80, c7 1056 is 112 -> columns {5, 6, 4}.
      for (int c = 0; c < 11; ++c) {
        const bool bombed = c >= 4 && c <= 6;
        req((h.world.alienAt(4, c) == nullptr) == bombed);
        req(h.world.alienAt(3, c) != nullptr); // only the lowest alien of a column dies
      }
      req(h.scene.transform(h.world.turret()).position.x == 918.f); // moved 16 px, none while both held
      h.idle(1);
      req(h.scene.transform(h.world.turret()).position.x == 918.f);
    }
    {
      // window 5 rejects
      Harness w(quietConfig());
      w.idle(10);
      w.hold({L}, 5);      // ticks 10..14
      w.hold({L, R}, 3);   // Right goes down at tick 15 (15 - 10 = 5, outside the window)
      req(w.world.status().bombsLeft == 3);
      req(w.world.status().aliveAliens == 55);
      // Re-pressing Right while Left has been held a long time does not chord either.
      w.hold({L}, 2);
      w.hold({L, R}, 2);
      req(w.world.status().bombsLeft == 3);
      req(w.world.status().aliveAliens == 55);
    }
    {
      // same-tick press works; cooldown 300; 3 charges
      Harness c(quietConfig());
      auto chord = [&] {
        c.hold({L, R}, 2);
        c.idle(1);
      };
      chord();
      req(c.world.status().bombsLeft == 2);
      req(c.world.status().aliveAliens == 52);
      c.idle(100);
      chord();
      req(c.world.status().bombsLeft == 2); // cooldown is 300
      req(c.world.status().aliveAliens == 52);
      c.idle(300);
      chord();
      req(c.world.status().bombsLeft == 1);
      c.idle(301);
      chord();
      req(c.world.status().bombsLeft == 0);
      req(c.world.status().aliveAliens == 46);
      c.idle(301);
      const int alive = c.world.status().aliveAliens;
      chord();
      req(c.world.status().aliveAliens == alive); // no charges left
      req(c.world.status().bombsLeft == 0);
    }
    {
      // the bomb also clears enemy shots
      Config g = quietConfig();
      g.alienFireEnabled = true;
      g.lives = 1000;
      Harness b(g, AllocationMode::Pool, 7);
      while (b.tick < 400 && b.world.alienBulletCount() == 0)
        b.idle(1);
      req(b.world.alienBulletCount() > 0);
      b.hold({L, R}, 2);
      req(b.world.status().bombsLeft == 2);
      req(b.world.alienBulletCount() == 0);
      req(b.world.alienBulletAllocator().size() == 0);
    }
  });
}
