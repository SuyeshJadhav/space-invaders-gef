#pragma once

#include <filesystem>
#include <random>
#include <string>
#include <system_error>

namespace invaders_test {

class TempDirectory {
public:
  explicit TempDirectory(const std::string &prefix) {
    const auto root = std::filesystem::temp_directory_path();
    std::random_device random;
    do {
      path_ = root / (prefix + "-" + std::to_string(random()));
    } while (!std::filesystem::create_directory(path_));
  }

  TempDirectory(const TempDirectory &) = delete;
  TempDirectory &operator=(const TempDirectory &) = delete;

  ~TempDirectory() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }

  const std::filesystem::path &path() const noexcept { return path_; }

private:
  std::filesystem::path path_;
};

} // namespace invaders_test
