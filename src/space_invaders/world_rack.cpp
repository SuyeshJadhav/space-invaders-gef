#include <space_invaders/world.hpp>

#include <space_invaders/rules.hpp>

#include <algorithm>
#include <limits>

namespace invaders {

void InvadersWorld::updateRack(engine::Scene &scene, std::int64_t tick) {
  if (alienList_.empty() || tick < nextRackTick_)
    return;
  float leftmost = std::numeric_limits<float>::max();
  float rightmost = std::numeric_limits<float>::lowest();
  for (const Alien *alien : alienList_) {
    const float x = scene.transform(alien->entity).position.x;
    leftmost = std::min(leftmost, x);
    rightmost = std::max(rightmost, x + cfg_.alienSize.x);
  }
  const RackMove move = planRackStep(leftmost, rightmost, direction_, cfg_);
  direction_ = move.direction;
  bool invaded = false;
  for (const Alien *alien : alienList_) {
    glm::vec2 &position = scene.transform(alien->entity).position;
    position += glm::vec2{move.dx, move.dy};
    invaded = invaded || position.y + cfg_.alienSize.y >= cfg_.turretStart.y;
  }
  nextRackTick_ = tick + rackStepInterval(status_.aliveAliens);
  if (invaded)
    events_.raise(RoundEnded{{}, RoundState::Lost, status_.round}, tick);
}

} // namespace invaders
