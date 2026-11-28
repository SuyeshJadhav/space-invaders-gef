#include <space_invaders/world.hpp>

#include <algorithm>
#include <stdexcept>

namespace invaders {

void InvadersWorld::spawnBunkers(engine::Scene &scene) {
  const auto limit = static_cast<std::size_t>(std::max(0, cfg_.bunkerCount)) * bunkerMaskCount();
  constexpr glm::vec2 size{kBunkerCellSize, kBunkerCellSize};
  for (int bunker = 0; bunker < cfg_.bunkerCount; ++bunker) {
    for (int row = 0; row < kBunkerRows; ++row) {
      for (int col = 0; col < kBunkerCols; ++col) {
        if (!bunkerMaskHas(row, col))
          continue;
        const CellIndex index{bunker, row, col};
        auto *&cell = cellGrid_[bunkerFlatIndex(index)];
        if (cell || cells_.size() >= limit || cells_.full())
          throw std::logic_error("InvadersWorld: bunkers were not cleared");
        const auto entity = scene.createEntity();
        try {
          scene.transform(entity).position = bunkerCellPosition(index, cfg_);
          scene.addShape(entity, engine::Shape{size, {72, 220, 90, 255}, std::nullopt});
          cell = cells_.create(BunkerCell{index, entity});
        } catch (...) {
          scene.destroyEntity(entity);
          throw;
        }
      }
    }
  }
}

void InvadersWorld::clearBunkers(engine::Scene &scene) noexcept {
  for (const auto *cell : cellGrid_)
    if (cell)
      destroyCell(scene, cell->cell);
}

void InvadersWorld::destroyCell(engine::Scene &scene, const CellIndex &index) noexcept {
  if (!bunkerCellAlive(index))
    return;
  auto *&cell = cellGrid_[bunkerFlatIndex(index)];
  scene.destroyEntity(cell->entity);
  cells_.destroy(cell);
  cell = nullptr;
}

std::size_t InvadersWorld::bunkerCellCount(int bunker) const {
  if (bunker < 0 || bunker >= cfg_.bunkerCount)
    return 0;
  const auto first = cellGrid_.begin() + bunkerFlatIndex({bunker, 0, 0});
  return static_cast<std::size_t>(std::count_if(first, first + kBunkerRows * kBunkerCols,
                                               [](const BunkerCell *cell) { return cell != nullptr; }));
}

bool InvadersWorld::bunkerCellAlive(const CellIndex &index) const {
  return index.bunker >= 0 && index.bunker < cfg_.bunkerCount &&
         bunkerMaskHas(index.row, index.col) && cellGrid_[bunkerFlatIndex(index)] != nullptr;
}

} // namespace invaders
