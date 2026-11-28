#include <space_invaders/world.hpp>

#include <engine/log.hpp>

namespace invaders {

void InvadersWorld::onRoundEnded(const RoundEnded &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing)
    return;
  status_.state = event.result;
  engine::log::info("invaders: round ended result={} score={}",
                    event.result == RoundState::Won ? "won" : "lost", status_.score);
}

} // namespace invaders
