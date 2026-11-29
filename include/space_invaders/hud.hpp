#pragma once

#include <space_invaders/objects.hpp>
#include <space_invaders/ui.hpp>

#include <engine/entity.hpp>
#include <engine/renderTypes.hpp>

#include <glm/vec2.hpp>

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace invaders {

std::string scoreLabel(int score);
std::string livesLabel(int lives);
std::string bombsLabel(int bombs);
std::string poolLabel(const PoolUsage &);
std::string cellPoolLabel(const PoolUsage &);
std::string hiScoreLabel(int score);
std::string waveLabel(int wave);
std::string saucerScoreLabel(int prize);
std::string statusLabel(RoundState);

/** Average width of one character of the 24 px HUD font in game units (measured from the
 *  running game); only used to centre the banner, which is left-aligned text. */
constexpr float kHudCharWidth = 11.5f;
/** Horizontal centre of the playing field (512 + 896 / 2). */
constexpr float kFieldCentreX = 960.f;

std::string titleLabel();
/** The four controls lines shown at the bottom left. */
const std::array<std::string, 4> &legendLines();
/** The two centred lines shown over the field when a round is over; both empty while playing. */
struct Banner {
  std::string title, hint;
};
Banner bannerLabels(RoundState);
/** Where to place `line` (left-aligned text) at height y so it is centred on the field. */
glm::vec2 bannerPosition(const std::string &line, float y);

/** Visual-only HUD component. The app draws plates before icons. */
struct HudImage {
  enum class Layer { Plate, Icon, Banner };
  engine::TextureId texture;
  glm::vec2 size;
  Layer layer;
};

struct HudIds {
  engine::EntityId score, lives, bombs, pools, status;
  engine::EntityId title, bannerTitle, bannerHint;
  std::array<engine::EntityId, 4> legend;
  engine::EntityId cellPools, hiScore, wave, saucerScore;
  engine::FontId font; // Temporary text components need the font when they are added.
  UiSet ui;
  std::optional<engine::EntityId> livesPlate, bannerPlate;
  std::vector<engine::EntityId> lifeIcons, bombIcons;
};

/** Creates HUD text and any available artwork. HUD entities have no Collider. */
HudIds createHud(engine::Scene &, engine::FontId, const UiSet & = {});
void updateHud(engine::Scene &, HudIds &, const Status &, const PoolUsage &);
void showSaucerScore(engine::Scene &, const HudIds &, int prize, glm::vec2 at);
void hideSaucerScore(engine::Scene &, const HudIds &);

} // namespace invaders
