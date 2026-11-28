#include <space_invaders/world.hpp>

#include <space_invaders/arcade_rules.hpp>
#include <space_invaders/rules.hpp>

#include <engine/log.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace invaders {

void InvadersWorld::resolveShotContacts(engine::Scene &scene, std::int64_t tick, float dt) {
  std::vector<SweptContact> contacts;
  findBunkerHits(scene, dt, contacts);
  findShotCrossings(scene, dt, contacts);
  if (contacts.empty())
    return;
  // Earliest contact wins. Stable ordering gives a shield priority on an exact tie.
  std::ranges::stable_sort(contacts, {}, &SweptContact::first);
  for (const auto &contact : contacts)
    std::visit([&](const auto &event) { events_.raise(event, tick); }, contact.second);
  events_.run(scene, tick); // A shot may be off-screen by the end of this tick.
}

void InvadersWorld::findShotCrossings(engine::Scene &scene, float dt,
                                     std::vector<SweptContact> &contacts) const {
  if (!cfg_.shotCancelsAlienShot)
    return;
  for (const Bullet *player : playerShots_) {
    const auto playerEnd = scene.transform(player->entity).position;
    const float playerTravel = scene.getRigidBody(player->entity)->velocity.y * dt;
    for (const Bullet *alien : enemyShots_) {
      const auto alienEnd = scene.transform(alien->entity).position;
      if (playerEnd.x >= alienEnd.x + cfg_.alienBulletSize.x ||
          alienEnd.x >= playerEnd.x + cfg_.playerBulletSize.x)
        continue;

      // Both shots travel vertically. Sweep the player shot relative to the moving alien shot.
      const float end = playerEnd.y - alienEnd.y;
      const bool overlapAtEnd = end > -cfg_.playerBulletSize.y && end < cfg_.alienBulletSize.y;
      if (overlapAtEnd && std::ranges::none_of(contacts, [&](const SweptContact &contact) {
            const auto *hit = std::get_if<BunkerHit>(&contact.second);
            return hit && (hit->shot == player->entity || hit->shot == alien->entity);
          }))
        continue; // The engine handles endpoint overlaps that do not compete with a bunker hit.
      const float travel = playerTravel - scene.getRigidBody(alien->entity)->velocity.y * dt;
      if (travel == 0.f)
        continue;
      const float start = end - travel;
      const float top = (-cfg_.playerBulletSize.y - start) / travel;
      const float bottom = (cfg_.alienBulletSize.y - start) / travel;
      const float enter = std::max(0.f, std::min(top, bottom));
      const float exit = std::min(1.f, std::max(top, bottom));
      if (enter < exit) {
        const glm::vec2 position{
            playerEnd.x, overlapAtEnd ? playerEnd.y : playerEnd.y - (1.f - enter) * playerTravel};
        contacts.emplace_back(enter, ShotsCrossed{{}, player->entity, alien->entity, position});
      }
    }
  }
}

void InvadersWorld::onShotsCrossed(engine::Scene &scene, const ShotsCrossed &event) {
  if (!cfg_.shotCancelsAlienShot || status_.state != RoundState::Playing)
    return;
  const auto player = bulletByEntity_.find(event.player);
  const auto alien = bulletByEntity_.find(event.alien);
  if (player != bulletByEntity_.end() && player->second->owner == BulletOwner::Player &&
      alien != bulletByEntity_.end() && alien->second->owner == BulletOwner::Alien)
    cancelShots(scene, player->second, alien->second, event.position);
}

void InvadersWorld::cancelShots(engine::Scene &scene, Bullet *player, Bullet *alien,
                              glm::vec2 position) {
  destroyBullet(scene, player);
  destroyBullet(scene, alien);
  spawnEffect(scene, EffectKind::Puff, position, cfg_.shotPuffSize, events_.now());
}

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
    if (cfg_.shotCancelsAlienShot && status_.state == RoundState::Playing && bullet &&
        bullet->owner == BulletOwner::Player) {
      Bullet *enemy = bulletOf(second);
      if (enemy && enemy->owner == BulletOwner::Alien) {
        cancelShots(scene, bullet, enemy, scene.transform(first).position);
        return;
      }
    }
    if (bullet && bullet->owner == BulletOwner::Player && saucerActive() && second == saucer_ &&
        status_.state == RoundState::Playing) {
      const int prize = saucerPrize(playerShotsEnded_, cfg_);
      destroyBullet(scene, bullet);
      events_.raise(SaucerHit{{}, second, prize, status_.round}, events_.now());
      return;
    }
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

