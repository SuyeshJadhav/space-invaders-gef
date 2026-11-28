#include "invaders_harness.hpp"
#include "test_support.hpp"

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "wiggle: " #x)

namespace {

int flippedCount(const Harness &h) {
  int flipped = 0;
  for (const Alien *alien : h.world.aliens()) {
    const engine::Shape *shape = h.scene.getShape(alien->entity);
    req(shape != nullptr);
    flipped += shape->flipX ? 1 : 0;
  }
  return flipped;
}

// Idles until the rack has moved (the first alien's position changes) and returns the tick count used.
void idleUntilRackMoves(Harness &h) {
  const engine::EntityId probe = h.world.aliens().front()->entity;
  const glm::vec2 before = h.scene.transform(probe).position;
  for (int i = 0; i < 400 && h.scene.transform(probe).position == before; ++i)
    h.idle(1);
  req(h.scene.transform(probe).position != before);
}

} // namespace

int main() {
  return test::run([] {
    Harness h(quietConfig());
    req(h.world.aliens().size() == 55);
    req(flippedCount(h) == 0); // a new rack starts unflipped
    idleUntilRackMoves(h);     // first rack step
    req(flippedCount(h) == 55);
    idleUntilRackMoves(h);     // second step flips back
    req(flippedCount(h) == 0);
    idleUntilRackMoves(h);
    req(flippedCount(h) == 55);

    // Killing an alien does not put the survivors out of step with each other.
    const Alien *victim = h.world.aliens().back();
    h.world.events().raise(AlienKilled{{}, victim->entity, KillCause::Shot}, h.tick);
    h.idle(1);
    req(h.world.aliens().size() == 54);
    req(flippedCount(h) == 54); // all survivors still flipped
    idleUntilRackMoves(h);
    req(flippedCount(h) == 0);

    // A restart builds a fresh, unflipped rack.
    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(1);
    req(h.world.status().round == 1);
    req(h.world.aliens().size() == 55);
    req(flippedCount(h) == 0);
  });
}
