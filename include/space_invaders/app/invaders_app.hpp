#pragma once

#include <space_invaders/config.hpp>
#include <space_invaders/options.hpp>
#include <space_invaders/world.hpp>

#include <engine/entity.hpp>
#include <engine/inputHandler.hpp>
#include <engine/renderer.hpp>
#include <engine/simulationThread.hpp>
#include <engine/timeline.hpp>
#include <engine/window.hpp>

#include <memory>

namespace invaders {

/** Draws one frame: background, a border just outside the field, every entity, present. */
void renderFrame(engine::Renderer &, const engine::Scene &, const Config &);

class InvadersApp {
public:
  explicit InvadersApp(Options options);
  void run();

private:
  Options options_;
  Config config_;
  // Window must outlive its renderer; members are destroyed in reverse order.
  engine::Window window_;
  engine::Renderer renderer_;
  engine::InputHandler input_;
  engine::Timeline realTime_;
  engine::Timeline gameTime_{realTime_, 60};
  engine::Scene scene_;
  engine::FontId font_{};
  InvadersWorld world_;
  // Stop the worker before destroying anything its callbacks reference: keep this last.
  std::unique_ptr<engine::SimulationThread> simulation_;
};

} // namespace invaders
