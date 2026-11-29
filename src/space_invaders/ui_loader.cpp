#include <space_invaders/ui_loader.hpp>

#include <engine/log.hpp>

#include <stdexcept>

namespace invaders {

UiSet loadUi(engine::Renderer &renderer, const std::filesystem::path &directory) {
  UiSet ui;
  for (std::size_t i = 0; i < layout::kImages.size(); ++i) {
    const auto path = (directory / layout::kImages[i].file).string();
    try {
      ui.textures[i] = renderer.loadTexture(path);
    } catch (const std::runtime_error &error) {
      engine::log::warn("invaders: UI image {} not loaded ({}); using plain HUD", path,
                        error.what());
    }
  }
  return ui;
}

} // namespace invaders
