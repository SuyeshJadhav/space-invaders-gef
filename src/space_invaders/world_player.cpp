#include <space_invaders/world.hpp>

#include "spawn_registration.hpp"

#include <engine/log.hpp>

#include <algorithm>

namespace invaders {

void InvadersWorld::onInput(engine::Scene &scene, const engine::events::inputEvent &event) {
  namespace SC = engine::SC;
  switch (event.key) {
  case SC::SDL_SCANCODE_LEFT:
    leftHeld_ = event.pressed;
    break;
  case SC::SDL_SCANCODE_RIGHT:
    rightHeld_ = event.pressed;
    break;
  case SC::SDL_SCANCODE_SPACE:
    if (event.pressed)
      tryFirePlayer(scene, events_.now());
    break;
  case SC::SDL_SCANCODE_R:
    if (event.pressed)
      restartPending_ = true;
    break;
  default:
    break;
  }
}

void InvadersWorld::moveTurret(engine::Scene &scene) {
  if (!turretAlive_)
    return;
  const float direction = (rightHeld_ ? 1.f : 0.f) - (leftHeld_ ? 1.f : 0.f);
  if (direction == 0.f)
    return;
  float &x = scene.transform(turret_).position.x;
  const float lo = cfg_.fieldOrigin.x;
  const float hi = cfg_.fieldOrigin.x + cfg_.fieldSize.x - cfg_.turretSize.x;
  x = std::clamp(x + direction * cfg_.turretStepX, lo, hi);
}

bool InvadersWorld::tryFirePlayer(engine::Scene &scene, std::int64_t) {
  if (status_.state != RoundState::Playing || !turretAlive_)
    return false;
  // The count limit is what holds in heap mode, where full() is never true.
  if (playerShots_.size() >= cfg_.maxPlayerBullets || playerBullets_.full())
    return false;
  const glm::vec2 turretPos = scene.transform(turret_).position;
  detail::spawnRegistered(scene, playerBullets_, playerShots_, bulletByEntity_,
                          Bullet{BulletOwner::Player, 0}, [&](engine::EntityId entity) {
    scene.transform(entity).position = {turretPos.x + (cfg_.turretSize.x - cfg_.playerBulletSize.x) / 2,
                                        cfg_.turretStart.y - cfg_.playerBulletSize.y - 1.f};
    scene.addRigidBody(entity, engine::RigidBody{{0.f, -cfg_.playerBulletSpeed}});
    scene.addShape(entity, engine::Shape{cfg_.playerBulletSize, engine::Color{250, 250, 250, 255}});
    scene.addCollider(entity, engine::Collider{cfg_.playerBulletSize});
  });
  engine::log::info("invaders: shot");
  return true;
}

void InvadersWorld::destroyBullet(engine::Scene &scene, Bullet *bullet) {
  scene.destroyEntity(bullet->entity);
  bulletByEntity_.erase(bullet->entity);
  if (bullet->owner == BulletOwner::Player) {
    playerShots_.erase(std::remove(playerShots_.begin(), playerShots_.end(), bullet),
                       playerShots_.end());
    playerBullets_.destroy(bullet);
    ++playerShotsEnded_;
  } else {
    enemyShots_.erase(std::remove(enemyShots_.begin(), enemyShots_.end(), bullet),
                      enemyShots_.end());
    enemyBullets_.destroy(bullet);
  }
}

void InvadersWorld::despawnBullets(engine::Scene &scene) {
  const float top = cfg_.fieldOrigin.y;
  const float bottom = cfg_.fieldOrigin.y + cfg_.fieldSize.y;
  const std::vector<Bullet *> player = playerShots_;
  for (Bullet *bullet : player)
    if (scene.transform(bullet->entity).position.y + cfg_.playerBulletSize.y < top)
      destroyBullet(scene, bullet);
  const std::vector<Bullet *> enemy = enemyShots_;
  for (Bullet *bullet : enemy)
    if (scene.transform(bullet->entity).position.y > bottom)
      destroyBullet(scene, bullet);
}

} // namespace invaders
