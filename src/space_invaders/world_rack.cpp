#include <space_invaders/world.hpp>

#include "spawn_registration.hpp"

#include <space_invaders/arcade_rules.hpp>
#include <space_invaders/rules.hpp>

#include <engine/log.hpp>

#include <algorithm>
#include <limits>

namespace invaders {

void InvadersWorld::updateRack(engine::Scene &scene, std::int64_t tick) {
  if (alienList_.empty() || tick < nextRackTick_ ||
      (cfg_.rackPausesForAlienBlast && tick < rackPauseUntil_))
    return;
  float leftmost = std::numeric_limits<float>::max();
  float rightmost = std::numeric_limits<float>::lowest();
  for (const Alien *alien : alienList_) {
    const float x = scene.transform(alien->entity).position.x;
    leftmost = std::min(leftmost, x);
    rightmost = std::max(rightmost, x + cfg_.alienSize.x);
  }
  const float stepX = rackStepXFor(status_.aliveAliens, cfg_);
  const RackMove move = planRackStep(leftmost, rightmost, direction_, stepX, cfg_);
  const glm::vec2 delta{move.dx, move.dy};
  rackRef_ += delta;
  direction_ = move.direction;
  bool invaded = false;
  frameB_ = !frameB_; // the two-frame wiggle: every step shows the other animation frame
  for (const Alien *alien : alienList_) {
    glm::vec2 &position = scene.transform(alien->entity).position;
    position += delta;
    invaded = invaded || position.y + cfg_.alienSize.y >= cfg_.turretStart.y;
    if (engine::Shape *shape = scene.getShape(alien->entity))
      shape->texture = alienTexture(alien->row);
  }
  if (cfg_.rackErasesBunkers)
    eraseCellsUnderRack(scene);
  nextRackTick_ = tick + rackStepInterval(status_.aliveAliens);
  if (invaded)
    events_.raise(RoundEnded{{}, RoundState::Lost, status_.round}, tick);
}

void InvadersWorld::updateAlienFire(engine::Scene &scene, std::int64_t tick) {
  if (!cfg_.alienFireEnabled || alienList_.empty() || tick < fireHoldUntil_)
    return;
  // The count limit holds in heap mode too, where full() is never true.
  if (enemyShots_.size() >= cfg_.maxAlienBullets || enemyBullets_.full())
    return;

  const auto scheduledKind = shotKindForTick(tick - waveStartTick_, cfg_);
  if (!scheduledKind)
    return;
  const ShotKind kind = *scheduledKind;
  if (kind == ShotKind::Plunger && status_.aliveAliens <= 1)
    return;
  if (kind == ShotKind::Squiggly && saucerActive())
    return;
  std::vector<int> otherLiveSteps;
  for (const Bullet *shot : enemyShots_) {
    if (shot->kind == kind)
      return;
    otherLiveSteps.push_back(shotSteps(shot->firedTick, tick, cfg_));
  }
  if (!reloadAllows(otherLiveSteps, reloadRateForScore(status_.score, cfg_)))
    return;

  int column = -1;
  ColumnCursor *cursor = nullptr;
  switch (kind) {
  case ShotKind::Rolling: {
    const float turretCentre = scene.transform(turret_).position.x + cfg_.turretSize.x / 2;
    const float rackLeft = rackRef_.x - (cfg_.cellPitch - cfg_.alienSize.x) / 2;
    column = columnUnder(turretCentre, rackLeft, cfg_);
    break;
  }
  case ShotKind::Plunger:
    cursor = &plungerCursor_;
    break;
  case ShotKind::Squiggly:
    cursor = &squigglyCursor_;
    break;
  }

  ColumnCursor next{};
  if (cursor) {
    next = *cursor;
    column = nextTableColumn(next, cfg_);
  }
  const Alien *shooter = nullptr;
  for (const Alien *alien : alienList_)
    if (alien->column == column && (!shooter || alien->row > shooter->row))
      shooter = alien;
  if (cursor && (shooter || cfg_.advanceShotColumnOnMiss))
    *cursor = next;
  if (!shooter)
    return;

  const glm::vec2 position = scene.transform(shooter->entity).position;
  detail::spawnRegistered(scene, enemyBullets_, enemyShots_, bulletByEntity_,
                          Bullet{BulletOwner::Alien, 0, kind, column, tick},
                          [&](engine::EntityId entity) {
    scene.transform(entity).position = {position.x + (cfg_.alienSize.x - cfg_.alienBulletSize.x) / 2,
                                        position.y + cfg_.alienSize.y + 1.f};
    scene.addRigidBody(
        entity, engine::RigidBody{{0.f, alienBulletSpeedFor(status_.aliveAliens, cfg_)}});
    scene.addShape(
        entity, makeShape(cfg_.alienBulletSize, engine::Color{255, 120, 60, 255}, sprites_.alienBullet));
    scene.addCollider(entity, engine::Collider{cfg_.alienBulletSize});
  });
  engine::log::info("invaders: alien shot column={}", column);
}

} // namespace invaders
