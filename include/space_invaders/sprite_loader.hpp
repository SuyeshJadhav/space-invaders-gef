#pragma once

#include <space_invaders/sprites.hpp>

#include <engine/renderer.hpp>

#include <string>

namespace invaders {

/** Loads the five game sprites (alien_squid, alien_moth, alien_crab, turret, alien_bullet, all
 *  .png) from `directory`. A file that cannot be loaded is logged as a warning and left empty,
 *  so the game falls back to its solid-colour rectangle for that object; this never throws. */
SpriteSet loadSprites(engine::Renderer &renderer, const std::string &directory);

} // namespace invaders
