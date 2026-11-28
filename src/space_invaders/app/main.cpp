#include <space_invaders/app/invaders_app.hpp>
#include <space_invaders/options.hpp>

#include <engine/log.hpp>

#include <exception>

int main(int argc, char **argv) {
  try {
    engine::log::init();
    const invaders::Options options = invaders::parseOptions(argc, argv);
    if (options.help) {
      engine::log::info("Usage: space_invaders [--heap] [--seed N] [--help]");
      engine::log::info("Left/Right move, Space fires, Left+Right together is the smart bomb, "
                        "R restarts. --heap runs every object from the heap instead of pools.");
      return 0;
    }
    invaders::InvadersApp app(options);
    app.run();
  } catch (const std::exception &error) {
    engine::log::error("Space Invaders: {}", error.what());
    return 1;
  }
  return 0;
}
