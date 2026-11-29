#include "test_support.hpp"

#include <space_invaders/ui_loader.hpp>

#include <engine/log.hpp>
#include <engine/window.hpp>

#include <filesystem>
#include <fstream>
#include <set>

using namespace invaders;

#define req(x) test::require((x), "UI loader: " #x)

namespace fs = std::filesystem;

int main() {
  return test::run([] {
    engine::log::init();
    engine::Window window("UI loader test", 320, 240);
    engine::Renderer renderer(window);
    const fs::path shipped = fs::path(INVADERS_ASSET_DIR) / "ui";
    const auto all = loadUi(renderer, shipped);
    req(all.count() == 16);
    std::set<engine::TextureId> handles;
    for (const auto texture : all.textures) {
      req(texture.has_value());
      handles.insert(*texture);
      renderer.drawTexture(*texture, {0, 0}, {16, 16});
    }
    req(handles.size() == 16);

    const fs::path partial = fs::temp_directory_path() / "invaders_ui_loader_test";
    fs::remove_all(partial);
    req(loadUi(renderer, partial).count() == 0);
    fs::create_directory(partial);
    constexpr auto missing = layout::Image::Score;
    for (std::size_t i = 0; i < layout::kImages.size(); ++i) {
      if (static_cast<layout::Image>(i) != missing) {
        const char *file = layout::kImages[i].file;
        fs::copy_file(shipped / file, partial / file);
      }
    }
    const auto checkPartial = [&](const UiSet &ui) {
      req(ui.count() == 15);
      for (std::size_t i = 0; i < layout::kImages.size(); ++i) {
        const auto image = static_cast<layout::Image>(i);
        req(ui[image].has_value() == (image != missing));
      }
    };
    checkPartial(loadUi(renderer, partial));
    const auto missingPath = partial / layout::kImages[static_cast<std::size_t>(missing)].file;
    std::ofstream(missingPath) << "not a PNG";
    checkPartial(loadUi(renderer, partial));
    fs::remove_all(partial);
  });
}
