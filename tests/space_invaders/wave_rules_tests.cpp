#include "test_support.hpp"

#include <space_invaders/arcade_rules.hpp>

using namespace invaders;

#define req(x) test::require((x), "wave rules: " #x)

int main() {
  return test::run([] {
    Config c;
    const float drops[] = {0, 96, 160, 192, 192, 192, 224, 224, 224, 96, 160};
    for (int wave = 1; wave <= 11; ++wave)
      req(waveStartDrop(wave, c) == drops[wave - 1]);
    req(waveStartDrop(17, c) == 224.f && waveStartDrop(18, c) == 96.f);

    const int prizes[] = {100, 50, 50, 100, 150, 100, 100, 50, 300, 100, 100, 100, 50, 150, 100};
    int topPrizes = 0;
    for (int n = 0; n < 45; ++n) {
      const int prize = saucerPrize(n, c);
      req(prize == prizes[n % 15]);
      topPrizes += prize == 300;
    }
    req(topPrizes == 3);
    Config c16 = c;
    c16.saucerPrizeCycle = 16;
    req(saucerPrize(15, c16) == 50 && saucerPrize(16, c16) == 100);
    req(saucerDirectionFor(1, c) == 1 && saucerDirectionFor(0, c) == -1);
    req(saucerDirectionFor(8, c) == -1);
    req(!saucerTimerRuns(188.f, c) && saucerTimerRuns(220.f, c));

    req(!extraLifeDue(1499, false, c) && extraLifeDue(1500, false, c));
    req(!extraLifeDue(9000, true, c));
    Config off = c;
    off.extraLifeScore = 0;
    req(!extraLifeDue(5000, false, off));
    req(rackStepXFor(1, c) == 12.f && rackStepXFor(2, c) == 8.f);
  });
}
