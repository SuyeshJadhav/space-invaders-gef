#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "last life bonus: " #x)

namespace {

enum class KillOrder { BeforeHit, AfterHit, AfterPhysics };

void bonusSavesRound(AllocationMode mode, KillOrder order) {
  auto config = quietConfig();
  config.lives = 1;
  config.bunkerCount = 0;
  config.waveDelayTicks = 1;
  Harness h(config, mode);
  for (const auto *alien : h.world.aliens())
    h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
  h.idle(2);
  req(h.world.status().score == 990 && h.world.status().wave == 2);

  for (const auto *alien : h.world.aliens()) {
    if (alien->row == 0 || (alien->row == 1 && alien->column < 8) ||
        (alien->row == 4 && alien->column == 0))
      h.world.events().raise(AlienKilled{{}, alien->entity}, h.tick);
  }
  h.idle(1);
  req(h.world.status().score == 1490 && h.world.status().lives == 1);
  const auto target = h.world.alienAt(4, 5)->entity;
  const AlienKilled kill{{}, target};
  if (order == KillOrder::BeforeHit)
    h.world.events().raise(kill, h.tick);
  h.world.events().raise(PlayerHit{{}, h.world.status().round}, h.tick);
  if (order == KillOrder::AfterHit)
    h.world.events().raise(kill, h.tick);
  if (order == KillOrder::AfterPhysics) {
    req(h.world.tryFirePlayer(h.scene, h.tick));
    const auto shot = h.world.bulletEntities(BulletOwner::Player).front();
    h.scene.transform(shot).position = h.scene.transform(target).position + glm::vec2{12, 32};
  }

  const auto respawnTick = h.tick + config.respawnDelayTicks;
  h.idle(1);
  req(h.world.status().state == RoundState::Playing);
  req(h.world.status().score == 1500 && h.world.status().hiScore == 1500);
  req(h.world.status().lives == 1 && h.world.status().extraLifeAwarded);
  req(h.world.frozen() && !h.scene.getCollider(h.world.turret()));
  req(!h.scene.hasEntity(target));
  h.idle(static_cast<int>(respawnTick - h.tick));
  req(h.world.frozen() && h.world.status().state == RoundState::Playing);
  h.idle(1);
  req(h.world.turretAlive() && h.scene.getCollider(h.world.turret()));
  req(h.scene.transform(h.world.turret()).position == config.turretStart);
  req(h.world.status().state == RoundState::Playing && h.world.status().lives == 1);

  h.world.events().raise(PlayerHit{{}, h.world.status().round}, h.tick);
  h.idle(1);
  req(h.world.status().state == RoundState::Lost && h.world.status().lives == 0);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      bonusSavesRound(mode, KillOrder::AfterHit);
      bonusSavesRound(mode, KillOrder::BeforeHit);
      bonusSavesRound(mode, KillOrder::AfterPhysics);
    }
  });
}
