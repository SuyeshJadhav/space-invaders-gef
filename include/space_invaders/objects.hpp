#pragma once

#include <space_invaders/bunker.hpp>

#include <engine/ids.hpp>

#include <cstddef>
#include <cstdint>

namespace invaders {

enum class AllocationMode { Pool, Heap };
enum class BulletOwner { Player, Alien };
enum class ShotKind { Rolling, Plunger, Squiggly };
enum class EffectKind { AlienBlast, Puff };
enum class RoundState { Playing, Lost };

/** Game state of one alien. The visible parts (position, shape, collider) live in the Scene
 *  under `entity`; the pooled object keeps only rules state. */
struct Alien {
  int row;
  int column;
  int points;
  engine::EntityId entity;
};

struct Bullet {
  BulletOwner owner;
  engine::EntityId entity;
  ShotKind kind = ShotKind::Rolling;
  int column = -1;
  std::int64_t firedTick = 0;
};

struct AlienShotInfo {
  ShotKind kind;
  int column;
  std::int64_t firedTick;
  engine::EntityId entity;
};

struct BunkerCell {
  CellIndex cell;
  engine::EntityId entity;
};

struct Effect {
  EffectKind kind;
  engine::EntityId entity;
  std::int64_t expiresAt;
};

struct Status {
  int score = 0;
  int lives = 3;
  int bombsLeft = 3;
  RoundState state = RoundState::Playing;
  int aliveAliens = 0;
  int round = 0;
  int wave = 1;
  int hiScore = 0;
  bool extraLifeAwarded = false;
};

/** Live objects and capacities (capacity is SIZE_MAX in heap mode). */
struct PoolUsage {
  bool pooled;
  std::size_t aliens, alienCapacity, shots, shotCapacity, enemyShots, enemyCapacity;
  std::size_t cells = 0, cellCapacity = 0, effects = 0, effectCapacity = 0;
};

} // namespace invaders
