#pragma once

#include <space_invaders/config.hpp>

#include <utility>
#include <vector>

namespace invaders {

inline constexpr int kBunkerCols = 11, kBunkerRows = 8;
inline constexpr float kBunkerCellSize = 8.f; // 2 native pixels × 4 units/px.

struct CellIndex {
  int bunker, row, col;
  bool operator==(const CellIndex &) const = default;
};

bool bunkerMaskHas(int row, int col) noexcept;
int bunkerMaskCount() noexcept;
glm::vec2 bunkerCellPosition(const CellIndex &, const Config &) noexcept;
int bunkerFlatIndex(const CellIndex &) noexcept;

/** Strict overlap, ordered by travel direction, distance to the rect's centre x, then column. */
std::vector<CellIndex> cellsOverlapping(glm::vec2 pos, glm::vec2 size, int travelY, const Config &);
/** Mask cells in the same bunker within Chebyshev distance radius of the hit. */
std::vector<CellIndex> splashCells(const CellIndex &hit, int radius);
/** Bounding rect of the previous and current positions, where pos is the current position. */
std::pair<glm::vec2, glm::vec2> sweptRect(glm::vec2 pos, glm::vec2 size, glm::vec2 velocity,
                                        float dt) noexcept;

} // namespace invaders
