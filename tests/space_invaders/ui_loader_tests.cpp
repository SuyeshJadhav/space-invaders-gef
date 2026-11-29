#include "temp_directory.hpp"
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
    const fs::path assets = INVADERS_ASSET_DIR;
    const fs::path shipped = assets / "ui";
    const auto all = loadUi(renderer, shipped);
    const std::size_t expected = fs::exists(shipped) ? 16 : 0;
    req(all.count() == expected);
    std::set<engine::TextureId> handles;
    for (const auto texture : all.textures) {
      if (!texture)
        continue;
      handles.insert(*texture);
      renderer.drawTexture(*texture, {0, 0}, {16, 16});
    }
    req(handles.size() == expected);

    const invaders_test::TempDirectory fixture("invaders_ui_loader_test");
    const auto &partial = fixture.path();
    req(loadUi(renderer, partial / "missing").count() == 0);
    constexpr auto missing = layout::Image::Score;
    for (std::size_t i = 0; i < layout::kImages.size(); ++i) {
      if (static_cast<layout::Image>(i) != missing) {
        const char *file = layout::kImages[i].file;
        fs::copy_file(assets / "turret.png", partial / file);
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
  });
}
