#pragma once

#include <space_invaders/objects.hpp>

#include <engine/entity.hpp>
#include <engine/renderTypes.hpp>

#include <string>

namespace invaders {

std::string scoreLabel(int score);
std::string livesLabel(int lives);
std::string bombsLabel(int bombs);
std::string poolLabel(const PoolUsage &);
std::string statusLabel(RoundState);

struct HudIds {
  engine::EntityId score, lives, bombs, pools, status;
};

/** Creates the five HUD text entities left of the field (x=64). They have no Collider. */
HudIds createHud(engine::Scene &, engine::FontId);
void updateHud(engine::Scene &, const HudIds &, const Status &, const PoolUsage &);

} // namespace invaders
