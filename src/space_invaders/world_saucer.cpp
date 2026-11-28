#include <space_invaders/world.hpp>

#include <algorithm>

namespace invaders {

void InvadersWorld::updateSaucer(engine::Scene &scene) {
  if (!cfg_.saucerEnabled)
    return;
  const bool flying = saucerActive();
  const bool timerEligible = saucerTimerRuns(rackRef_.y, cfg_);
  if (timerEligible && saucerTimer_ > 0 && (!flying || !cfg_.saucerTimerPausesInFlight))
    --saucerTimer_;

  const float left = cfg_.fieldOrigin.x;
  const float right = left + cfg_.fieldSize.x;
  if (flying) {
    auto &x = scene.transform(saucer_).position.x;
    x += saucerDir_ * cfg_.saucerSpeedX;
    if (x < left || x + cfg_.saucerSize.x > right)
      removeSaucer(scene);
    return;
  }
  if (!timerEligible || saucerTimer_ > 0)
    return;
  if (status_.aliveAliens < cfg_.saucerMinAliens) {
    if (cfg_.saucerTimerRearmsBelowMinAliens)
      saucerTimer_ = cfg_.saucerIntervalTicks;
    return;
  }
  if (std::ranges::any_of(enemyShots_, [](const Bullet *bullet) {
        return bullet->kind == ShotKind::Squiggly;
      }))
    return;

  const int direction = saucerDirectionFor(playerShotsEnded_, cfg_);
  const auto entity = scene.createEntity();
  try {
    scene.transform(entity).position = {direction > 0 ? left : right - cfg_.saucerSize.x,
                                        cfg_.saucerY};
    scene.addShape(entity, makeShape(cfg_.saucerSize, {230, 40, 40, 255}, sprites_.saucer));
    scene.addCollider(entity, engine::Collider{cfg_.saucerSize});
  } catch (...) {
    scene.destroyEntity(entity);
    throw;
  }
  saucer_ = entity;
  saucerDir_ = direction;
  saucerTimer_ = cfg_.saucerIntervalTicks;
}

void InvadersWorld::removeSaucer(engine::Scene &scene) noexcept {
  if (saucerActive())
    scene.destroyEntity(saucer_);
  saucer_ = 0;
  saucerDir_ = 0;
}

void InvadersWorld::clearSaucerScore(engine::Scene &scene) {
  if (hud_)
    hideSaucerScore(scene, *hud_);
  saucerScoreUntil_.reset();
}

void InvadersWorld::onSaucerHit(engine::Scene &scene, const SaucerHit &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing || !saucerActive() ||
      event.saucer != saucer_)
    return;
  addScore(event.prize);
  if (hud_) {
    showSaucerScore(scene, *hud_, event.prize, scene.transform(saucer_).position);
    saucerScoreUntil_ = events_.now() + cfg_.saucerScoreShowTicks;
  }
  removeSaucer(scene);
  lastSaucerPrize_ = event.prize;
}

} // namespace invaders
