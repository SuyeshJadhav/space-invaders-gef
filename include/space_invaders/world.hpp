#pragma once

#include <space_invaders/arcade_rules.hpp>
#include <space_invaders/config.hpp>
#include <space_invaders/events.hpp>
#include <space_invaders/hud.hpp>
#include <space_invaders/objects.hpp>
#include <space_invaders/rng.hpp>
#include <space_invaders/sprites.hpp>

#include <engine/entity.hpp>
#include <engine/events/commonEvents.hpp>
#include <engine/events/eventManager.hpp>
#include <engine/keyboardState.hpp>
#include <engine/memory/objectAllocator.hpp>
#include <engine/physics.hpp>

#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace invaders {

/** All Space Invaders rules. Owns the object pools, its own eventManager, an
 *  inputMapper and a zero-gravity PhysicsSystem; it mutates the Scene passed to each call.
 *  Scene storage itself is not pooled.
 *
 *  Sim thread only. Each handler is subscribed once, in the constructor. */
class InvadersWorld {
public:
  InvadersWorld(Config config, AllocationMode mode, std::uint32_t seed);
  ~InvadersWorld();
  InvadersWorld(const InvadersWorld &) = delete;
  InvadersWorld &operator=(const InvadersWorld &) = delete;
  InvadersWorld(InvadersWorld &&) = delete;
  InvadersWorld &operator=(InvadersWorld &&) = delete;

  /** Spawns the turret and the rack and resets score, lives, bombs and state.
   *  Calling again on the same scene starts a new round. */
  void start(engine::Scene &, std::int64_t tick);
  /** clear + next round + start. Safe any number of times. */
  void reset(engine::Scene &, std::int64_t tick);
  /** Destroys every game entity and every pooled object. */
  void clear(engine::Scene &);
  void step(engine::Scene &, const engine::KeyboardState &now,
            const engine::KeyboardState &previous, std::int64_t tick, float dt);
  /** Fires the turret's shot if allowed: Playing, turret alive and fewer than
   *  maxPlayerBullets live (and the pool not full). Returns whether a shot was created. */
  bool tryFirePlayer(engine::Scene &, std::int64_t tick);
  /** Sets the textures used by objects created from now on (call before start(); restarts
   *  reuse them). Without it every object is a solid-colour rectangle. */
  void setSprites(const SpriteSet &sprites) { sprites_ = sprites; }
  /** Creates the HUD text entities. The ids survive clear() and reset(), because the
   *  renderer caches text by EntityId. */
  void attachHud(engine::Scene &, engine::FontId);

  engine::events::eventManager &events() noexcept { return events_; }
  const Status &status() const noexcept { return status_; }
  const Config &config() const noexcept { return cfg_; }
  AllocationMode mode() const noexcept { return mode_; }

  engine::EntityId turret() const noexcept { return turret_; }
  bool turretAlive() const noexcept { return turretAlive_; }
  bool frozen() const noexcept { return cfg_.freezeWhilePlayerDead && !turretAlive_ && turret_ != 0; }
  /** Living aliens sorted by (row, column). */
  std::vector<const Alien *> aliens() const;
  const Alien *alienAt(int row, int column) const;
  std::size_t playerBulletCount() const noexcept { return playerShots_.size(); }
  int playerShotsEnded() const noexcept { return playerShotsEnded_; }
  std::size_t alienBulletCount() const noexcept { return enemyShots_.size(); }
  std::vector<engine::EntityId> bulletEntities(BulletOwner) const;
  /** Live alien shots in firing order. */
  std::vector<AlienShotInfo> alienShots() const;
  int rackDirection() const noexcept { return direction_; }
  /** Top-left of slot (0, 0), even when that slot is empty. */
  glm::vec2 rackReference() const noexcept { return rackRef_; }
  std::size_t bunkerCellCount() const noexcept { return cells_.size(); }
  std::size_t bunkerCellCount(int bunker) const;
  bool bunkerCellAlive(const CellIndex &) const;
  bool saucerActive() const noexcept { return saucer_ != 0; }
  engine::EntityId saucer() const noexcept { return saucer_; }
  int saucerDirection() const noexcept { return saucerDir_; }
  std::int64_t saucerTicksRemaining() const noexcept { return saucerTimer_; }
  int lastSaucerPrize() const noexcept { return lastSaucerPrize_; }
  std::size_t effectCount() const noexcept { return effectList_.size(); }
  PoolUsage poolUsage() const noexcept;

  const engine::memory::objectAllocator<Alien> &alienAllocator() const noexcept {
    return aliens_;
  }
  const engine::memory::objectAllocator<Bullet> &playerBulletAllocator() const noexcept {
    return playerBullets_;
  }
  const engine::memory::objectAllocator<Bullet> &alienBulletAllocator() const noexcept {
    return enemyBullets_;
  }
  const engine::memory::objectAllocator<BunkerCell> &bunkerCellAllocator() const noexcept {
    return cells_;
  }
  const engine::memory::objectAllocator<Effect> &effectAllocator() const noexcept {
    return effects_;
  }

private:
  using SweptContact = std::pair<float, std::variant<BunkerHit, ShotsCrossed>>;

