#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "sprites: " #x)

namespace {

// Arbitrary ids: no renderer is needed to check which texture a shape was given.
constexpr engine::TextureId kSquid = 10, kMoth = 11, kCrab = 12, kTurret = 20, kBullet = 30;

SpriteSet testSprites() {
  SpriteSet sprites;
  sprites.alien = {kSquid, kMoth, kCrab};
  sprites.turret = kTurret;
  sprites.alienBullet = kBullet;
  return sprites;
}

bool hasTexture(const engine::Scene &scene, engine::EntityId id, engine::TextureId want) {
  const engine::Shape *shape = scene.getShape(id);
  return shape && shape->texture && *shape->texture == want;
}

bool untextured(const engine::Scene &scene, engine::EntityId id) {
  const engine::Shape *shape = scene.getShape(id);
  return shape && !shape->texture;
}

// Written out by hand (not via spriteBandForRow) so the test cannot repeat a mapping mistake.
engine::TextureId expectedAlienTexture(int row) {
  if (row == 0)
    return kSquid;
  if (row <= 2)
    return kMoth;
  return kCrab;
}

void requireTexturedRack(const Harness &h) {
  req(h.world.aliens().size() == 55);
  for (const Alien *alien : h.world.aliens())
    req(hasTexture(h.scene, alien->entity, expectedAlienTexture(alien->row)));
  req(hasTexture(h.scene, h.world.turret(), kTurret));
}

} // namespace

int main() {
  return test::run([] {
    // No sprites: every shape keeps its solid colour (headless runs and the missing-file fallback).
    {
      Harness h(quietConfig());
      req(h.world.aliens().size() == 55);
      for (const Alien *alien : h.world.aliens())
        req(untextured(h.scene, alien->entity));
      req(untextured(h.scene, h.world.turret()));
    }
    // Sprites: three alien bands (30 / 20+20 / 10+10 points) and the turret, in both modes.
    const SpriteSet sprites = testSprites();
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness h(quietConfig(), mode, 481, &sprites);
      requireTexturedRack(h);
    }
    // The player's bolt stays a solid rectangle.
    {
      Harness h(quietConfig(), AllocationMode::Pool, 481, &sprites);
      req(h.world.tryFirePlayer(h.scene, h.tick));
      const auto bolts = h.world.bulletEntities(BulletOwner::Player);
      req(bolts.size() == 1);
      req(untextured(h.scene, bolts[0]));
    }
    // Alien bullets take the bullet sprite, in both modes.
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Config fire = quietConfig();
      fire.alienFireEnabled = true;
      Harness h(fire, mode, 1234, &sprites);
      for (int i = 0; i < 200 && h.world.alienBulletCount() == 0; ++i)
        h.idle(1);
      const auto shots = h.world.bulletEntities(BulletOwner::Alien);
      req(!shots.empty());
      for (auto id : shots)
        req(hasTexture(h.scene, id, kBullet));
    }
    // A respawned turret has its sprite again.
    {
      Harness h(quietConfig(), AllocationMode::Pool, 481, &sprites);
      h.world.events().raise(PlayerHit{{}, 0}, h.tick);
      h.idle(1);
      req(!h.world.turretAlive());
      h.idle(125);
      req(h.world.turretAlive());
      req(hasTexture(h.scene, h.world.turret(), kTurret));
    }
    // A restart rebuilds the rack and turret with the same sprites.
    {
      Harness h(quietConfig(), AllocationMode::Pool, 481, &sprites);
      h.step(K(SC::SDL_SCANCODE_R));
      h.idle(1);
      req(h.world.status().round == 1);
      requireTexturedRack(h);
    }
  });
}
