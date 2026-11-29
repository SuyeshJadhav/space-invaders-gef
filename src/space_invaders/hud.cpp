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
constexpr float kPlainBannerTitleY = 620.f, kPlainBannerHintY = 680.f;
constexpr float kLegendFirstY = 800.f, kLegendStepY = 48.f;

engine::EntityId addHudImage(engine::Scene &scene, layout::Rect rect, engine::TextureId texture,
                            HudImage::Layer layer) {
  const auto id = scene.createEntity();
  scene.transform(id).position = {rect.x, rect.y};
  scene.add<HudImage>(id, {texture, {rect.width, rect.height}, layer});
  return id;
}

void updateLivesPlate(engine::Scene &scene, HudIds &ids, int lives) {
  using layout::Image;
  if (const auto texture = ids.ui[lives == 1 ? Image::LivesWarning : Image::Lives]) {
    if (ids.livesPlate)
      scene.get<HudImage>(*ids.livesPlate)->texture = *texture;
    else
      ids.livesPlate = addHudImage(scene, layout::kLives, *texture, HudImage::Layer::Plate);
  } else if (ids.livesPlate) {
    scene.destroyEntity(*ids.livesPlate);
    ids.livesPlate.reset();
  }
}

bool updateIcons(engine::Scene &scene, std::vector<engine::EntityId> &icons, layout::Rect row,
                 int width, std::optional<engine::TextureId> texture, int count) {
  const int stride = width + layout::kIconGap;
  const int capacity = (row.width + layout::kIconGap) / stride;
  const bool useIcons = texture && count >= 0 && count <= capacity;
  const auto wanted = useIcons ? static_cast<std::size_t>(count) : 0;
  while (icons.size() > wanted) {
    scene.destroyEntity(icons.back());
    icons.pop_back();
  }
  icons.reserve(wanted);
  while (icons.size() < wanted) {
    const int x = row.x + static_cast<int>(icons.size()) * stride;
    icons.push_back(addHudImage(scene, {x, row.y, width, row.height}, *texture,
                                HudImage::Layer::Icon));
  }
  return useIcons;
}
} // namespace

HudIds createHud(engine::Scene &scene, engine::FontId font, const UiSet &ui) {
  using namespace layout;
  const bool styled = ui.count() > std::size_t(ui[Image::Banner].has_value());
  const auto plate = [&](Image image, Rect rect) {
    if (const auto texture = ui[image])
      addHudImage(scene, rect, *texture, HudImage::Layer::Plate);
  };
  plate(Image::Title, kTitle);
  plate(Image::Score, kScore);
  plate(Image::HiScore, kHiScore);
  plate(Image::Wave, kWave);
  plate(Image::Bombs, kBombs);
  plate(Image::Allocation, kAllocation);
  plate(Image::Controls, kControls);
  for (const Keycap &key : kLegendKeys)
    if (const auto texture = ui[key.image])
      addHudImage(scene, key.rect, *texture, HudImage::Layer::Icon);

  const auto make = [&](float y, Point anchor, const std::string &value) {
    const engine::EntityId id = scene.createEntity();
    scene.transform(id).position = styled ? glm::vec2{anchor.x, anchor.y} : glm::vec2{64.f, y};
    scene.addText(id, engine::Text{value, font, engine::Color{235, 235, 235, 255}});
    return id;
  };
  HudIds ids{};
  ids.ui = ui;
  ids.score = make(64.f, kScoreText, scoreLabel(0));
  ids.lives = make(112.f, kLivesText, livesLabel(0));
  ids.bombs = make(160.f, kBombsText, bombsLabel(0));
  PoolUsage emptyUsage{};
  emptyUsage.pooled = true;
  ids.pools = make(208.f, kPoolsText, poolLabel(emptyUsage));
  ids.cellPools = make(256.f, kCellPoolsText, cellPoolLabel(emptyUsage));
  ids.hiScore = make(304.f, kHiScoreText, hiScoreLabel(0));
  ids.wave = make(352.f, kWaveText, waveLabel(1));
  ids.status = make(400.f, kStatusText, statusLabel(RoundState::Playing));
  ids.title = make(16.f, kTitleText, titleLabel());
  const auto &legend = legendLines();
  for (std::size_t i = 0; i < legend.size(); ++i)
    ids.legend[i] = make(kLegendFirstY + kLegendStepY * static_cast<float>(i), kLegendText[i],
                         legend[i]);
  // The banner lines have no Text until a round ends: Renderer::drawEntities throws
  // "Text has zero width" for an empty string.
  ids.bannerTitle = scene.createEntity();
  ids.bannerHint = scene.createEntity();
  ids.saucerScore = scene.createEntity();
  ids.font = font;
  return ids;
}

void updateHud(engine::Scene &scene, HudIds &ids, const Status &status,
               const PoolUsage &usage) {
  using namespace layout;
  const auto set = [&](engine::EntityId id, std::string value) {
    if (engine::Text *text = scene.getText(id))
      text->val = std::move(value);
  };
  set(ids.score, scoreLabel(status.score));
  updateLivesPlate(scene, ids, status.lives);
  const bool lifeIcons = updateIcons(scene, ids.lifeIcons, kLifeRow, kLifeIconWidth,
                                     ids.ui[Image::LifeIcon], status.lives);
  const bool bombIcons = updateIcons(scene, ids.bombIcons, kBombRow, kBombIconWidth,
                                     ids.ui[Image::BombIcon], status.bombsLeft);
  set(ids.lives, lifeIcons ? "LIVES" : livesLabel(status.lives));
  set(ids.bombs, bombIcons ? "BOMBS" : bombsLabel(status.bombsLeft));
  set(ids.pools, poolLabel(usage));
  set(ids.cellPools, cellPoolLabel(usage));
  set(ids.hiScore, hiScoreLabel(status.hiScore));
  set(ids.wave, waveLabel(status.wave));
  set(ids.status, statusLabel(status.state));
  const Banner banner = bannerLabels(status.state);
  const auto bannerTexture = ids.ui[Image::Banner];
  const bool showPanel = bannerTexture && !banner.title.empty() && !banner.hint.empty();
  if (showPanel && !ids.bannerPlate) {
    ids.bannerPlate = addHudImage(scene, kBanner, *bannerTexture, HudImage::Layer::Banner);
  } else if (!showPanel && ids.bannerPlate) {
    scene.destroyEntity(*ids.bannerPlate);
    ids.bannerPlate.reset();
  }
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
  setBanner(ids.bannerTitle, banner.title, showPanel ? kBannerTitleY : kPlainBannerTitleY);
  setBanner(ids.bannerHint, banner.hint, showPanel ? kBannerHintY : kPlainBannerHintY);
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
