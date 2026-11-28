#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "combat: " #x)

namespace {
// Lets the live player bullet fly until it hits something or leaves the field.
void untilShotGone(Harness &h) {
  for (int i = 0; i < 90 && h.world.playerBulletCount() > 0; ++i)
    h.idle(1);
  req(h.world.playerBulletCount() == 0);
}
} // namespace

int main() {
  return test::run([] {
    {
      // collision -> kill -> score, with the real moving rack
      Harness h(quietConfig());
      h.hold({SC::SDL_SCANCODE_LEFT}, 8); // turret x 902: bullet x 926..930 is inside column 5
      h.step(K(SC::SDL_SCANCODE_SPACE));
      untilShotGone(h);
      req(h.world.alienAt(4, 5) == nullptr);
      req(h.world.status().score == 10);
      req(h.world.status().aliveAliens == 54);
      req(h.world.playerBulletCount() == 0);
      req(h.world.alienAllocator().size() == 54);
      req(h.world.playerBulletAllocator().size() == 0);
      req(h.scene.colliders().size() == 55); // 54 aliens + turret: bullet and alien entities gone
    }
    {
      // The rack is frozen here (rackStepX 0) so each shot meets the next alien up column 5.
      // With the default rack the column drifts out from under the bullet after a few steps.
      Config frozen = quietConfig();
      frozen.rackStepX = 0.f;
      Harness h(frozen);
      h.hold({SC::SDL_SCANCODE_LEFT}, 8);
      const int expected[] = {10, 20, 40, 60, 90}; // rows 4,3,2,1,0 = 10,10,20,20,30
      for (int row = 4; row >= 0; --row) {
        h.step(K(SC::SDL_SCANCODE_SPACE));
        untilShotGone(h);
        req(h.world.alienAt(row, 5) == nullptr);
        req(h.world.status().score == expected[4 - row]);
      }
      req(h.world.status().aliveAliens == 50);
    }
    // double_collision_single_kill
    {
      Harness d(quietConfig());
      d.step(K(SC::SDL_SCANCODE_SPACE));
      auto bullet = d.world.bulletEntities(BulletOwner::Player)[0];
      auto a1 = d.world.alienAt(4, 0)->entity, a2 = d.world.alienAt(4, 1)->entity;
      d.world.events().raise(engine::events::collisionEvent{{}, bullet, a1}, d.tick);
      d.world.events().raise(engine::events::collisionEvent{{}, a2, bullet}, d.tick);
      d.world.events().raise(AlienKilled{{}, a1, KillCause::SmartBomb}, d.tick); // same alien again
      d.idle(1);
      req(d.world.status().aliveAliens == 54);
      req(d.world.status().score == 10);
      req(d.world.alienAt(4, 0) == nullptr && d.world.alienAt(4, 1) != nullptr);
      req(d.world.playerBulletCount() == 0);
    }
    // wave clear
    {
      Harness w(quietConfig());
      for (auto *a : w.world.aliens())
        w.world.events().raise(AlienKilled{{}, a->entity}, w.tick);
      w.idle(1);
      req(w.world.status().state == RoundState::Playing);
      req(w.world.status().score == 990);
      req(w.world.status().aliveAliens == 0);
      req(w.world.alienAllocator().size() == 0);
      req(w.world.tryFirePlayer(w.scene, w.tick));
      w.idle(61);
      req(w.world.status().aliveAliens == 55 && w.world.status().wave == 2);
    }
    // an alien touching the turret ends the round
    {
      Harness t(quietConfig());
      t.scene.transform(t.world.alienAt(4, 5)->entity).position =
          t.scene.transform(t.world.turret()).position;
      t.idle(1);
      req(t.world.status().state == RoundState::Lost);
    }
  });
}
