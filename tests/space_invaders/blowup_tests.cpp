#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "blowup: " #x)

int main() {
  return test::run([] {
    Harness h(quietConfig());
    const auto turret = h.world.turret();
    h.world.events().raise(PlayerHit{{}, 0}, h.tick);
    h.idle(1);
    req(h.world.frozen() && h.scene.getShape(turret) && !h.scene.getCollider(turret));
    req(h.scene.getShape(turret)->color.r == 255 && h.scene.getShape(turret)->color.g == 80);
    req(!h.scene.getShape(turret)->texture && !h.scene.getShape(turret)->flipX);
    h.idle(7);
    req(!h.scene.getShape(turret)->flipX);
    h.idle(1);
    req(h.scene.getShape(turret)->flipX && h.scene.getShape(turret)->color.g == 160);
    h.idle(51);
    req(h.scene.getShape(turret) && h.world.frozen());
    h.idle(1);
    req(!h.scene.getShape(turret) && h.world.frozen());
    h.idle(114);
    req(h.world.turretAlive() && !h.world.frozen() && h.scene.getCollider(turret));
    req(h.world.rackReference() == glm::vec2(584.f, 188.f));
    h.idle(1);
    req(h.world.rackReference() == glm::vec2(592.f, 188.f));

    Harness fire(arcadeFireConfig());
    fire.world.events().raise(PlayerHit{{}, 0}, fire.tick);
    while (fire.tick < 180) {
      fire.idle(1);
      req(fire.world.alienShots().empty());
    }
    fire.idle(1);
    const auto shots = fire.world.alienShots();
    req(shots.size() == 1 && shots[0].kind == ShotKind::Rolling && shots[0].firedTick == 180);

    auto saucerConfig = fastSaucerConfig();
    saucerConfig.saucerTimerPausesInFlight = false;
    Harness flight(saucerConfig);
    flight.idle(65);
    req(flight.world.saucerActive());
    const auto ship = flight.world.saucer();
    req(flight.scene.transform(ship).position.x == 1344.f);
    flight.world.events().raise(PlayerHit{{}, 0}, flight.tick);
    flight.idle(120);
    req(flight.world.saucer() == ship && flight.scene.transform(ship).position.x == 1344.f);
    req(flight.world.saucerTicksRemaining() == 10 && flight.world.frozen());
    flight.idle(1);
    req(flight.scene.transform(ship).position.x == 1336.f && !flight.world.frozen());
    req(flight.world.saucerTicksRemaining() == 9);

    auto lastLife = quietConfig();
    lastLife.lives = 1;
    Harness lost(lastLife);
    lost.world.events().raise(PlayerHit{{}, 0}, lost.tick);
    lost.idle(60);
    req(lost.world.status().state == RoundState::Lost && lost.scene.getShape(lost.world.turret()));
    lost.idle(1);
    req(!lost.scene.getShape(lost.world.turret()));
  });
}
