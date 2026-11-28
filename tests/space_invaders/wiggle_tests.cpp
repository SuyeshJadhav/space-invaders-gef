#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "wiggle: " #x)

namespace {

// Arbitrary ids: frame A and frame B textures per alien band.
constexpr engine::TextureId kA[3] = {10, 11, 12}, kB[3] = {20, 21, 22};

SpriteSet testSprites() {
  SpriteSet sprites;
  sprites.alien = {kA[0], kA[1], kA[2]};
  sprites.alienB = {kB[0], kB[1], kB[2]};
  return sprites;
}

// 'A' when every living alien shows its band's frame A, 'B' for frame B, '?' for anything else.
char frameOf(const Harness &h) {
  bool allA = true, allB = true;
  for (const Alien *alien : h.world.aliens()) {
    const engine::Shape *shape = h.scene.getShape(alien->entity);
    req(shape != nullptr);
    const std::size_t band = static_cast<std::size_t>(spriteBandForRow(alien->row));
    allA = allA && shape->texture && *shape->texture == kA[band];
    allB = allB && shape->texture && *shape->texture == kB[band];
  }
  return allA ? 'A' : (allB ? 'B' : '?');
}

// Idles until the rack has moved once (the first alien's position changes); returns whether that
// step was an edge drop (its y changed).
bool idleUntilRackMoves(Harness &h) {
  const engine::EntityId probe = h.world.aliens().front()->entity;
  const glm::vec2 before = h.scene.transform(probe).position;
  for (int i = 0; i < 400 && h.scene.transform(probe).position == before; ++i)
    h.idle(1);
  const glm::vec2 after = h.scene.transform(probe).position;
  req(after != before);
  return after.y != before.y;
}

} // namespace

int main() {
  return test::run([] {
    const SpriteSet sprites = testSprites();
    Harness h(quietConfig(), AllocationMode::Pool, 481, &sprites);
    req(h.world.aliens().size() == 55);
    req(frameOf(h) == 'A'); // a new rack starts on frame A
    // 24 steps alternate B, A, B, ... and include at least one edge drop (about 17 sideways
    // steps fit before the first drop), so a frame swap that skipped drop steps would be caught.
    bool sawDrop = false;
    for (int step = 1; step <= 24; ++step) {
      sawDrop = idleUntilRackMoves(h) || sawDrop;
      req(frameOf(h) == (step % 2 == 1 ? 'B' : 'A'));
    }
    req(sawDrop);
    req(frameOf(h) == 'A');

    // Killing an alien does not put the survivors out of step with each other.
    const Alien *victim = h.world.aliens().back();
    h.world.events().raise(AlienKilled{{}, victim->entity, KillCause::Shot}, h.tick);
    h.idle(1);
    req(h.world.aliens().size() == 54);
    req(frameOf(h) == 'A');
    idleUntilRackMoves(h);
    req(frameOf(h) == 'B');

    // A restart builds a fresh rack on frame A, whatever frame the old rack was on.
    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(1);
    req(h.world.status().round == 1);
    req(h.world.aliens().size() == 55);
    req(frameOf(h) == 'A');

    // Without a second frame the alien keeps its single texture, never nullopt and never frame B.
    SpriteSet single;
    single.alien = {kA[0], kA[1], kA[2]};
    Harness s(quietConfig(), AllocationMode::Pool, 481, &single);
    idleUntilRackMoves(s);
    req(frameOf(s) == 'A');
    // Without any sprites the shapes stay untextured while the rack steps.
    Harness p(quietConfig());
    idleUntilRackMoves(p);
    for (const Alien *alien : p.world.aliens())
      req(!p.scene.getShape(alien->entity)->texture);
  });
}
