#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "effects: " #x)

namespace {

engine::EntityId effectAt(const Harness &h, glm::vec2 position, glm::vec2 size) {
  for (const auto &[id, shape] : h.scene.shapes())
    if (shape.size == size && h.scene.transform(id).position == position &&
        !h.scene.getCollider(id))
      return id;
  return 0;
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      Harness blast(quietConfig(), mode);
      const auto victim = blast.world.alienAt(4, 5)->entity;
      const auto position = blast.scene.transform(victim).position;
      blast.world.events().raise(AlienKilled{{}, victim}, blast.tick);
      blast.idle(1);
      const auto effect = effectAt(blast, position, {48.f, 32.f});
      req(effect != 0 && !blast.scene.hasEntity(victim));
      req(blast.world.effectCount() == 1 && blast.scene.colliders().size() == 55);
      req(blast.scene.getShape(effect)->color.r == 255);
      blast.world.events().raise(RoundEnded{{}, RoundState::Lost, 0}, blast.tick);
      blast.idle(15);
      req(blast.world.status().state == RoundState::Lost && blast.scene.hasEntity(effect));
      blast.idle(1);
      req(blast.world.effectCount() == 0 && !blast.scene.hasEntity(effect));

      Harness capped(quietConfig(), mode);
      for (int col = 0; col < 10; ++col)
        capped.world.events().raise(AlienKilled{{}, capped.world.alienAt(4, col)->entity}, capped.tick);
      capped.idle(1);
      req(capped.world.status().score == 100);
      req(capped.world.effectCount() == 8 && capped.world.effectAllocator().size() == 8);
      req(capped.world.poolUsage().effects == 8);
      capped.world.reset(capped.scene, capped.tick);
      req(capped.world.effectCount() == 0 && capped.world.effectAllocator().size() == 0);
      req(capped.scene.shapes().size() == 352);

      for (auto capacity : {0u, 8u}) {
        auto config = quietConfig();
        config.maxEffects = capacity;
        Harness pause(config, mode);
        pause.idle(50);
        pause.world.events().raise(AlienKilled{{}, pause.world.alienAt(4, 0)->entity}, pause.tick);
        pause.idle(16);
        req(pause.world.rackReference().x == 584.f);
        pause.idle(1);
        req(pause.world.rackReference().x == 592.f);
      }

      auto bunkerConfig = quietConfig();
      bunkerConfig.turretStart.x = 638.f;
      Harness bunker(bunkerConfig, mode);
      bunker.step(K(SC::SDL_SCANCODE_SPACE));
      while (bunker.tick < 10 && bunker.world.playerShotsEnded() == 0)
        bunker.idle(1);
      req(!bunker.world.bunkerCellAlive({0, 7, 2}));
      const auto puff = effectAt(bunker, {654.f, 860.f}, {24.f, 24.f});
      req(puff != 0 && bunker.world.effectCount() == 1);
      req(bunker.world.playerShotsEnded() == 1);
      for (const auto &cell : cellsOverlapping({654.f, 860.f}, {24.f, 24.f}, -1, bunkerConfig))
        req(!bunker.world.bunkerCellAlive(cell));

      Harness shots(arcadeFireConfig(), mode);
      shots.hold({SC::SDL_SCANCODE_LEFT}, 5);
      shots.idle(56);
      const auto rolling = shots.world.alienShots().front();
      req(rolling.kind == ShotKind::Rolling && rolling.column == 5 && rolling.firedTick == 60);
      shots.step(K(SC::SDL_SCANCODE_SPACE));
      while (shots.tick < 92 && shots.world.playerShotsEnded() == 0)
        shots.idle(1);
      req(shots.world.alienAt(4, 5) && shots.world.status().score == 0 && shots.world.turretAlive());
      req(shots.world.playerShotsEnded() == 1 && !shots.scene.hasEntity(rolling.entity));
      req(shots.world.effectCount() == 1);
      const auto shotPuff = effectAt(shots, {938.f, 603.f}, {16.f, 16.f});
      req(shotPuff != 0);
    }
  });
}
