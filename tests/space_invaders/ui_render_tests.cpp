#include "test_support.hpp"

#include <space_invaders/app/invaders_app.hpp>

#include <SDL3/SDL.h>

#include <array>
#include <filesystem>
#include <memory>

using namespace invaders;
using namespace invaders::layout;

#define req(x) test::require((x), "UI render: " #x)

namespace {
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
using Rgb = std::array<Uint8, 3>;
constexpr Rgb plateColor{12, 34, 56};
constexpr Rgb iconColor{210, 110, 40};
Surface frame(nullptr, SDL_DestroySurface);

engine::TextureId solidTexture(engine::Renderer &renderer, Rgb color) {
  Surface surface(SDL_CreateSurface(1, 1, SDL_PIXELFORMAT_RGB24), SDL_DestroySurface);
  req(surface != nullptr);
  const auto pixel = SDL_MapSurfaceRGB(surface.get(), color[0], color[1], color[2]);
  req(SDL_FillSurfaceRect(surface.get(), nullptr, pixel));
  const char *file = "invaders-ui-render-fixture.bmp";
  req(SDL_SaveBMP(surface.get(), file));
  const auto texture = renderer.loadTexture(file);
  std::filesystem::remove(file);
  return texture;
}

Rgb pixelAt(int x, int y) {
  Rgb pixel{};
  req(SDL_ReadSurfacePixel(frame.get(), x, y, &pixel[0], &pixel[1], &pixel[2], nullptr));
  return pixel;
}

void checkStatusText() {
  const int plateRight = kWave.x + kWave.width;
  bool visible = false;
  // Start beyond the wave number and inspect both the plate and adjacent field.
  for (int y = kWave.y; y < kWave.y + kWave.height; ++y) {
    for (int x = kWaveText.x + 100; x < plateRight + 320; ++x) {
      const auto [r, g, b] = pixelAt(x, y);
      if (r >= 190 && r == g && g == b) {
        req(x < plateRight);
        visible = true;
      }
    }
  }
  req(visible);
}
} // namespace

extern "C" bool __real_SDL_RenderPresent(SDL_Renderer *renderer);
extern "C" bool __wrap_SDL_RenderPresent(SDL_Renderer *renderer) {
  frame.reset(SDL_RenderReadPixels(renderer, nullptr));
  return __real_SDL_RenderPresent(renderer);
}

int main() {
  return test::run([] {
    engine::Window window("UI render test", 1280, 720);
    engine::Renderer renderer(window);
    engine::Scene scene;
    const auto font = renderer.loadFont(GAME_FONT_PATH, 24.f);
    const auto plate = solidTexture(renderer, plateColor);
    const auto icon = solidTexture(renderer, iconColor);
    UiSet ui;
    for (const auto image : {Image::Wave, Image::Lives, Image::LivesWarning, Image::Bombs})
      ui.textures[static_cast<std::size_t>(image)] = plate;
    for (const auto image : {Image::LifeIcon, Image::BombIcon})
      ui.textures[static_cast<std::size_t>(image)] = icon;
    auto hud = createHud(scene, font, ui);
    Status status{};
    status.lives = 3;
    status.bombsLeft = 3;
    updateHud(scene, hud, status, PoolUsage{});
    renderFrame(renderer, scene, Config{});
    req(frame != nullptr);
    for (const auto row : {kLifeRow, kBombRow}) {
      req(pixelAt(row.x - 1, row.y + row.height / 2) == plateColor);
      req(pixelAt(row.x + 1, row.y + row.height / 2) == iconColor);
    }
    checkStatusText();

    status.state = RoundState::Lost;
    updateHud(scene, hud, status, PoolUsage{});
    frame.reset();
    renderFrame(renderer, scene, Config{});
    req(frame != nullptr);
    checkStatusText();
    frame.reset();
  });
}
