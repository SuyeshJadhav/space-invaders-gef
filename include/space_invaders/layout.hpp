#pragma once

#include <array>
#include <cstddef>

namespace invaders::layout {

struct Point { int x, y; };
struct Rect { int x, y, width, height; };

// Game-space coordinates. The HUD fits inside the left strip, before the field at x=512.
inline constexpr Rect kTitle{24, 16, 464, 44};
inline constexpr Rect kScore{24, 70, 224, 52};
inline constexpr Rect kHiScore{258, 70, 230, 52};
inline constexpr Rect kWave{24, 132, 464, 44};
inline constexpr Rect kLives{24, 186, 464, 44};
inline constexpr Rect kBombs{24, 240, 464, 44};
inline constexpr Rect kAllocation{24, 294, 464, 116};
inline constexpr Rect kControls{24, 460, 464, 236};
inline constexpr Rect kBanner{700, 440, 520, 200};

inline constexpr Point kTitleText{40, 25};
inline constexpr Point kScoreText{40, 84};
inline constexpr Point kHiScoreText{274, 84};
inline constexpr Point kWaveText{40, 142};
inline constexpr Point kLivesText{40, 196};
inline constexpr Point kBombsText{40, 250};
inline constexpr Point kAllocationHeading{40, 303};
inline constexpr Point kPoolsText{40, 333};
inline constexpr Point kCellPoolsText{40, 370};
inline constexpr Point kStatusText{156, 142};
inline constexpr Point kControlsHeading{40, 472};
inline constexpr int kBannerTitleY = kBanner.y + 50;
inline constexpr int kBannerHintY = kBanner.y + 114;

// Icon rows and keycaps are contained by their parent plates.
inline constexpr Rect kLifeRow{146, 198, 312, 20};
inline constexpr Rect kBombRow{146, 252, 328, 20};
inline constexpr int kLifeIconWidth = 32, kBombIconWidth = 16, kIconGap = 8;
inline constexpr std::array<Point, 4> kLegendText{{{152, 511}, {152, 554}, {152, 597}, {152, 640}}};

enum class Image : std::size_t {
  Title, Score, HiScore, Wave, Lives, LivesWarning, Bombs, Allocation, Controls, Banner,
  LifeIcon, BombIcon, KeyLeft, KeyRight, KeySpace, KeyR, Count
};

struct Keycap { Image image; Rect rect; };
inline constexpr std::array<Keycap, 6> kLegendKeys{{
    {Image::KeyLeft, {40, 512, 43, 24}}, {Image::KeyRight, {89, 512, 43, 24}},
    {Image::KeySpace, {40, 555, 57, 24}},
    {Image::KeyLeft, {40, 598, 43, 24}}, {Image::KeyRight, {89, 598, 43, 24}},
    {Image::KeyR, {40, 641, 24, 24}},
}};

struct Asset {
  const char *file;
  int width, height;
  constexpr Asset(const char *name, int w, int h) : file(name), width(w), height(h) {}
  constexpr Asset(const char *name, Rect rect) : Asset(name, rect.width, rect.height) {}
};

inline constexpr std::array<Asset, static_cast<std::size_t>(Image::Count)> kImages{{
    {"title.png", kTitle}, {"score.png", kScore}, {"hi_score.png", kHiScore},
    {"wave.png", kWave}, {"lives.png", kLives}, {"lives_warning.png", kLives},
    {"bombs.png", kBombs}, {"allocation.png", kAllocation}, {"controls.png", kControls},
    {"banner.png", kBanner}, {"life_icon.png", kLifeIconWidth, kLifeRow.height},
    {"bomb_icon.png", kBombIconWidth, kBombRow.height}, {"key_left.png", kLegendKeys[0].rect},
    {"key_right.png", kLegendKeys[1].rect}, {"key_space.png", kLegendKeys[2].rect},
    {"key_r.png", kLegendKeys[5].rect},
}};

} // namespace invaders::layout
