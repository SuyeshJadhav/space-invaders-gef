#pragma once

#include <engine/entity.hpp>
#include <engine/renderTypes.hpp>

#include <array>
#include <optional>

namespace invaders {

/** Texture handles for the game's sprites. An empty entry keeps that object's solid-colour
 *  rectangle, which is also what runs without a renderer (tests) and a failed file load get. */
struct SpriteSet {
  /** Indexed by spriteBandForRow(): top row, middle two rows, bottom two rows. */
  std::array<std::optional<engine::TextureId>, 3> alien;
  /** The second animation frame of each band, shown on every other rack step. Optional: a band
   *  without one keeps showing its `alien` texture. */
  std::array<std::optional<engine::TextureId>, 3> alienB;
  std::optional<engine::TextureId> turret;
  std::optional<engine::TextureId> alienBullet;
  std::optional<engine::TextureId> saucer, alienBlast, playerBlast, bunker;
};

/** 0 for the top (30 point) row, 1 for rows 1 and 2 (20 points), 2 for rows 3 and 4 (10). */
inline int spriteBandForRow(int row) noexcept { return row <= 0 ? 0 : (row <= 2 ? 1 : 2); }

/** A shape of the given size that is drawn with `texture` when there is one, else in `color`. */
inline engine::Shape makeShape(glm::vec2 size, engine::Color color,
                               std::optional<engine::TextureId> texture) {
  engine::Shape shape{size, color};
  shape.texture = texture;
  return shape;
}

} // namespace invaders
