#pragma once

#include <space_invaders/sprites.hpp>

#include <engine/renderer.hpp>

#include <string>

namespace invaders {

/** Loads the eight game sprites (alien_squid, alien_moth, alien_crab and their second frames
 *  alien_squid_b, alien_moth_b, alien_crab_b, plus turret and alien_bullet, all .png) from
 *  `directory`. A file that cannot be loaded is logged as a warning and left empty,
 *  so the game falls back to its solid-colour rectangle for that object; this never throws. */
SpriteSet loadSprites(engine::Renderer &renderer, const std::string &directory);

} // namespace invaders
