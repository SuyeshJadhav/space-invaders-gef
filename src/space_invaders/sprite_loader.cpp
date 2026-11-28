#include <space_invaders/sprite_loader.hpp>

#include <engine/log.hpp>

#include <exception>
#include <filesystem>
#include <optional>

namespace invaders {

SpriteSet loadSprites(engine::Renderer &renderer, const std::string &directory) {
  std::string prefix = directory;
  if (!prefix.empty() && prefix.back() != '/')
    prefix += '/';
  const auto load = [&](const char *file) -> std::optional<engine::TextureId> {
    try {
      return renderer.loadTexture(prefix + file);
    } catch (const std::exception &error) {
      engine::log::warn("invaders: sprite {}{} not loaded ({}); using a coloured rectangle", prefix,
                        file, error.what());
      return std::nullopt;
    }
  };
  const auto loadOptional = [&](const char *file) -> std::optional<engine::TextureId> {
    std::error_code error;
    if (!std::filesystem::exists(prefix + file, error))
      return std::nullopt;
    return load(file);
  };
  SpriteSet sprites;
  sprites.alien = {load("alien_squid.png"), load("alien_moth.png"), load("alien_crab.png")};
  sprites.alienB = {load("alien_squid_b.png"), load("alien_moth_b.png"), load("alien_crab_b.png")};
  sprites.turret = load("turret.png");
  sprites.alienBullet = load("alien_bullet.png");
  sprites.saucer = loadOptional("saucer.png");
  sprites.alienBlast = loadOptional("alien_blast.png");
  sprites.playerBlast = loadOptional("player_blast.png");
  sprites.bunker = loadOptional("bunker_cell.png");
  return sprites;
}

} // namespace invaders
