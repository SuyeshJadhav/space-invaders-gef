#include <space_invaders/world.hpp>

#include <engine/log.hpp>

#include <algorithm>

namespace invaders {

void InvadersWorld::onCollision(engine::Scene &scene, const engine::events::collisionEvent &event) {
  const auto bulletOf = [this](engine::EntityId id) -> Bullet * {
    const auto it = bulletByEntity_.find(id);
    return it == bulletByEntity_.end() ? nullptr : it->second;
  };
  const auto alienOf = [this](engine::EntityId id) -> Alien * {
    const auto it = alienByEntity_.find(id);
    return it == alienByEntity_.end() ? nullptr : it->second;
  };
  // Either order; an id that is no longer in a map (already destroyed this tick) is ignored.
  for (const auto [first, second] : {std::pair{event.a, event.b}, std::pair{event.b, event.a}}) {
    Bullet *bullet = bulletOf(first);
    Alien *alien = alienOf(second);
    if (bullet && bullet->owner == BulletOwner::Player && alien) {
      destroyBullet(scene, bullet); // the bullet is spent before the kill is raised
      events_.raise(AlienKilled{{}, alien->entity, KillCause::Shot}, events_.now());
      return;
    }
    if (alien && turretAlive_ && first == turret_) {
      events_.raise(RoundEnded{{}, RoundState::Lost, status_.round}, events_.now());
      return;
    }
    if (bullet && bullet->owner == BulletOwner::Alien && turretAlive_ && second == turret_) {
      destroyBullet(scene, bullet);
      events_.raise(PlayerHit{{}, status_.round}, events_.now());
      return;
    }
  }
}

void InvadersWorld::clearAlienBullets(engine::Scene &scene) {
  const std::vector<Bullet *> shots = enemyShots_;
  for (Bullet *bullet : shots)
    destroyBullet(scene, bullet);
}

void InvadersWorld::onPlayerHit(engine::Scene &scene, const PlayerHit &event) {
  // Stale (restart), duplicate (two hits in one tick) and post-game hits are ignored.
  if (event.round != status_.round || !turretAlive_ || status_.state != RoundState::Playing)
    return;
  --status_.lives;
  turretAlive_ = false;
  scene.removeShape(turret_);
  scene.removeCollider(turret_);
  clearAlienBullets(scene);
  engine::log::info("invaders: player hit lives={}", status_.lives);
  if (status_.lives <= 0)
    events_.raise(RoundEnded{{}, RoundState::Lost, status_.round}, events_.now());
  else
    events_.raise(PlayerRespawn{{}, status_.round}, events_.now() + cfg_.respawnDelayTicks);
}

void InvadersWorld::onPlayerRespawn(engine::Scene &scene, const PlayerRespawn &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing || turretAlive_ ||
      turret_ == 0)
    return;
  scene.transform(turret_).position = cfg_.turretStart;
  scene.addShape(turret_, engine::Shape{cfg_.turretSize, engine::Color{72, 220, 90, 255}});
  scene.addCollider(turret_, engine::Collider{cfg_.turretSize});
  turretAlive_ = true;
  engine::log::info("invaders: player respawned lives={}", status_.lives);
}

void InvadersWorld::onAlienKilled(engine::Scene &scene, const AlienKilled &event) {
  const auto it = alienByEntity_.find(event.alien);
  if (it == alienByEntity_.end() || status_.state != RoundState::Playing)
    return; // already dead: one kill, one score
  Alien *alien = it->second;
  status_.score += alien->points;
  const int row = alien->row;
  const int points = alien->points;
  scene.destroyEntity(alien->entity);
  alienByEntity_.erase(it);
  alienList_.erase(std::remove(alienList_.begin(), alienList_.end(), alien), alienList_.end());
  aliens_.destroy(alien);
  --status_.aliveAliens;
  engine::log::info("invaders: alien killed row={} points={} score={}", row, points,
                    status_.score);
  if (status_.aliveAliens == 0)
    events_.raise(WaveCleared{{}, status_.round}, events_.now());
}

void InvadersWorld::onWaveCleared(const WaveCleared &event) {
  if (event.round != status_.round)
    return;
  events_.raise(RoundEnded{{}, RoundState::Won, event.round}, events_.now());
}

void InvadersWorld::onRoundEnded(const RoundEnded &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing)
    return;
  status_.state = event.result;
  engine::log::info("invaders: round ended result={} score={}",
                    event.result == RoundState::Won ? "won" : "lost", status_.score);
}

} // namespace invaders
