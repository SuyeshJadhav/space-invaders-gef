#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <string_view>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "wave cleanup: " #x)

namespace {

engine::EntityId textId(const engine::Scene &scene, std::string_view label) {
  for (const auto &[id, text] : scene.texts())
    if (text.val == label)
      return id;
  return 0;
}

void clearActiveWaveEffects(AllocationMode mode) {
  auto config = fastSaucerConfig();
  config.waveDelayTicks = 1;
  config.maxEffects = 1;
  config.alienBlastTicks = 90;
  Harness h(config, mode);
  h.world.attachHud(h.scene, 0);
  h.idle(65);
  const auto ship = h.world.saucer();
  req(ship != 0);
  h.world.events().raise(SaucerHit{{}, ship, 100, h.world.status().round}, h.tick);

  const auto firstAlien = h.world.alienAt(0, 0)->entity;
  const auto position = h.scene.transform(firstAlien).position;
  for (const Alien *alien : h.world.aliens())
    h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
  h.idle(1);
  const auto prize = textId(h.scene, "100");
  req(prize != 0 && !h.scene.hasEntity(ship));
  req(h.world.status().wave == 1 && h.world.status().aliveAliens == 0);
  engine::EntityId blast = 0;
  for (const auto &[id, shape] : h.scene.shapes())
    if (shape.size == config.alienSize && h.scene.transform(id).position == position &&
        !h.scene.getCollider(id))
      blast = id;
  req(blast != 0 && h.world.effectAllocator().size() == 1);

  h.idle(1);
  req(h.world.status().wave == 2 && h.world.status().aliveAliens == 55);
  req(h.scene.getText(prize) == nullptr);
  req(h.world.effectCount() == 0 && h.world.effectAllocator().size() == 0);
  req(!h.scene.hasEntity(blast));
  req(textId(h.scene, "WAVE 2") != 0 && textId(h.scene, "SCORE 1090") != 0);

  h.idle(54);
  req(h.world.rackReference() == glm::vec2(584.f, 284.f));
  h.idle(1);
  req(h.world.rackReference() == glm::vec2(584.f, 316.f));

  h.world.events().raise(AlienKilled{{}, h.world.alienAt(4, 0)->entity}, h.tick);
  h.idle(1);
  req(h.world.effectCount() == 1 && h.world.status().score == 1100);
}

} // namespace

int main() {
  return test::run([] {
    clearActiveWaveEffects(AllocationMode::Pool);
    clearActiveWaveEffects(AllocationMode::Heap);
  });
}
