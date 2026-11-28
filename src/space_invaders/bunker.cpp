#include <space_invaders/bunker.hpp>

#include <algorithm>
#include <cmath>
#include <string_view>
#include <tuple>

namespace invaders {

namespace {

constexpr std::string_view mask[kBunkerRows] = {
    "..#######..", ".#########.", "###########", "###########",
    "###########", "###########", "####...####", "###.....###",
};

} // namespace

bool bunkerMaskHas(int row, int col) noexcept {
  return row >= 0 && row < kBunkerRows && col >= 0 && col < kBunkerCols && mask[row][col] == '#';
}

int bunkerMaskCount() noexcept {
  int count = 0;
  for (const auto row : mask)
    count += static_cast<int>(std::ranges::count(row, '#'));
  return count;
}

glm::vec2 bunkerCellPosition(const CellIndex &cell, const Config &cfg) noexcept {
  return cfg.bunkerOrigin +
         glm::vec2{cell.bunker * cfg.bunkerPitchX + cell.col * kBunkerCellSize,
                   cell.row * kBunkerCellSize};
}

int bunkerFlatIndex(const CellIndex &cell) noexcept {
  return (cell.bunker * kBunkerRows + cell.row) * kBunkerCols + cell.col;
}

std::vector<CellIndex> cellsOverlapping(glm::vec2 pos, glm::vec2 size, int travelY,
                                        const Config &cfg) {
  std::vector<CellIndex> cells;
  const auto end = pos + size;
  if (!(end.x > pos.x && end.y > pos.y))
    return cells;

  const auto firstCell = [](float min, float origin, int limit) {
    const float offset = std::floor((min - origin) / kBunkerCellSize);
    return static_cast<int>(std::clamp(offset, 0.f, static_cast<float>(limit)));
  };
  const auto pastLastCell = [](float max, float origin, int limit) {
    const float offset = std::ceil((max - origin) / kBunkerCellSize);
    return static_cast<int>(std::clamp(offset, 0.f, static_cast<float>(limit)));
  };

  const int firstRow = firstCell(pos.y, cfg.bunkerOrigin.y, kBunkerRows);
  const int pastLastRow = pastLastCell(end.y, cfg.bunkerOrigin.y, kBunkerRows);
  if (firstRow >= pastLastRow)
    return cells;
  for (int bunker = 0; bunker < cfg.bunkerCount; ++bunker) {
    const float left = bunkerCellPosition({bunker, 0, 0}, cfg).x;
    const int firstCol = firstCell(pos.x, left, kBunkerCols);
    const int pastLastCol = pastLastCell(end.x, left, kBunkerCols);
    for (int row = firstRow; row < pastLastRow; ++row)
      for (int col = firstCol; col < pastLastCol; ++col)
        if (bunkerMaskHas(row, col))
          cells.push_back({bunker, row, col});
  }
  const float centreX = pos.x + size.x / 2.f;
  std::ranges::sort(cells, {}, [&](const CellIndex &cell) {
    const float cellX = bunkerCellPosition(cell, cfg).x + kBunkerCellSize / 2.f;
    return std::tuple{travelY < 0 ? -cell.row : cell.row, std::abs(cellX - centreX), cell.col,
                      cell.bunker};
  });
  return cells;
}

std::vector<CellIndex> splashCells(const CellIndex &hit, int radius) {
  std::vector<CellIndex> cells;
  if (!bunkerMaskHas(hit.row, hit.col))
    return cells;
  for (int row = 0; row < kBunkerRows; ++row)
    for (int col = 0; col < kBunkerCols; ++col)
      if (bunkerMaskHas(row, col) &&
          std::max(std::abs(hit.row - row), std::abs(hit.col - col)) <= radius)
        cells.push_back({hit.bunker, row, col});
  return cells;
}

std::pair<glm::vec2, glm::vec2> sweptRect(glm::vec2 pos, glm::vec2 size, glm::vec2 velocity,
                                        float dt) noexcept {
  const auto delta = velocity * dt;
  return {{pos.x - std::max(delta.x, 0.f), pos.y - std::max(delta.y, 0.f)},
          size + glm::vec2{std::abs(delta.x), std::abs(delta.y)}};
}

} // namespace invaders