  void releaseObjects() noexcept;
  void spawnTurret(engine::Scene &);
  void spawnRack(engine::Scene &);
  void spawnBunkers(engine::Scene &);
  void clearBunkers(engine::Scene &) noexcept;
  void destroyCell(engine::Scene &, const CellIndex &) noexcept;
  void findBunkerHits(engine::Scene &, float dt, std::vector<SweptContact> &) const;
  void onBunkerHit(engine::Scene &, const BunkerHit &);
  void eraseCellsUnderRack(engine::Scene &);
  void startWave(engine::Scene &, std::int64_t tick);
  void onInput(engine::Scene &, const engine::events::inputEvent &);
  void moveTurret(engine::Scene &);
  void resolveShotContacts(engine::Scene &, std::int64_t tick, float dt);
  void findShotCrossings(engine::Scene &, float dt, std::vector<SweptContact> &) const;
  void onShotsCrossed(engine::Scene &, const ShotsCrossed &);
  void cancelShots(engine::Scene &, Bullet *player, Bullet *alien, glm::vec2 position);
  void despawnBullets(engine::Scene &);
  void destroyBullet(engine::Scene &, Bullet *);
  void spawnEffect(engine::Scene &, EffectKind, glm::vec2 position, glm::vec2 size,
                   std::int64_t tick);
  void clearEffects(engine::Scene &);
  void updateEffects(engine::Scene &, std::int64_t tick);
  void updatePlayerBlowUp(engine::Scene &, std::int64_t tick);
  void updateRack(engine::Scene &, std::int64_t tick);
  void onRoundEnded(const RoundEnded &);
  void onCollision(engine::Scene &, const engine::events::collisionEvent &);
  void onAlienKilled(engine::Scene &, const AlienKilled &);
  void addScore(int points);
  void onWaveCleared(const WaveCleared &);
  void onWaveStart(engine::Scene &, const WaveStart &);
  void onPlayerHit(engine::Scene &, const PlayerHit &);
  void onPlayerRespawn(engine::Scene &, const PlayerRespawn &);
  void updateAlienFire(engine::Scene &, std::int64_t tick);
  void clearAlienBullets(engine::Scene &);
  void updateSaucer(engine::Scene &);
  void removeSaucer(engine::Scene &) noexcept;
  void clearSaucerScore(engine::Scene &);
  void onSaucerHit(engine::Scene &, const SaucerHit &);
  void onBombChord(engine::Scene &, const engine::events::inputChordEvent &);
  void refreshHud(engine::Scene &);
  /** The texture for an alien of `row` on the current animation frame. */
  std::optional<engine::TextureId> alienTexture(int row) const;

  Config cfg_;
  AllocationMode mode_;
  SpriteSet sprites_;
  bool frameB_ = false; // which alien animation frame the rack shows; flips on every rack step
  Rng rng_;
  engine::events::eventManager events_;
  engine::events::inputMapper mapper_;
  engine::PhysicsSystem physics_{0.f};

  // Allocators come before the containers that hold pointers into them.
  engine::memory::objectAllocator<Alien> aliens_;
  engine::memory::objectAllocator<Bullet> playerBullets_;
  engine::memory::objectAllocator<Bullet> enemyBullets_;
  engine::memory::objectAllocator<BunkerCell> cells_;
  engine::memory::objectAllocator<Effect> effects_;
  std::vector<Alien *> alienList_;
  std::unordered_map<engine::EntityId, Alien *> alienByEntity_;
  std::vector<Bullet *> playerShots_;
  std::vector<Bullet *> enemyShots_;
  std::unordered_map<engine::EntityId, Bullet *> bulletByEntity_;
  std::vector<BunkerCell *> cellGrid_;
  std::vector<Effect *> effectList_;

  Status status_;
  engine::EntityId turret_ = 0;
  bool turretAlive_ = false;
  bool finalLifeHitPending_ = false;
  std::int64_t blowUpUntil_ = 0;
  int playerShotsEnded_ = 0;
  int direction_ = 1;
  glm::vec2 rackRef_{};
  std::int64_t nextRackTick_ = 0;
  std::int64_t rackPauseUntil_ = 0;
  std::int64_t fireHoldUntil_ = 0;
  bool waveStartPending_ = false;
  engine::EntityId saucer_ = 0;
  int saucerDir_ = 0;
  std::int64_t saucerTimer_ = 0;
  int lastSaucerPrize_ = 0;
  std::optional<std::int64_t> saucerScoreUntil_;
  ColumnCursor plungerCursor_{0, 0, 15};
  ColumnCursor squigglyCursor_{6, 6, 20};
  int bombChord_ = -1;
  std::int64_t lastBombTick_ = std::numeric_limits<std::int64_t>::min() / 2;
  bool leftHeld_ = false;
  bool rightHeld_ = false;
  bool restartPending_ = false;
  std::optional<HudIds> hud_;
};

} // namespace invaders
