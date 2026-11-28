#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <algorithm>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "lives: " #x)

int main() {
  return test::run([] {
    Config f = quietConfig();
    f.alienFireEnabled = true;
    {
      // the first shot is not before the first gap (60 ticks with 55 alive); at most 3 live
      Harness h(f, AllocationMode::Pool, 1234);
      std::int64_t firstShot = -1;
      for (int i = 0; i < 600; ++i) {
        h.idle(1);
        req(h.world.alienBulletCount() <= 3);
        if (firstShot < 0 && h.world.alienBulletCount() > 0)
          firstShot = h.tick - 1;
      }
      req(firstShot == 60);
    }
    // alien_bullets_capped: a fast gun in both modes still never exceeds 3 live bullets,
    // and the 3 are really reached. (Heap mode has no pool limit; only the count holds.)
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Config g = f;
      g.alienFireGapMax = g.alienFireGapMin = 5;
      g.lives = 1000;
      Harness h(g, mode, 99);
      std::size_t most = 0;
      for (int i = 0; i < 500; ++i) {
        h.idle(1);
        most = std::max(most, h.world.alienBulletCount());
        req(h.world.alienBulletCount() <= 3);
        req(h.world.alienBulletAllocator().size() == h.world.alienBulletCount());
      }
      req(most == 3);
    }
    {
      // determinism: same seed and inputs, pool vs heap, match after 1200 ticks
      Harness p(f, AllocationMode::Pool, 1234), q(f, AllocationMode::Heap, 1234);
      for (int i = 0; i < 1200; ++i) {
        p.idle(1);
        q.idle(1);
      }
      req(p.world.status().lives == q.world.status().lives &&
          p.world.status().score == q.world.status().score &&
          p.world.alienBulletCount() == q.world.alienBulletCount());
      req(p.world.bulletEntities(BulletOwner::Alien) == q.world.bulletEntities(BulletOwner::Alien));
    }
    {
      // a real hit occurs: the turret stays at 934..986 under the rack
      Harness r(f, AllocationMode::Pool, 1234);
      while (r.tick < 3000 && r.world.status().lives == 3)
        r.idle(1);
      req(r.world.status().lives == 2);
      req(!r.world.turretAlive());
      req(r.world.alienBulletCount() == 0); // a hit clears the enemy shots
    }
    // two_hits_same_tick_cost_one_life, respawn timing
    Harness s(quietConfig());
    s.world.events().raise(PlayerHit{{}, 0}, s.tick);
    s.world.events().raise(PlayerHit{{}, 0}, s.tick);
    s.idle(1);
    req(s.world.status().lives == 2);
    req(!s.world.turretAlive());
    req(!s.world.tryFirePlayer(s.scene, s.tick));
    s.idle(118);
    req(!s.world.turretAlive());
    s.idle(2);
    req(s.world.turretAlive());
    req(s.scene.transform(s.world.turret()).position == glm::vec2(934.f, 940.f));
    // three hits mean Lost and no respawn
    for (int i = 0; i < 2; ++i) {
      s.world.events().raise(PlayerHit{{}, 0}, s.tick);
      s.idle(125);
    }
    req(s.world.status().lives == 0 && s.world.status().state == RoundState::Lost &&
        !s.world.turretAlive());
    // stale_respawn_ignored_after_restart: a respawn queued in round 0 (due at tick 120) must not
    // revive the turret that was hit again in round 1 (own respawn due about 120 ticks later).
    // Without the round check on PlayerRespawn the stale event brings the turret back at tick 120.
    Harness t(quietConfig());
    t.world.events().raise(PlayerHit{{}, 0}, t.tick);
    t.idle(10);
    t.step(K(SC::SDL_SCANCODE_R));
    t.idle(1); // the restart is handled on the next tick
    req(t.world.status().round == 1 && t.world.status().lives == 3 && t.world.turretAlive());
    t.idle(40);
    t.world.events().raise(PlayerHit{{}, 1}, t.tick);
    t.idle(1);
    req(t.world.status().lives == 2 && !t.world.turretAlive());
    t.idle(80); // past the stale respawn's due tick (120); the round-1 respawn is not due yet
    req(t.tick > 125 && t.tick < 160);
    req(!t.world.turretAlive());
    req(t.scene.colliders().size() == 55); // no turret collider yet: 55 aliens only
    t.idle(60); // past the round-1 respawn's own due tick
    req(t.world.turretAlive());
    req(t.world.status().lives == 2 && t.world.status().round == 1 && t.world.status().score == 0);
    req(t.world.status().state == RoundState::Playing);
    req(t.scene.colliders().size() == 56); // exactly one turret
  });
}
