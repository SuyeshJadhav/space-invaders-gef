#include <space_invaders/app/invaders_app.hpp>
#include <space_invaders/starfield.hpp>

#include <algorithm>
#include <utility>

namespace invaders {

namespace {
void drawHudImage(engine::Renderer &renderer, const engine::Scene &scene, engine::EntityId id,
                  const HudImage &image) {
  const auto &transform = scene.transform(id);
  renderer.drawTexture(image.texture, transform.position - renderer.camera(),
                       image.size * transform.scale);
}

void drawHudImages(engine::Renderer &renderer, const engine::Scene &scene, HudImage::Layer layer) {
  for (const auto &[id, image] : scene.all<HudImage>())
    if (image.layer == layer)
      drawHudImage(renderer, scene, id, image);
}

void drawWorldAndBanner(engine::Renderer &renderer, engine::Scene &scene) {
  const auto &images = std::as_const(scene).all<HudImage>();
  const auto banner = std::ranges::find_if(images, [](const auto &entry) {
    return entry.second.layer == HudImage::Layer::Banner;
  });
  if (banner == images.end()) {
    renderer.drawEntities(scene);
    return;
  }

  // Set the frame snapshot's texts aside so the panel can go between shapes and text.
  engine::componentTable<engine::Text> texts;
  auto &sceneTexts = scene.all<engine::Text>();
  texts.swap(sceneTexts);
  try {
    renderer.drawEntities(scene);
  } catch (...) {
    texts.swap(sceneTexts);
    throw;
  }
  texts.swap(sceneTexts);
  drawHudImage(renderer, scene, banner->first, banner->second);
  for (const auto &[id, text] : scene.texts())
    renderer.drawText(id, text, scene.transform(id).position - renderer.camera());
}
} // namespace

void renderFrame(engine::Renderer &renderer, engine::Scene &scene, const Config &config) {
  renderer.clear({8, 8, 16, 255});
  // A fixed sky inside the field, drawn first so every entity covers it.
  static const std::vector<Star> stars =
      makeStarfield(7, 70, config.fieldOrigin, config.fieldSize);
  for (const Star &star : stars) {
    const std::uint8_t b = star.brightness;
    renderer.fillRect(star.position, {star.size, star.size}, {b, b, static_cast<std::uint8_t>(b + 25), 255});
  }
  // Four 4 px border bars strictly outside the field, so they overlap no entity.
  const engine::Color border{70, 80, 120, 255};
  const float left = config.fieldOrigin.x, top = config.fieldOrigin.y;
  const float right = left + config.fieldSize.x, bottom = top + config.fieldSize.y;
  renderer.fillRect({left - 4.f, top - 4.f}, {config.fieldSize.x + 8.f, 4.f}, border);
  renderer.fillRect({left - 4.f, bottom}, {config.fieldSize.x + 8.f, 4.f}, border);
  renderer.fillRect({left - 4.f, top}, {4.f, config.fieldSize.y}, border);
  renderer.fillRect({right, top}, {4.f, config.fieldSize.y}, border);
  drawHudImages(renderer, scene, HudImage::Layer::Plate);
  drawHudImages(renderer, scene, HudImage::Layer::Icon);
  drawWorldAndBanner(renderer, scene);
  renderer.present();
}

} // namespace invaders
