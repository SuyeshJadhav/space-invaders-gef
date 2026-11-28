#pragma once

#include <space_invaders/objects.hpp>

#include <engine/events/simpleEvent.hpp>
#include <engine/ids.hpp>

namespace invaders {

// Local game events: not networked, so no kType.

enum class KillCause { Shot, SmartBomb };

/** An alien was killed by a shot or by the smart bomb. Handled once per alien. */
struct AlienKilled : engine::events::simpleEvent {
  engine::EntityId alien = 0;
  KillCause cause = KillCause::Shot;
};

/** An alien bullet reached the turret. `round` rejects events from before a restart. */
struct PlayerHit : engine::events::simpleEvent {
  int round = 0;
};

/** The turret comes back after a hit. Delayed event; `round` rejects stale ones. */
struct PlayerRespawn : engine::events::simpleEvent {
  int round = 0;
};

struct WaveCleared : engine::events::simpleEvent {
  int round = 0;
};

/** Starts the next rack after a wave gap. */
struct WaveStart : engine::events::simpleEvent {
  int round = 0;
};

/** A player shot struck the saucer. The prize was read before the shot ended. */
struct SaucerHit : engine::events::simpleEvent {
  engine::EntityId saucer = 0;
  int prize = 0;
  int round = 0;
};

/** Two opposing shots crossed during the physics step. */
struct ShotsCrossed : engine::events::simpleEvent {
  engine::EntityId player = 0;
  engine::EntityId alien = 0;
  glm::vec2 position{};
};

/** A shot reached a bunker cell during the physics step. */
struct BunkerHit : engine::events::simpleEvent {
  engine::EntityId shot = 0;
  CellIndex cell{};
};

struct RoundEnded : engine::events::simpleEvent {
  RoundState result = RoundState::Lost;
  int round = 0;
};

} // namespace invaders
