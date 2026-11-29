#include <space_invaders/app/invaders_app.hpp>
#include <space_invaders/sprite_loader.hpp>
#include <space_invaders/ui_loader.hpp>

#include <engine/keyboardState.hpp>
#include <engine/log.hpp>

#include <chrono>
#include <exception>
#include <filesystem>
#include <thread>

#ifndef GAME_FONT_PATH
#error "GAME_FONT_PATH must be defined for the Space Invaders app"
#endif
#ifndef INVADERS_ASSET_DIR
#error "INVADERS_ASSET_DIR must be defined for the Space Invaders app"
#endif

namespace invaders {

InvadersApp::InvadersApp(Options options)
    : options_(options), config_(),
      window_("Space Invaders | Left/Right move | Space fire | Left+Right bomb | R restart", 1280,
              720),
      renderer_(window_), world_(config_, options.mode, options.seed) {
  renderer_.setScalingMode(engine::ScalingMode::Proportional);
}

void InvadersApp::run() {
  font_ = renderer_.loadFont(GAME_FONT_PATH, 24.f);
  // Before the simulation thread starts, so the world never sees the set change.
  world_.setSprites(loadSprites(renderer_, INVADERS_ASSET_DIR));
  const auto ui = loadUi(renderer_, std::filesystem::path(INVADERS_ASSET_DIR) / "ui");
  engine::log::info("invaders: ui loaded {}/{}", ui.count(), ui.textures.size());
  engine::log::info("invaders: start mode={} seed={}",
                    options_.mode == AllocationMode::Pool ? "pool" : "heap", options_.seed);
  simulation_ = std::make_unique<engine::SimulationThread>(
      scene_, gameTime_, [this](const engine::TickContext &ctx) {
        world_.step(ctx.scene, ctx.keyboard, ctx.previousKeyboard, ctx.tick, ctx.dt);
      });
  // The world and its HUD are created on the sim thread, where the Scene lives.
  simulation_->post([this, ui](engine::Scene &scene, engine::Timeline &time) {
    world_.attachHud(scene, font_, ui);
    world_.start(scene, time.now());
  });
  simulation_->start();
  using Clock = std::chrono::steady_clock;
  constexpr auto frameInterval = std::chrono::nanoseconds(1'000'000'000 / 60);
  try {
    while (!window_.shouldClose()) {
      const auto frameStart = Clock::now();
      window_.pollEvents();
      simulation_->submitKeyboard(engine::KeyboardState::capture(input_));
      if (auto frame = simulation_->takeRenderFrame())
        scene_ = std::move(frame->scene);
      if (auto failure = simulation_->failure())
        std::rethrow_exception(failure);
      renderFrame(renderer_, scene_, config_);
      std::this_thread::sleep_until(frameStart + frameInterval);
    }
  } catch (...) {
    simulation_->stop();
    throw;
  }
  simulation_->stop();
}

} // namespace invaders
