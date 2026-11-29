#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <set>

using namespace invaders;
using namespace invaders_test;
using namespace invaders::layout;

#define req(x) test::require((x), "UI HUD: " #x)

namespace {
engine::TextureId texture(Image image) {
  return static_cast<engine::TextureId>(image);
}

std::set<engine::EntityId> imagesWith(const engine::Scene &scene, Image image) {
  std::set<engine::EntityId> ids;
  for (const auto &[id, hud] : scene.all<HudImage>())
    if (hud.texture == texture(image))
      ids.insert(id);
  return ids;
}

void checkIconRow(const engine::Scene &scene, Image image, int count, Rect row,
                  int width) {
  const auto ids = imagesWith(scene, image);
  req(ids.size() == static_cast<std::size_t>(count));
  std::set<float> xPositions;
  for (const auto id : ids) {
    const auto &at = scene.transform(id).position;
    const auto &icon = *scene.get<HudImage>(id);
    req(at.y == row.y);
    req(icon.size == glm::vec2(width, row.height));
    req(icon.layer == HudImage::Layer::Icon);
    xPositions.insert(at.x);
  }
  for (int i = 0; i < count; ++i)
    req(xPositions.contains(row.x + i * (width + kIconGap)));
}

engine::EntityId checkPlate(const engine::Scene &scene, Image image, Rect rect) {
  const auto ids = imagesWith(scene, image);
  req(ids.size() == 1);
  const auto id = *ids.begin();
  const auto &plate = *scene.get<HudImage>(id);
  req(scene.transform(id).position == glm::vec2(rect.x, rect.y));
  req(plate.size == glm::vec2(rect.width, rect.height));
  req(plate.layer == HudImage::Layer::Plate);
  return id;
}

engine::EntityId findText(const engine::Scene &scene, const char *value) {
  for (const auto &[id, text] : scene.texts())
    if (text.val == value)
      return id;
  throw std::runtime_error(std::string("UI HUD: missing text ") + value);
}
} // namespace

