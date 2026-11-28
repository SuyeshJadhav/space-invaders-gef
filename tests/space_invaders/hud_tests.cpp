#include "invaders_harness.hpp"
#include "test_support.hpp"

#include <space_invaders/hud.hpp>
#include <space_invaders/options.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>

using namespace invaders;
using namespace invaders_test;

#define req(x) test::require((x), "hud: " #x)

namespace {
// The text whose value starts with prefix, or "" when there is none.
std::string textWithPrefix(const engine::Scene &scene, const std::string &prefix) {
  for (const auto &[id, text] : scene.texts())
    if (text.val.rfind(prefix, 0) == 0)
      return text.val;
  return "";
}

template <class F> bool throwsInvalid(F f) {
  try {
    f();
  } catch (const std::invalid_argument &) {
    return true;
  }
  return false;
}
} // namespace

int main() {
  return test::run([] {
    req(scoreLabel(0) == "SCORE 0000");
    req(scoreLabel(990) == "SCORE 0990");
    req(scoreLabel(12345) == "SCORE 12345");
    req(livesLabel(3) == "LIVES 3");
    req(bombsLabel(2) == "BOMBS 2");
    req(poolLabel({true, 55, 55, 0, 1, 0, 3}) == "POOL ALIENS 55/55 SHOTS 0/1 ENEMY 0/3");
    req(poolLabel({false, 55, SIZE_MAX, 0, SIZE_MAX, 0, SIZE_MAX}) ==
        "HEAP ALIENS 55 SHOTS 0 ENEMY 0");
    req(statusLabel(RoundState::Playing) == "STATUS: PLAY");
    req(statusLabel(RoundState::Won) == "STATUS: YOU WIN - PRESS R");
    req(statusLabel(RoundState::Lost) == "STATUS: GAME OVER - PRESS R");

    Harness h(quietConfig());
    h.world.attachHud(h.scene, 0);
    req(h.scene.texts().size() == 5);
    req(textWithPrefix(h.scene, "SCORE") == "SCORE 0000");
    req(textWithPrefix(h.scene, "POOL") == "POOL ALIENS 55/55 SHOTS 0/1 ENEMY 0/3");
    h.world.events().raise(AlienKilled{{}, h.world.alienAt(4, 0)->entity}, h.tick);
    h.idle(1);
    req(textWithPrefix(h.scene, "SCORE") == "SCORE 0010");
    req(textWithPrefix(h.scene, "POOL") == "POOL ALIENS 54/55 SHOTS 0/1 ENEMY 0/3");
    h.step(K(SC::SDL_SCANCODE_SPACE));
    req(textWithPrefix(h.scene, "POOL") == "POOL ALIENS 54/55 SHOTS 1/1 ENEMY 0/3");
    h.world.events().raise(PlayerHit{{}, 0}, h.tick);
    h.idle(1);
    req(textWithPrefix(h.scene, "LIVES") == "LIVES 2");
    h.step(K(SC::SDL_SCANCODE_R));
    h.idle(2); // the restart happens at the start of the next step
    req(h.scene.texts().size() == 5); // same HUD entities, none added
    req(textWithPrefix(h.scene, "SCORE") == "SCORE 0000");
    req(textWithPrefix(h.scene, "LIVES") == "LIVES 3");
    req(textWithPrefix(h.scene, "POOL") == "POOL ALIENS 55/55 SHOTS 0/1 ENEMY 0/3");
    req(textWithPrefix(h.scene, "STATUS") == "STATUS: PLAY");
    // a heap-mode world shows HEAP usage
    Harness heap(quietConfig(), AllocationMode::Heap);
    heap.world.attachHud(heap.scene, 0);
    req(textWithPrefix(heap.scene, "HEAP") == "HEAP ALIENS 55 SHOTS 0 ENEMY 0");

    const char *a1[] = {"si"};
    req(parseOptions(1, a1).mode == AllocationMode::Pool && parseOptions(1, a1).seed == 481);
    req(!parseOptions(1, a1).help);
    const char *a2[] = {"si", "--heap"};
    req(parseOptions(2, a2).mode == AllocationMode::Heap);
    const char *a3[] = {"si", "--seed", "42"};
    req(parseOptions(3, a3).seed == 42);
    const char *a4[] = {"si", "--seed"};
    req(throwsInvalid([&] { parseOptions(2, a4); }));
    const char *a5[] = {"si", "--seed", "x"};
    req(throwsInvalid([&] { parseOptions(3, a5); }));
    const char *a6[] = {"si", "--bogus"};
    req(throwsInvalid([&] { parseOptions(2, a6); }));
    const char *a7[] = {"si", "--help"};
    req(parseOptions(2, a7).help);
    const char *a8[] = {"si", "--seed", "-1"};
    req(throwsInvalid([&] { parseOptions(3, a8); }));
    const char *a9[] = {"si", "--heap", "--seed", "7"};
    req(parseOptions(4, a9).mode == AllocationMode::Heap && parseOptions(4, a9).seed == 7);
  });
}
