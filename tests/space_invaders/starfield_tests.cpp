#include "test_support.hpp"

#include <space_invaders/starfield.hpp>

using namespace invaders;

#define req(x) test::require((x), "starfield: " #x)

int main() {
  return test::run([] {
    const glm::vec2 origin{512.f, 28.f}, size{896.f, 1024.f};
    const auto stars = makeStarfield(7, 60, origin, size);
    req(stars.size() == 60);
    // Bounds hold for many skies: one seed could miss the thin band at the field's edge.
    for (std::uint32_t seed = 0; seed < 300; ++seed) {
      for (const Star &star : makeStarfield(seed, 60, origin, size)) {
        req(star.position.x >= origin.x && star.position.x + star.size <= origin.x + size.x);
        req(star.position.y >= origin.y && star.position.y + star.size <= origin.y + size.y);
        req(star.size == 2.f || star.size == 4.f);
        req(star.brightness >= 90 && star.brightness <= 220);
      }
    }
    // Deterministic: the same seed gives the same sky, another seed another one.
    const auto again = makeStarfield(7, 60, origin, size);
    for (std::size_t i = 0; i < stars.size(); ++i)
      req(stars[i].position == again[i].position && stars[i].brightness == again[i].brightness);
    const auto other = makeStarfield(8, 60, origin, size);
    bool differs = false;
    for (std::size_t i = 0; i < stars.size(); ++i)
      differs = differs || stars[i].position != other[i].position;
    req(differs);
    req(makeStarfield(7, 0, origin, size).empty());
    // Not all clumped in one place: the stars cover both halves of the field.
    int left = 0, top = 0;
    for (const Star &star : stars) {
      left += star.position.x < origin.x + size.x / 2 ? 1 : 0;
      top += star.position.y < origin.y + size.y / 2 ? 1 : 0;
    }
    req(left > 10 && left < 50 && top > 10 && top < 50);
  });
}
