#include "test_support.hpp"

#include <space_invaders/rules.hpp>

using namespace invaders;

#define req(x) test::require((x), "rules: " #x)

int main() {
  return test::run([] {
    req(pointsForRow(0) == 30);
    req(pointsForRow(1) == 20);
    req(pointsForRow(2) == 20);
    req(pointsForRow(3) == 10);
    req(pointsForRow(4) == 10);
    int total = 0;
    for (int r = 0; r < 5; ++r)
      total += 11 * pointsForRow(r);
    req(total == 990);
    req(rackStepInterval(55) == 55);
    req(rackStepInterval(1) == 1);
    req(rackStepInterval(0) == 1);
    Config c;
    req(alienFireGap(55, c) == 60);
    req(alienFireGap(1, c) == 20);
    req(alienFireGap(28, c) == 40);
    req(test::near(alienBulletSpeedFor(9, c), 320.f));
    req(test::near(alienBulletSpeedFor(8, c), 400.f));
    auto m = planRackStep(584.f, 1272.f, +1, c);
    req(m.dx == 8.f && m.dy == 0.f && m.direction == 1);
    m = planRackStep(1000.f, 1400.f, +1, c);
    req(m.dx == 8.f); // 1408 is inclusive
    m = planRackStep(1000.f, 1401.f, +1, c);
    req(m.dx == 0.f && m.dy == 32.f && m.direction == -1);
    m = planRackStep(520.f, 900.f, -1, c);
    req(m.dx == -8.f && m.direction == -1);
    m = planRackStep(519.f, 900.f, -1, c);
    req(m.dx == 0.f && m.dy == 32.f && m.direction == 1);
  });
}
