#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "score: " #x)

int main() {
  return test::run([] {
    Config config = quietConfig();
    config.extraLifeScore = 50;
    Harness h(config);
    const auto killRow4 = [&](int column) {
      h.world.events().raise(AlienKilled{{}, h.world.alienAt(4, column)->entity}, h.tick);
      h.idle(1);
    };

    for (int column = 0; column < 4; ++column)
      killRow4(column);
    req(h.world.status().score == 40 && h.world.status().lives == 3);
    killRow4(4);
    req(h.world.status().score == 50 && h.world.status().lives == 4);
    req(h.world.status().extraLifeAwarded);
    for (int column = 5; column < 11; ++column)
      killRow4(column);
    req(h.world.status().lives == 4);
    req(h.world.status().score == 110 && h.world.status().hiScore == 110);

    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(1);
    req(h.world.status().score == 0 && h.world.status().hiScore == 110);
    req(h.world.status().lives == 3 && !h.world.status().extraLifeAwarded);
    for (int column = 0; column < 5; ++column)
      killRow4(column);
    req(h.world.status().score == 50 && h.world.status().hiScore == 110);
    req(h.world.status().lives == 4 && h.world.status().extraLifeAwarded);

    Config bomb = quietConfig();
    bomb.extraLifeScore = 25;
    Harness d(bomb);
    d.hold({SC::SDL_SCANCODE_LEFT, SC::SDL_SCANCODE_RIGHT}, 2);
    req(d.world.status().score == 30 && d.world.status().lives == 4);
    req(d.world.status().hiScore == 30 && d.world.status().extraLifeAwarded);
  });
}
