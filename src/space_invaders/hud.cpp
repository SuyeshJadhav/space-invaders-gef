#include <space_invaders/hud.hpp>

#include <fmt/format.h>

#include <cstddef>

namespace invaders {

std::string scoreLabel(int score) { return fmt::format("SCORE {:04}", score); }
std::string livesLabel(int lives) { return fmt::format("LIVES {}", lives); }
std::string bombsLabel(int bombs) { return fmt::format("BOMBS {}", bombs); }

std::string poolLabel(const PoolUsage &usage) {
  if (usage.pooled)
    return fmt::format("POOL ALIENS {}/{} SHOTS {}/{} ENEMY {}/{}", usage.aliens,
                       usage.alienCapacity, usage.shots, usage.shotCapacity, usage.enemyShots,
                       usage.enemyCapacity);
  return fmt::format("HEAP ALIENS {} SHOTS {} ENEMY {}", usage.aliens, usage.shots,
                     usage.enemyShots);
}

std::string statusLabel(RoundState state) {
  switch (state) {
  case RoundState::Playing:
    return "STATUS: PLAY";
  case RoundState::Won:
    return "STATUS: YOU WIN - PRESS R";
  case RoundState::Lost:
    return "STATUS: GAME OVER - PRESS R";
  }
  return "STATUS: PLAY";
}

HudIds createHud(engine::Scene &scene, engine::FontId font) {
  const auto make = [&](float y, const std::string &value) {
    const engine::EntityId id = scene.createEntity();
    scene.transform(id).position = {64.f, y};
    scene.addText(id, engine::Text{value, font, engine::Color{235, 235, 235, 255}});
    return id;
  };
  HudIds ids;
  ids.score = make(64.f, scoreLabel(0));
  ids.lives = make(112.f, livesLabel(0));
  ids.bombs = make(160.f, bombsLabel(0));
  ids.pools = make(208.f, "");
  ids.status = make(400.f, statusLabel(RoundState::Playing));
  return ids;
}

void updateHud(engine::Scene &scene, const HudIds &ids, const Status &status,
               const PoolUsage &usage) {
  const auto set = [&](engine::EntityId id, std::string value) {
    if (engine::Text *text = scene.getText(id))
      text->val = std::move(value);
  };
  set(ids.score, scoreLabel(status.score));
  set(ids.lives, livesLabel(status.lives));
  set(ids.bombs, bombsLabel(status.bombsLeft));
  set(ids.pools, poolLabel(usage));
  set(ids.status, statusLabel(status.state));
}

} // namespace invaders