void InvadersWorld::onBombChord(engine::Scene &scene,
                                const engine::events::inputChordEvent &event) {
  if (!event.pressed || event.chord != bombChord_)
    return;
  const std::int64_t tick = events_.now();
  if (status_.state != RoundState::Playing || !turretAlive_ || status_.bombsLeft <= 0 ||
      (lastBombTick_ && tick - *lastBombTick_ < cfg_.smartBombCooldownTicks))
    return;
  // The lowest living alien of each column, and the column's centre x.
  std::map<int, const Alien *> lowest;
  for (const Alien *alien : alienList_) {
    auto &slot = lowest[alien->column];
    if (!slot || alien->row > slot->row)
      slot = alien;
  }
  if (lowest.empty())
    return;
  const float turretCentre = scene.transform(turret_).position.x + cfg_.turretSize.x / 2;
  std::vector<std::pair<float, const Alien *>> byDistance; // ties keep the lower column first
  for (const auto &[column, alien] : lowest) {
    const float centre = scene.transform(alien->entity).position.x + cfg_.alienSize.x / 2;
    byDistance.emplace_back(std::abs(centre - turretCentre), alien);
  }
  std::stable_sort(byDistance.begin(), byDistance.end(),
                   [](const auto &a, const auto &b) { return a.first < b.first; });
  const std::size_t kills =
      std::min(byDistance.size(), static_cast<std::size_t>(cfg_.smartBombColumns));
  for (std::size_t i = 0; i < kills; ++i)
    events_.raise(AlienKilled{{}, byDistance[i].second->entity, KillCause::SmartBomb}, tick);
  clearAlienBullets(scene);
  fireHoldUntil_ = tick + cfg_.alienFireStartDelayTicks;
  --status_.bombsLeft;
  lastBombTick_ = tick;
  engine::log::info("invaders: smart bomb kills={} left={}", kills, status_.bombsLeft);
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
  blowUpUntil_ = events_.now() + cfg_.playerBlowUpTicks;
  scene.addShape(turret_,
                 makeShape(cfg_.turretSize, engine::Color{255, 80, 40, 255}, sprites_.playerBlast));
  scene.removeCollider(turret_);
  clearAlienBullets(scene);
  engine::log::info("invaders: player hit lives={}", status_.lives);
  if (status_.lives <= 0)
    finalLifeHitPending_ = true;
  else
    events_.raise(PlayerRespawn{{}, status_.round}, events_.now() + cfg_.respawnDelayTicks);
}

void InvadersWorld::onPlayerRespawn(engine::Scene &scene, const PlayerRespawn &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing || turretAlive_ ||
      turret_ == 0)
    return;
  scene.transform(turret_).position = cfg_.turretStart;
  scene.addShape(turret_, makeShape(cfg_.turretSize, engine::Color{72, 220, 90, 255}, sprites_.turret));
  scene.addCollider(turret_, engine::Collider{cfg_.turretSize});
  turretAlive_ = true;
  nextRackTick_ = events_.now() + rackStepInterval(status_.aliveAliens);
  fireHoldUntil_ = events_.now() + cfg_.alienFireStartDelayTicks;
  if (waveStartPending_) {
    waveStartPending_ = false;
    events_.raise(WaveStart{{}, status_.round}, events_.now());
  }
  engine::log::info("invaders: player respawned lives={}", status_.lives);
}

void InvadersWorld::addScore(int points) {
  status_.score += points;
  status_.hiScore = std::max(status_.hiScore, status_.score);
  if (extraLifeDue(status_.score, status_.extraLifeAwarded, cfg_)) {
    ++status_.lives;
    status_.extraLifeAwarded = true;
  }
}

void InvadersWorld::onAlienKilled(engine::Scene &scene, const AlienKilled &event) {
  const auto it = alienByEntity_.find(event.alien);
  if (it == alienByEntity_.end() || status_.state != RoundState::Playing)
    return; // already dead: one kill, one score
  Alien *alien = it->second;
  const int row = alien->row;
  const int points = alien->points;
  const auto tick = events_.now();
  rackPauseUntil_ = tick + cfg_.alienBlastTicks;
  spawnEffect(scene, EffectKind::AlienBlast, scene.transform(alien->entity).position, cfg_.alienSize,
              tick);
  addScore(points);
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

void InvadersWorld::onRoundEnded(const RoundEnded &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing)
    return;
  status_.state = event.result;
  engine::log::info("invaders: round ended result=lost score={}", status_.score);
}

} // namespace invaders
