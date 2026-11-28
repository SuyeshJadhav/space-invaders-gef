#include <space_invaders/sprite_loader.hpp>

#include "test_support.hpp"

#include <engine/log.hpp>
#include <engine/renderer.hpp>
#include <engine/window.hpp>

#include <optional>
#include <string>

using namespace invaders;

#define req(x) test::require((x), "optional sprite loader: " #x)

namespace {

struct SpriteFixture {
  const char *directory;
  std::optional<engine::TextureId> SpriteSet::*field;
};

constexpr SpriteFixture fixtures[] = {{"saucer", &SpriteSet::saucer},
                                     {"alien_blast", &SpriteSet::alienBlast},
                                     {"player_blast", &SpriteSet::playerBlast},
                                     {"bunker_cell", &SpriteSet::bunker}};

} // namespace

int main() {
  return test::run([] {
    engine::log::init();
    engine::Window window("optional sprite loader test", 320, 240);
    engine::Renderer renderer(window);
    for (const auto &fixture : fixtures) {
      const std::string directory = std::string(INVADERS_OPTIONAL_FIXTURE_DIR) + '/' + fixture.directory;
      const SpriteSet sprites = loadSprites(renderer, directory);
      const auto texture = sprites.*fixture.field;
      req(texture.has_value());
      for (const auto &other : fixtures)
        if (other.field != fixture.field)
          req(!(sprites.*other.field));
      renderer.drawTexture(*texture, {0.f, 0.f}, {16.f, 16.f});
    }
  });
}
