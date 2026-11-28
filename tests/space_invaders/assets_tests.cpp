#include <space_invaders/sprite_loader.hpp>

#include "test_support.hpp"

#include <engine/log.hpp>
#include <engine/renderer.hpp>
#include <engine/window.hpp>

#include <filesystem>
#include <set>

#ifndef INVADERS_ASSET_DIR
#error "INVADERS_ASSET_DIR must be defined for this test"
#endif

using namespace invaders;

#define req(x) test::require((x), "assets: " #x)

namespace fs = std::filesystem;

namespace {

int loadedCount(const SpriteSet &s) {
  int count = int(s.turret.has_value()) + int(s.alienBullet.has_value());
  for (std::size_t band = 0; band < 3; ++band)
    count += int(s.alien[band].has_value()) + int(s.alienB[band].has_value());
  return count;
}

} // namespace

int main() {
  return test::run([] {
    engine::log::init();
    engine::Window window("assets test", 320, 240);
    engine::Renderer renderer(window);

    // The shipped directory loads all eight sprites, and each handle is a usable texture.
    {
      const SpriteSet sprites = loadSprites(renderer, INVADERS_ASSET_DIR);
      req(loadedCount(sprites) == 8);
      std::set<engine::TextureId> ids;
      for (std::size_t band = 0; band < 3; ++band) {
        ids.insert(*sprites.alien[band]);
        ids.insert(*sprites.alienB[band]);
      }
      ids.insert(*sprites.turret);
      ids.insert(*sprites.alienBullet);
      req(ids.size() == 8); // eight different files give eight different textures
      for (auto id : ids)
        renderer.drawTexture(id, {0.f, 0.f}, {16.f, 16.f}); // throws if the id is not valid
    }
    // The same directory without its trailing slash works too.
    {
      std::string dir = INVADERS_ASSET_DIR;
      while (!dir.empty() && dir.back() == '/')
        dir.pop_back();
      req(loadedCount(loadSprites(renderer, dir)) == 8);
    }
    // A missing directory gives the all-colour fallback and does not throw.
    {
      const SpriteSet sprites = loadSprites(renderer, "/nonexistent/invaders/assets/");
      req(loadedCount(sprites) == 0);
    }
    // A directory with only one of the files loads that one and falls back for the rest.
    {
      const fs::path temp = fs::temp_directory_path() / "invaders_assets_partial_test";
      fs::remove_all(temp);
      fs::create_directories(temp);
      fs::copy_file(fs::path(INVADERS_ASSET_DIR) / "turret.png", temp / "turret.png");
      const SpriteSet sprites = loadSprites(renderer, temp.string());
      fs::remove_all(temp);
      req(sprites.turret.has_value());
      req(loadedCount(sprites) == 1);
    }
  });
}
