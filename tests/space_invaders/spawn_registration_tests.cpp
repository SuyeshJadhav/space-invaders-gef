#include "invaders_harness.hpp"
#include "spawn_registration.hpp"
#include "test_support.hpp"

#include <new>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "spawn registration: " #x)

namespace {

template <class Allocator, class Spawn>
void checkRollback(const engine::Scene &scene, const Allocator &allocator, int registration,
                   Spawn spawn) {
  const auto liveBefore = allocator.size();
  const auto entitiesBefore = scene.transforms().size();
  detail::registrationsUntilFailure = registration;
  bool threw = false;
  try {
    spawn();
  } catch (const std::bad_alloc &) {
    threw = true;
  }
  const bool reachedRegistration = detail::registrationsUntilFailure == 0;
  detail::registrationsUntilFailure = 0;
  req(threw && reachedRegistration);
  req(allocator.size() == liveBefore);
  req(scene.transforms().size() == entitiesBefore);
}

void checkAlien(AllocationMode mode, int registration) {
  auto config = quietConfig();
  config.rows = 1;
  config.columns = 1;
  config.bunkerCount = 0;
  config.maxEffects = 0;
  Harness h(config, mode);
  auto &events = h.world.events();
  events.raise(AlienKilled{{}, h.world.alienAt(0, 0)->entity}, 0);
  events.run(h.scene, 0);
  req(h.world.aliens().empty());

  checkRollback(h.scene, h.world.alienAllocator(), registration,
                [&] { events.run(h.scene, config.waveDelayTicks); });
  req(h.world.aliens().empty());
}

void checkPlayerBullet(AllocationMode mode, int registration) {
  Harness h(quietConfig(), mode);
  checkRollback(h.scene, h.world.playerBulletAllocator(), registration,
                [&] { h.world.tryFirePlayer(h.scene, h.tick); });
  req(h.world.playerBulletCount() == 0);
  req(h.world.tryFirePlayer(h.scene, h.tick));
}

void checkAlienBullet(AllocationMode mode, int registration) {
  const auto config = arcadeFireConfig();
  Harness h(config, mode);
  h.idle(config.alienFireStartDelayTicks);
  req(h.world.alienBulletCount() == 0);
  checkRollback(h.scene, h.world.alienBulletAllocator(), registration, [&] { h.idle(1); });
  req(h.world.alienBulletCount() == 0);
}

} // namespace

int main() {
  return test::run([] {
    for (auto mode : {AllocationMode::Pool, AllocationMode::Heap}) {
      for (const int registration : {2, 1}) {
        checkAlien(mode, registration);
        checkPlayerBullet(mode, registration);
        checkAlienBullet(mode, registration);
      }
    }
  });
}
