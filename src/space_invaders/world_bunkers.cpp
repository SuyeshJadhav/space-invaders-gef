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

void InvadersWorld::resolveBunkerHits(engine::Scene &scene, std::int64_t tick, float dt) {
  if (bunkerCellCount() == 0)
    return;
  const auto resolve = [&](const std::vector<Bullet *> &shots, glm::vec2 size, int travelY) {
    for (std::size_t i = 0; i < shots.size();) {
      Bullet *shot = shots[i];
      const auto pos = scene.transform(shot->entity).position;
      const auto velocity = scene.getRigidBody(shot->entity)->velocity;
      const auto [sweptPos, sweptSize] = sweptRect(pos, size, velocity, dt);
      const auto candidates = cellsOverlapping(sweptPos, sweptSize, travelY, cfg_);
      const auto hit = std::ranges::find_if(candidates, [this](const CellIndex &cell) {
        return bunkerCellAlive(cell);
      });
      if (hit == candidates.end()) {
        ++i;
        continue;
      }
      destroyBullet(scene, shot);
      const int radius = std::max(0, cfg_.bunkerSplash);
      for (const auto &cell : splashCells(*hit, radius))
        destroyCell(scene, cell);
      const float inset = radius * kBunkerCellSize;
      const float width = kBunkerCellSize + 2.f * inset;
      spawnEffect(scene, EffectKind::Puff,
                  bunkerCellPosition(*hit, cfg_) - glm::vec2{inset, inset}, {width, width}, tick);
    }
  };
  resolve(playerShots_, cfg_.playerBulletSize, -1);
  resolve(enemyShots_, cfg_.alienBulletSize, +1);
}

void InvadersWorld::eraseCellsUnderRack(engine::Scene &scene) {
  if (bunkerCellCount() == 0)
    return;
  for (const auto *alien : alienList_) {
    const auto pos = scene.transform(alien->entity).position;
    for (const auto &cell : cellsOverlapping(pos, cfg_.alienSize, +1, cfg_))
      destroyCell(scene, cell);
  }
}

} // namespace invaders
