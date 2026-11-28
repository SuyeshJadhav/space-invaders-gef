#include "test_support.hpp"

#include <space_invaders/bunker.hpp>

#include <algorithm>

using namespace invaders;

#define req(x) test::require((x), "bunker geometry: " #x)

int main() {
  return test::run([] {
    Config c;
    req(bunkerMaskCount() == 74);
    req(!bunkerMaskHas(0, 1) && bunkerMaskHas(0, 2));
    req(!bunkerMaskHas(7, 3) && bunkerMaskHas(7, 2));
    req(!bunkerMaskHas(-1, 2) && !bunkerMaskHas(7, 11));
    req(bunkerCellPosition({0, 0, 2}, c) == glm::vec2(662.f, 812.f));
    req(bunkerCellPosition({3, 7, 10}, c) == glm::vec2(1266.f, 868.f));
    req(bunkerFlatIndex({3, 7, 10}) == 351);

    const auto down = cellsOverlapping({662.f, 800.f}, {8.f, 24.f}, +1, c);
    req((down == std::vector<CellIndex>{{0, 0, 2}, {0, 1, 2}}));
    const auto up = cellsOverlapping({648.f, 860.f}, {4.f, 16.f}, -1, c);
    req((up == std::vector<CellIndex>{{0, 7, 0}, {0, 6, 0}}));
    const auto nearer = cellsOverlapping({668.f, 800.f}, {8.f, 24.f}, +1, c);
    req((nearer.size() == 4 && nearer[0] == CellIndex{0, 0, 3}));
    const auto tied = cellsOverlapping({666.f, 812.f}, {8.f, 8.f}, +1, c);
    req((tied == std::vector<CellIndex>{{0, 0, 2}, {0, 0, 3}}));
    req(cellsOverlapping({750.f, 800.f}, {8.f, 80.f}, +1, c).empty());

    const auto splash = splashCells({0, 1, 2}, 1);
    req(splash.size() == 8);
    req(std::ranges::find(splash, CellIndex{0, 1, 2}) != splash.end());
    req(std::ranges::find(splash, CellIndex{0, 0, 1}) == splash.end());

    const auto [pos, size] = sweptRect({648.f, 860.f}, {4.f, 16.f}, {0.f, -960.f}, 1.f / 60.f);
    req(pos == glm::vec2(648.f, 860.f) && size.x == 4.f && test::near(size.y, 32.f));
    const auto caught = cellsOverlapping(pos, size, -1, c);
    req((caught.size() == 2 && caught.front() == CellIndex{0, 7, 0}));
  });
}
