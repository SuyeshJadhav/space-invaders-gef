#pragma once

#include <space_invaders/layout.hpp>

#include <engine/renderTypes.hpp>

#include <algorithm>
#include <array>
#include <optional>

namespace invaders {

/** Optional texture handles for the HUD and end-of-round banner. Texture id 0 is valid. */
struct UiSet {
  std::array<std::optional<engine::TextureId>, layout::kImages.size()> textures{};

  std::optional<engine::TextureId> operator[](layout::Image image) const {
    return textures[static_cast<std::size_t>(image)];
  }

  std::size_t count() const {
    return std::ranges::count_if(textures, [](const auto &texture) { return texture.has_value(); });
  }
};

} // namespace invaders
