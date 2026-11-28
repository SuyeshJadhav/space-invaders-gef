#include <space_invaders/hud.hpp>

#include <fmt/format.h>

#include <cstddef>

namespace invaders {

std::string scoreLabel(int score) { return fmt::format("SCORE {:04}", score); }
std::string livesLabel(int lives) { return fmt::format("LIVES {}", lives); }
std::string bombsLabel(int bombs) { return fmt::format("BOMBS {}", bombs); }
std::string hiScoreLabel(int score) { return fmt::format("HI-SCORE {:04}", score); }
std::string waveLabel(int wave) { return fmt::format("WAVE {}", wave); }
std::string saucerScoreLabel(int prize) { return fmt::format("{}", prize); }

std::string poolLabel(const PoolUsage &usage) {
  if (usage.pooled)
    return fmt::format("POOL ALIENS {}/{} SHOTS {}/{} ENEMY {}/{}", usage.aliens,
                       usage.alienCapacity, usage.shots, usage.shotCapacity, usage.enemyShots,
                       usage.enemyCapacity);
  return fmt::format("HEAP ALIENS {} SHOTS {} ENEMY {}", usage.aliens, usage.shots,
                     usage.enemyShots);
}

std::string cellPoolLabel(const PoolUsage &usage) {
  if (usage.pooled)
    return fmt::format("POOL CELLS {}/{} FX {}/{}", usage.cells, usage.cellCapacity,
                       usage.effects, usage.effectCapacity);
  return fmt::format("HEAP CELLS {} FX {}", usage.cells, usage.effects);
}

std::string statusLabel(RoundState state) {
  switch (state) {
  case RoundState::Playing:
    return "STATUS: PLAY";
  case RoundState::Lost:
    return "STATUS: GAME OVER - PRESS R";
  }
  return "STATUS: PLAY";
}

std::string titleLabel() { return "SPACE INVADERS"; }

const std::array<std::string, 4> &legendLines() {
  static const std::array<std::string, 4> lines{"LEFT RIGHT  MOVE", "SPACE  FIRE",
                                                "LEFT+RIGHT  SMART BOMB", "R  RESTART"};
  return lines;
}

Banner bannerLabels(RoundState state) {
  switch (state) {
  case RoundState::Playing:
    return {};
  case RoundState::Lost:
    return {"GAME OVER", "PRESS R TO TRY AGAIN"};
  }
  return {};
}

glm::vec2 bannerPosition(const std::string &line, float y) {
  return {kFieldCentreX - 0.5f * static_cast<float>(line.size()) * kHudCharWidth, y};
}

namespace {
constexpr float kBannerTitleY = 620.f, kBannerHintY = 680.f;
constexpr float kLegendFirstY = 800.f, kLegendStepY = 48.f;
} // namespace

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
  PoolUsage emptyUsage{};
  emptyUsage.pooled = true;
  ids.pools = make(208.f, poolLabel(emptyUsage));
  ids.cellPools = make(256.f, cellPoolLabel(emptyUsage));
  ids.hiScore = make(304.f, hiScoreLabel(0));
  ids.wave = make(352.f, waveLabel(1));
  ids.status = make(400.f, statusLabel(RoundState::Playing));
  ids.title = make(16.f, titleLabel());
  const auto &legend = legendLines();
  for (std::size_t i = 0; i < legend.size(); ++i)
    ids.legend[i] = make(kLegendFirstY + kLegendStepY * static_cast<float>(i), legend[i]);
  // The banner lines have no Text until a round ends: Renderer::drawEntities throws
  // "Text has zero width" for an empty string.
  ids.bannerTitle = scene.createEntity();
  ids.bannerHint = scene.createEntity();
  ids.saucerScore = scene.createEntity();
  ids.font = font;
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
  set(ids.cellPools, cellPoolLabel(usage));
  set(ids.hiScore, hiScoreLabel(status.hiScore));
  set(ids.wave, waveLabel(status.wave));
  set(ids.status, statusLabel(status.state));
  const Banner banner = bannerLabels(status.state);
  const auto setBanner = [&](engine::EntityId id, const std::string &value, float y) {
    if (value.empty()) {
      scene.removeText(id);
      return;
    }
    if (engine::Text *text = scene.getText(id))
      text->val = value;
    else
      scene.addText(id, engine::Text{value, ids.font, engine::Color{255, 215, 90, 255}});
    scene.transform(id).position = bannerPosition(value, y);
  };
  setBanner(ids.bannerTitle, banner.title, kBannerTitleY);
  setBanner(ids.bannerHint, banner.hint, kBannerHintY);
}

void showSaucerScore(engine::Scene &scene, const HudIds &ids, int prize, glm::vec2 at) {
  scene.transform(ids.saucerScore).position = at;
  scene.addText(ids.saucerScore, engine::Text{saucerScoreLabel(prize), ids.font,
                                             engine::Color{255, 215, 90, 255}});
}

void hideSaucerScore(engine::Scene &scene, const HudIds &ids) {
  scene.removeText(ids.saucerScore);
}

} // namespace invaders
