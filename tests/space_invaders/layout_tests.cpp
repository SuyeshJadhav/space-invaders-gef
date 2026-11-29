#include "test_support.hpp"

#include <space_invaders/config.hpp>
#include <space_invaders/hud.hpp>
#include <space_invaders/layout.hpp>

#include <array>
#include <filesystem>
#include <fstream>
#include <string>

using namespace invaders::layout;

#define req(x) test::require((x), "UI layout: " #x)

namespace {
bool contains(Rect outer, Rect inner) {
  return outer.x <= inner.x && outer.y <= inner.y &&
         inner.x + inner.width <= outer.x + outer.width &&
         inner.y + inner.height <= outer.y + outer.height;
}

bool overlaps(Rect a, Rect b) {
  return a.x < b.x + b.width && b.x < a.x + a.width &&
         a.y < b.y + b.height && b.y < a.y + a.height;
}

bool containsTextAnchor(Rect plate, Point p) {
  return contains(plate, {p.x, p.y, 1, 1});
}

unsigned pngDimension(const unsigned char *bytes) {
  return (unsigned(bytes[0]) << 24) | (unsigned(bytes[1]) << 16) |
         (unsigned(bytes[2]) << 8) | unsigned(bytes[3]);
}
} // namespace

int main() {
  return test::run([] {
    constexpr Rect frame{0, 0, 1280, 720};
    constexpr Rect hud{24, 0, 464, 720};
    const invaders::Config config;
    const Rect field{int(config.fieldOrigin.x), int(config.fieldOrigin.y),
                     int(config.fieldSize.x), int(config.fieldSize.y)};
    const std::array plates{kTitle, kScore, kHiScore, kWave, kLives, kBombs, kAllocation, kControls};
    for (std::size_t i = 0; i < plates.size(); ++i) {
      req(contains(frame, plates[i]));
      req(!overlaps(field, plates[i]));
      req(contains(hud, plates[i]));
      for (std::size_t j = i + 1; j < plates.size(); ++j)
        req(!overlaps(plates[i], plates[j]));
    }
    req(contains(field, kBanner));
    req(contains(frame, kBanner));
    req(kBanner.x + kBanner.width / 2.f == config.fieldOrigin.x + config.fieldSize.x / 2.f);
    req(kBanner.y + kBanner.height / 2.f == config.fieldOrigin.y + config.fieldSize.y / 2.f);
    req(contains(kLives, kLifeRow) && contains(kBombs, kBombRow));
    req(containsTextAnchor(kTitle, kTitleText));
    req(containsTextAnchor(kScore, kScoreText));
    req(containsTextAnchor(kHiScore, kHiScoreText));
    req(containsTextAnchor(kWave, kWaveText));
    req(containsTextAnchor(kLives, kLivesText));
    req(containsTextAnchor(kBombs, kBombsText));
    req(containsTextAnchor(kAllocation, kAllocationHeading));
    req(containsTextAnchor(kAllocation, kPoolsText));
    req(containsTextAnchor(kAllocation, kCellPoolsText));
    req(containsTextAnchor(kWave, kStatusText));
    req(containsTextAnchor(kControls, kControlsHeading));
    for (Point anchor : kLegendText)
      req(containsTextAnchor(kControls, anchor));
    for (const auto &key : kLegendKeys)
      req(contains(kControls, key.rect));
    const auto banner = invaders::bannerLabels(invaders::RoundState::Lost);
    for (const auto at : {invaders::bannerPosition(banner.title, kBannerTitleY),
                          invaders::bannerPosition(banner.hint, kBannerHintY)})
      req(containsTextAnchor(kBanner, {int(at.x), int(at.y)}));

    const auto dir = std::filesystem::path(INVADERS_ASSET_DIR) / "ui";
    if (!std::filesystem::exists(dir))
      return;
    std::ifstream manifest(dir / "layout_sizes.txt");
    req(manifest.is_open());
    std::uintmax_t totalSize = std::filesystem::file_size(dir / "layout_sizes.txt");
    for (const auto &asset : kImages) {
      std::string name;
      int width = 0, height = 0;
      req(bool(manifest >> name >> width >> height));
      req(name == asset.file);
      req(width == asset.width && height == asset.height);
      std::ifstream png(dir / name, std::ios::binary);
      std::array<unsigned char, 24> header{};
      req(bool(png.read(reinterpret_cast<char *>(header.data()), header.size())));
      req(std::string(reinterpret_cast<const char *>(header.data() + 12), 4) == "IHDR");
      req(pngDimension(header.data() + 16) == unsigned(width));
      req(pngDimension(header.data() + 20) == unsigned(height));
      totalSize += std::filesystem::file_size(dir / name);
    }
    std::string extra;
    req(!(manifest >> extra));
    req(totalSize < 300'000);
  });
}
