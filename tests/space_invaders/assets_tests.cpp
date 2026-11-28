#include <space_invaders/sprite_loader.hpp>

#include "test_support.hpp"

#include <engine/log.hpp>
#include <engine/renderer.hpp>
#include <engine/window.hpp>

#include <filesystem>

#ifndef INVADERS_ASSET_DIR
#error "INVADERS_ASSET_DIR must be defined for this test"
#endif

using namespace invaders;

#define req(x) test::require((x), "assets: " #x)

namespace fs = std::filesystem;

namespace {

int loadedCount(const SpriteSet &s) {
  return int(s.alien[0].has_value()) + int(s.alien[1].has_value()) + int(s.alien[2].has_value()) +
         int(s.turret.has_value()) + int(s.alienBullet.has_value());
}

} // namespace

int main() {
  return test::run([] {
    engine::log::init();
    engine::Window window("assets test", 320, 240);
    engine::Renderer renderer(window);

    // The shipped directory loads all five sprites, and each handle is a usable texture.
    {
      const SpriteSet sprites = loadSprites(renderer, INVADERS_ASSET_DIR);
      req(loadedCount(sprites) == 5);
      for (auto id : {*sprites.alien[0], *sprites.alien[1], *sprites.alien[2], *sprites.turret,
                      *sprites.alienBullet})
        renderer.drawTexture(id, {0.f, 0.f}, {16.f, 16.f}); // throws if the id is not valid
      // Five different files give five different textures.
      req(*sprites.alien[0] != *sprites.alien[1] && *sprites.alien[1] != *sprites.alien[2] &&
          *sprites.alien[2] != *sprites.turret && *sprites.turret != *sprites.alienBullet);
    }
    // The same directory without its trailing slash works too.
    {
      std::string dir = INVADERS_ASSET_DIR;
      while (!dir.empty() && dir.back() == '/')
        dir.pop_back();
      req(loadedCount(loadSprites(renderer, dir)) == 5);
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
