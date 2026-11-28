#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "waves: " #x)

namespace {

void clearWave(Harness &h) {
  for (const auto *alien : h.world.aliens())
    h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
}

} // namespace

int main() {
  return test::run([] {
    Config config = quietConfig();
    config.extraLifeScore = 0;
    Harness h(config);
    const auto turret = h.world.turret();

    clearWave(h);
    h.idle(1);
    req(h.world.status().state == RoundState::Playing);
    req(h.world.aliens().empty() && h.world.status().score == 990);
    h.idle(59); // Ticks 1..59. WaveStart is due at tick 60.
    req(h.tick == 60 && h.world.aliens().empty());
    req(h.world.tryFirePlayer(h.scene, h.tick));
    const auto shot = h.world.bulletEntities(BulletOwner::Player);
    h.idle(1);
    req(h.world.status().wave == 2 && h.world.aliens().size() == 55);
    req(h.world.status().lives == 3 && h.world.status().score == 990);
    req(h.scene.transform(h.world.alienAt(0, 0)->entity).position == glm::vec2(584.f, 284.f));
    req(h.world.turret() == turret && h.world.bulletEntities(BulletOwner::Player) == shot);

    const float firstRowY[] = {0, 188, 284, 348, 380, 380, 380, 412, 412, 412, 284, 348};
    for (int wave = 3; wave <= 11; ++wave) {
      clearWave(h);
      h.idle(62);
      req(h.world.status().wave == wave);
      req(h.scene.transform(h.world.alienAt(0, 0)->entity).position.y == firstRowY[wave]);
    }
    req(h.world.status().score == 9900 && h.world.status().lives == 3);

    // The stale start arrives while the new round is also between waves.
    Harness restarted(config);
    clearWave(restarted);
    restarted.idle(10);
    restarted.step(K(SC::SDL_SCANCODE_R));
    restarted.idle(9);
    req(restarted.world.status().round == 1 && restarted.world.status().wave == 1);
    req(restarted.world.aliens().size() == 55 && restarted.world.alienAllocator().size() == 55);
    clearWave(restarted); // Tick 20, so this round's start is due at 80.
    restarted.idle(41); // Includes the old round's WaveStart at tick 60.
    req(restarted.world.status().wave == 1 && restarted.world.aliens().empty());
    restarted.idle(20);
    req(restarted.world.status().wave == 2);
    req(restarted.world.aliens().size() == 55 && restarted.world.alienAllocator().size() == 55);

    Config invasion = config;
    invasion.rackOrigin.y = 620.f;
    Harness invaded(invasion);
    invaded.idle(991);
    req(invaded.world.status().state == RoundState::Lost && invaded.world.status().lives == 3);
  });
}
