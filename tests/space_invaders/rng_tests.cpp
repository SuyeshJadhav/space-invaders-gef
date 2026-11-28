#include "test_support.hpp"

#include <space_invaders/rng.hpp>
#include <space_invaders/rules.hpp>

using namespace invaders;

#define req(x) test::require((x), "rng: " #x)

int main() {
  return test::run([] {
    Rng a(7), b(7);
    for (int i = 0; i < 100; ++i) {
      int x = a.nextInt(0, 10);
      req(x == b.nextInt(0, 10));
      req(x >= 0 && x <= 10);
    }
    Rng r(1);
    req(pickShooterColumn({3}, r) == 3);
    for (int i = 0; i < 50; ++i) {
      int c = pickShooterColumn({1, 4, 9}, r);
      req(c == 1 || c == 4 || c == 9);
    }
    // Different seeds must not give one fixed sequence.
    Rng p(1), q(2);
    bool differs = false;
    for (int i = 0; i < 20; ++i)
      differs = differs || p.nextInt(0, 1000) != q.nextInt(0, 1000);
    req(differs);
  });
}
