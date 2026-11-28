#pragma once

#include <space_invaders/sprites.hpp>
#include <space_invaders/world.hpp>

#include <engine/entity.hpp>
#include <engine/keyboardState.hpp>

#include <cstdint>
#include <initializer_list>

namespace invaders_test {

namespace SC = engine::SC;

/** A keyboard with exactly these keys down. */
template <class... Keys> engine::KeyboardState K(Keys... keys) {
  engine::KeyboardState state;
  (state.setKey(keys, true), ...);
  return state;
}

inline invaders::Config quietConfig() {
  invaders::Config config;
  config.alienFireEnabled = false;
  return config;
}

inline invaders::Config arcadeFireConfig() {
  auto config = quietConfig();
  config.alienFireEnabled = true;
  config.bunkerCount = 0;
  return config;
}

inline invaders::Config fastSaucerConfig() {
  auto config = quietConfig();
  config.rackStepX = 1000.f; // Every rack step hits a side and drops.
  config.saucerIntervalTicks = 10;
  return config;
}

/** World + Scene + synthetic keyboard. One step() is one tick at 60 Hz. */
struct Harness {
  engine::Scene scene;
  invaders::InvadersWorld world;
  std::int64_t tick = 0;
  engine::KeyboardState prev;

  explicit Harness(invaders::Config config,
                   invaders::AllocationMode mode = invaders::AllocationMode::Pool,
                   std::uint32_t seed = 481, const invaders::SpriteSet *sprites = nullptr)
      : world(config, mode, seed) {
    if (sprites)
      world.setSprites(*sprites);
    world.start(scene, 0);
  }

  void step(const engine::KeyboardState &now) {
    world.step(scene, now, prev, tick, 1.f / 60.f);
    prev = now;
    ++tick;
  }
  void idle(int n) {
    for (int i = 0; i < n; ++i)
      step(engine::KeyboardState{});
  }
  void hold(std::initializer_list<SC::SDL_Scancode> keys, int n) {
    engine::KeyboardState state;
    for (auto key : keys)
      state.setKey(key, true);
    for (int i = 0; i < n; ++i)
      step(state);
  }
};

} // namespace invaders_test
