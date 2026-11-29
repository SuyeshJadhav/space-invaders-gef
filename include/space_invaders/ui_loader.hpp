#pragma once

#include <space_invaders/ui.hpp>

#include <engine/renderer.hpp>

#include <filesystem>

namespace invaders {

/** Loads each HUD PNG from directory. Missing and unreadable images warn once and stay empty. */
UiSet loadUi(engine::Renderer &, const std::filesystem::path &directory);

} // namespace invaders
