#include <space_invaders/world.hpp>

#include "spawn_registration.hpp"

#include <space_invaders/arcade_rules.hpp>
#include <space_invaders/rules.hpp>

#include <engine/log.hpp>

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace invaders {

namespace {

template <class T>
engine::memory::objectAllocator<T> makeAllocator(AllocationMode mode, std::size_t capacity) {
  if (mode == AllocationMode::Pool)
    return engine::memory::objectAllocator<T>(capacity);
  return engine::memory::objectAllocator<T>();
}

engine::Color rowColor(int row) {
  if (row == 0)
    return {230, 90, 210, 255};
  if (row <= 2)
    return {90, 200, 240, 255};
  return {240, 230, 90, 255};
}

ColumnCursor makeColumnCursor(const std::array<int, 2> &range, const Config &config) {
  const int lastIndex = static_cast<int>(config.shotColumnTable.size()) - 1;
  const int first = std::clamp(range.front(), 0, lastIndex);
  return {first, first, std::clamp(range.back(), first, lastIndex)};
}

} // namespace

InvadersWorld::InvadersWorld(Config config, AllocationMode mode, std::uint32_t seed)
    : cfg_(config), mode_(mode), rng_(seed),
      aliens_(makeAllocator<Alien>(
          mode, static_cast<std::size_t>(config.rows) * static_cast<std::size_t>(config.columns))),
      playerBullets_(makeAllocator<Bullet>(mode, config.maxPlayerBullets)),
      enemyBullets_(makeAllocator<Bullet>(mode, config.maxAlienBullets)),
      cells_(makeAllocator<BunkerCell>(
          mode, static_cast<std::size_t>(std::max(0, config.bunkerCount)) * bunkerMaskCount())),
      effects_(makeAllocator<Effect>(mode, config.maxEffects)),
      cellGrid_(static_cast<std::size_t>(std::max(0, config.bunkerCount)) * kBunkerRows *
                kBunkerCols),
      plungerCursor_(makeColumnCursor(config.plungerColumnRange, config)),
      squigglyCursor_(makeColumnCursor(config.squigglyColumnRange, config)) {
  events_.subscribe<engine::events::inputEvent>(
      [this](const engine::events::inputEvent &event, engine::Scene &scene) {
        onInput(scene, event);
      });
  events_.subscribe<RoundEnded>(
      [this](const RoundEnded &event, engine::Scene &) { onRoundEnded(event); });
  events_.subscribe<engine::events::collisionEvent>(
      [this](const engine::events::collisionEvent &event, engine::Scene &scene) {
        onCollision(scene, event);
      });
  events_.subscribe<ShotsCrossed>(
      [this](const ShotsCrossed &event, engine::Scene &scene) { onShotsCrossed(scene, event); });
  events_.subscribe<BunkerHit>(
      [this](const BunkerHit &event, engine::Scene &scene) { onBunkerHit(scene, event); });
  events_.subscribe<AlienKilled>(
      [this](const AlienKilled &event, engine::Scene &scene) { onAlienKilled(scene, event); });
  events_.subscribe<SaucerHit>(
      [this](const SaucerHit &event, engine::Scene &scene) { onSaucerHit(scene, event); });
  events_.subscribe<WaveCleared>(
      [this](const WaveCleared &event, engine::Scene &) { onWaveCleared(event); });
  events_.subscribe<WaveStart>(
      [this](const WaveStart &event, engine::Scene &scene) { onWaveStart(scene, event); });
  events_.subscribe<PlayerHit>(
      [this](const PlayerHit &event, engine::Scene &scene) { onPlayerHit(scene, event); });
  events_.subscribe<PlayerRespawn>(
      [this](const PlayerRespawn &event, engine::Scene &scene) { onPlayerRespawn(scene, event); });
  // Left+Right pressed within chordWindowTicks of each other: the smart bomb. Each key
  // still moves the turret on its own.
  bombChord_ = mapper_.addChord({engine::SC::SDL_SCANCODE_LEFT, engine::SC::SDL_SCANCODE_RIGHT},
                                cfg_.chordWindowTicks);
  if (bombChord_ < 0)
    throw std::logic_error("InvadersWorld: the smart-bomb chord was not registered");
  events_.subscribe<engine::events::inputChordEvent>(
      [this](const engine::events::inputChordEvent &event, engine::Scene &scene) {
        onBombChord(scene, event);
      });
}

InvadersWorld::~InvadersWorld() { releaseObjects(); }

void InvadersWorld::releaseObjects() noexcept {
  for (Alien *alien : alienList_)
    aliens_.destroy(alien);
  for (Bullet *bullet : playerShots_)
    playerBullets_.destroy(bullet);
  for (Bullet *bullet : enemyShots_)
    enemyBullets_.destroy(bullet);
  for (auto *&cell : cellGrid_) {
    cells_.destroy(cell);
    cell = nullptr;
  }
  for (Effect *effect : effectList_)
    effects_.destroy(effect);
  effectList_.clear();
  alienList_.clear();
  alienByEntity_.clear();
  playerShots_.clear();
  enemyShots_.clear();
  bulletByEntity_.clear();
}

void InvadersWorld::clear(engine::Scene &scene) {
  for (const Alien *alien : alienList_)
    scene.destroyEntity(alien->entity);
  for (const Bullet *bullet : playerShots_)
    scene.destroyEntity(bullet->entity);
  for (const Bullet *bullet : enemyShots_)
    scene.destroyEntity(bullet->entity);
  clearEffects(scene);
  clearBunkers(scene);
  removeSaucer(scene);
  clearSaucerScore(scene);
  if (turret_ != 0)
    scene.destroyEntity(turret_);
  turret_ = 0;
  turretAlive_ = false;
  releaseObjects();
  status_.aliveAliens = 0;
}

void InvadersWorld::spawnTurret(engine::Scene &scene) {
  turret_ = scene.createEntity();
  scene.transform(turret_).position = cfg_.turretStart;
  scene.addShape(turret_, makeShape(cfg_.turretSize, engine::Color{72, 220, 90, 255}, sprites_.turret));
  scene.addCollider(turret_, engine::Collider{cfg_.turretSize});
  turretAlive_ = true;
}

std::optional<engine::TextureId> InvadersWorld::alienTexture(int row) const {
  const auto band = static_cast<std::size_t>(spriteBandForRow(row));
  if (frameB_ && sprites_.alienB[band])
    return sprites_.alienB[band];
  return sprites_.alien[band];
}

void InvadersWorld::spawnRack(engine::Scene &scene) {
  frameB_ = false; // every new rack starts on frame A
  rackRef_ = cfg_.rackOrigin + glm::vec2{(cfg_.cellPitch - cfg_.alienSize.x) / 2,
                                       waveStartDrop(status_.wave, cfg_)};
  for (int row = 0; row < cfg_.rows; ++row) {
    for (int column = 0; column < cfg_.columns; ++column) {
      if (aliens_.full())
        throw std::logic_error("InvadersWorld: alien pool is full; a restart leaked aliens");
      detail::spawnRegistered(
          scene, aliens_, alienList_, alienByEntity_, Alien{row, column, pointsForRow(row, cfg_), 0},
          [&](engine::EntityId entity) {
            scene.transform(entity).position =
                rackRef_ + glm::vec2{column * cfg_.cellPitch, row * cfg_.cellPitch};
            scene.addShape(entity, makeShape(cfg_.alienSize, rowColor(row), alienTexture(row)));
            scene.addCollider(entity, engine::Collider{cfg_.alienSize});
          });
    }
  }
}

void InvadersWorld::start(engine::Scene &scene, std::int64_t tick) {
  if (turret_ != 0)
    clear(scene);
  restartPending_ = false;
  waveStartPending_ = false;
  finalLifeHitPending_ = false;
  const int hiScore = status_.hiScore;
  status_ = Status{};
  status_.round = nextRound_++;
  status_.hiScore = hiScore;
  status_.lives = cfg_.lives;
  status_.bombsLeft = cfg_.smartBombs;
  lastBombTick_.reset();
  playerShotsEnded_ = 0;
  lastSaucerPrize_ = 0;
  plungerCursor_.index = plungerCursor_.first;
  squigglyCursor_.index = squigglyCursor_.first;
  spawnTurret(scene);
  startWave(scene, tick);
  refreshHud(scene);
}

void InvadersWorld::reset(engine::Scene &scene, std::int64_t tick) {
  // An explicit reset also advances the round if called before the first start.
  nextRound_ = status_.round + 1;
  start(scene, tick);
}

void InvadersWorld::step(engine::Scene &scene, const engine::KeyboardState &now,
                         const engine::KeyboardState &previous, std::int64_t tick, float dt) {
  if (restartPending_)
    reset(scene, tick);
  updateEffects(scene, tick);
  mapper_.raise(events_, now, previous, tick);
  events_.run(scene, tick);
  if (status_.state == RoundState::Playing) {
    moveTurret(scene);
    physics_.step(scene, dt);
    resolveShotContacts(scene, tick, dt);
    despawnBullets(scene);
    if (!frozen()) {
      updateRack(scene, tick);
      // A launch already due gets first use of a newly freed Squiggly slot.
      const bool saucerWaiting = !saucerActive() && saucerTimer_ <= 0;
      if (saucerWaiting)
        updateSaucer(scene);
      updateAlienFire(scene, tick);
      if (!saucerWaiting)
        updateSaucer(scene);
    }
  }
  engine::events::raiseCollisions(events_, physics_, scene, tick);
  events_.run(scene, tick);
  // A scoring collision on the same tick can award a life after the last cannon is hit.
  if (std::exchange(finalLifeHitPending_, false) && status_.state == RoundState::Playing) {
    if (status_.lives <= 0)
      events_.raise(RoundEnded{{}, RoundState::Lost, status_.round}, tick);
    else
      events_.raise(PlayerRespawn{{}, status_.round}, tick + cfg_.respawnDelayTicks);
    events_.run(scene, tick);
  }
  updatePlayerBlowUp(scene, tick);
  refreshHud(scene);
}

void InvadersWorld::attachHud(engine::Scene &scene, engine::FontId font, const UiSet &ui) {
  hud_ = createHud(scene, font, ui);
  refreshHud(scene);
}

void InvadersWorld::refreshHud(engine::Scene &scene) {
  if (!hud_)
    return;
  if (saucerScoreUntil_ && events_.now() >= *saucerScoreUntil_)
    clearSaucerScore(scene);
  updateHud(scene, *hud_, status_, poolUsage());
}

std::vector<const Alien *> InvadersWorld::aliens() const {
  return std::vector<const Alien *>(alienList_.begin(), alienList_.end());
}

const Alien *InvadersWorld::alienAt(int row, int column) const {
  for (const Alien *alien : alienList_)
    if (alien->row == row && alien->column == column)
      return alien;
  return nullptr;
}

std::vector<engine::EntityId> InvadersWorld::bulletEntities(BulletOwner owner) const {
  std::vector<engine::EntityId> ids;
  const auto &list = owner == BulletOwner::Player ? playerShots_ : enemyShots_;
  for (const Bullet *bullet : list)
    ids.push_back(bullet->entity);
  return ids;
}

std::vector<AlienShotInfo> InvadersWorld::alienShots() const {
  std::vector<AlienShotInfo> shots;
  shots.reserve(enemyShots_.size());
  for (const Bullet *bullet : enemyShots_)
    shots.push_back({bullet->kind, bullet->column, bullet->firedTick, bullet->entity});
  return shots;
}

PoolUsage InvadersWorld::poolUsage() const noexcept {
  return PoolUsage{aliens_.pooled(),
                   aliens_.size(),
                   aliens_.capacity(),
                   playerBullets_.size(),
                   playerBullets_.capacity(),
                   enemyBullets_.size(),
                   enemyBullets_.capacity(),
                   cells_.size(),
                   cells_.capacity(),
                   effects_.size(),
                   effects_.capacity()};
}

} // namespace invaders
