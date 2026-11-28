#include <space_invaders/world.hpp>

#include <space_invaders/rules.hpp>

namespace invaders {

void InvadersWorld::startWave(engine::Scene &scene, std::int64_t tick) {
  removeSaucer(scene);
  saucerTimer_ = cfg_.saucerIntervalTicks;
  direction_ = 1;
  spawnRack(scene);
  if (status_.wave == 1 || cfg_.redrawBunkersEachWave) {
    clearBunkers(scene);
    spawnBunkers(scene);
  }
  status_.aliveAliens = static_cast<int>(alienList_.size());
  rackPauseUntil_ = tick;
  waveStartTick_ = tick;
  nextRackTick_ = tick + rackStepInterval(status_.aliveAliens);
  fireHoldUntil_ = tick + cfg_.alienFireStartDelayTicks;
}

void InvadersWorld::onWaveCleared(const WaveCleared &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing || !alienList_.empty())
    return;
  events_.raise(WaveStart{{}, event.round}, events_.now() + cfg_.waveDelayTicks);
}

void InvadersWorld::onWaveStart(engine::Scene &scene, const WaveStart &event) {
  if (event.round != status_.round || status_.state != RoundState::Playing || !alienList_.empty())
    return;
  if (frozen()) {
    waveStartPending_ = true;
    return;
  }
  clearAlienBullets(scene);
  clearEffects(scene);
  clearSaucerScore(scene);
  ++status_.wave;
  startWave(scene, events_.now());
}

} // namespace invaders