int main() {
  return test::run([] {
    UiSet ui;
    for (std::size_t i = 0; i < ui.textures.size(); ++i)
      ui.textures[i] = engine::TextureId(i);

    auto config = quietConfig();
    config.extraLifeScore = 10;
    Harness h(config);
    const auto gameShapes = h.scene.shapes().size();
    h.world.attachHud(h.scene, 0, ui);
    const auto initialCount = h.scene.transforms().size();
    req(imagesWith(h.scene, Image::Banner).empty());
    req(h.scene.shapes().size() == gameShapes);
    req(h.scene.all<HudImage>().size() == 20); // 8 plates, 6 keycaps, 6 inventory icons
    const std::array plates{std::pair{Image::Title, kTitle}, std::pair{Image::Score, kScore},
                            std::pair{Image::HiScore, kHiScore}, std::pair{Image::Wave, kWave},
                            std::pair{Image::Lives, kLives}, std::pair{Image::Bombs, kBombs},
                            std::pair{Image::Allocation, kAllocation},
                            std::pair{Image::Controls, kControls}};
    std::array<engine::EntityId, plates.size()> plateIds{};
    for (std::size_t i = 0; i < plates.size(); ++i)
      plateIds[i] = checkPlate(h.scene, plates[i].first, plates[i].second);
    for (const auto &key : kLegendKeys) {
      bool found = false;
      for (const auto id : imagesWith(h.scene, key.image)) {
        const auto &icon = *h.scene.get<HudImage>(id);
        req(icon.size == glm::vec2(key.rect.width, key.rect.height));
        req(icon.layer == HudImage::Layer::Icon);
        if (h.scene.transform(id).position == glm::vec2(key.rect.x, key.rect.y))
          found = true;
      }
      req(found);
    }
    for (const auto &[id, image] : h.scene.all<HudImage>())
      req(h.scene.getCollider(id) == nullptr);
    req(h.scene.texts().size() == 13);
    req(h.scene.transform(findText(h.scene, "STATUS: PLAY")).position ==
        glm::vec2(kStatusText.x, kStatusText.y));
    const auto &legend = legendLines();
    for (std::size_t i = 0; i < legend.size(); ++i) {
      const auto id = findText(h.scene, legend[i].c_str());
      req(h.scene.transform(id).position == glm::vec2(kLegendText[i].x, kLegendText[i].y));
    }
    findText(h.scene, "LIVES");
    findText(h.scene, "BOMBS");
    checkIconRow(h.scene, Image::LifeIcon, 3, kLifeRow, kLifeIconWidth);
    checkIconRow(h.scene, Image::BombIcon, 3, kBombRow, kBombIconWidth);

    const auto chord = K(SC::SDL_SCANCODE_LEFT, SC::SDL_SCANCODE_RIGHT);
    for (int restart = 0; restart < 3; ++restart) {
      h.world.events().raise(AlienKilled{{}, h.world.alienAt(4, 0)->entity}, h.tick);
      h.idle(1);
      req(h.world.status().lives == 4 && h.world.status().score == 10);
      checkIconRow(h.scene, Image::LifeIcon, 4, kLifeRow, kLifeIconWidth);
      h.step(chord);
      req(h.world.status().bombsLeft == 2);
      checkIconRow(h.scene, Image::BombIcon, 2, kBombRow, kBombIconWidth);
      h.step(K(SC::SDL_SCANCODE_R));
      h.idle(2);
      req(h.world.status().round == restart + 1);
      req(h.world.status().lives == 3 && h.world.status().bombsLeft == 3);
      checkIconRow(h.scene, Image::LifeIcon, 3, kLifeRow, kLifeIconWidth);
      checkIconRow(h.scene, Image::BombIcon, 3, kBombRow, kBombIconWidth);
      req(h.scene.transforms().size() == initialCount);
      req(h.scene.all<HudImage>().size() == 20);
      for (std::size_t i = 0; i < plates.size(); ++i)
        req(checkPlate(h.scene, plates[i].first, plates[i].second) == plateIds[i]);
    }
    for (int lives = 2; lives >= 0; --lives) {
      h.world.events().raise(PlayerHit{{}, h.world.status().round}, h.tick);
      h.idle(125);
      req(h.world.status().lives == lives);
      checkIconRow(h.scene, Image::LifeIcon, lives, kLifeRow, kLifeIconWidth);
      const auto visiblePlate = lives == 1 ? Image::LivesWarning : Image::Lives;
      const auto hiddenPlate = lives == 1 ? Image::Lives : Image::LivesWarning;
      checkPlate(h.scene, visiblePlate, kLives);
      req(imagesWith(h.scene, hiddenPlate).empty());
      if (lives > 0)
        req(imagesWith(h.scene, Image::Banner).empty());
    }
    req(h.world.status().state == RoundState::Lost);
    const auto panels = imagesWith(h.scene, Image::Banner);
    req(panels.size() == 1);
    const auto panel = *panels.begin();
    req(h.scene.transform(panel).position == glm::vec2(kBanner.x, kBanner.y));
    req(h.scene.get<HudImage>(panel)->size == glm::vec2(kBanner.width, kBanner.height));
    req(h.scene.getCollider(panel) == nullptr);
    const auto title = findText(h.scene, "GAME OVER");
    const auto hint = findText(h.scene, "PRESS R TO TRY AGAIN");
    req(h.scene.transform(title).position == bannerPosition("GAME OVER", kBannerTitleY));
    req(h.scene.transform(hint).position == bannerPosition("PRESS R TO TRY AGAIN", kBannerHintY));
    h.idle(2);
    req(imagesWith(h.scene, Image::Banner) == panels);
    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(2);
    req(h.world.status().state == RoundState::Playing);
    req(imagesWith(h.scene, Image::Banner).empty());
    req(!h.scene.hasEntity(panel));
    req(h.scene.getText(title) == nullptr && h.scene.getText(hint) == nullptr);
    req(h.scene.transforms().size() == initialCount);

    Harness plain(quietConfig());
    const auto before = plain.scene.transforms().size();
    plain.world.attachHud(plain.scene, 0, UiSet{});
    req(plain.scene.transforms().size() == before + 16); // original text and reserved text IDs
    req(plain.scene.all<HudImage>().empty() && plain.scene.texts().size() == 13);
    req(plain.scene.transform(findText(plain.scene, "SCORE 0000")).position == glm::vec2(64, 64));
    req(plain.scene.transform(findText(plain.scene, "LEFT RIGHT  MOVE")).position == glm::vec2(64, 800));
    findText(plain.scene, "LIVES 3");
    findText(plain.scene, "BOMBS 3");
    plain.world.events().raise(RoundEnded{{}, RoundState::Lost, plain.world.status().round}, plain.tick);
    plain.idle(1);
    req(plain.scene.all<HudImage>().empty());
    const auto plainTitle = findText(plain.scene, "GAME OVER");
    const auto plainHint = findText(plain.scene, "PRESS R TO TRY AGAIN");
    req(plain.scene.transform(plainTitle).position == bannerPosition("GAME OVER", 620));
    req(plain.scene.transform(plainHint).position == bannerPosition("PRESS R TO TRY AGAIN", 680));

    UiSet partial;
    partial.textures[static_cast<std::size_t>(Image::Lives)] = texture(Image::Lives);
    Harness missingIcons(quietConfig());
    missingIcons.world.attachHud(missingIcons.scene, 0, partial);
    req(missingIcons.scene.all<HudImage>().size() == 1);
    checkPlate(missingIcons.scene, Image::Lives, kLives);
    findText(missingIcons.scene, "LIVES 3");
    findText(missingIcons.scene, "BOMBS 3");
  });
}
