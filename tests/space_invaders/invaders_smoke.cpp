// Linux/GCC integration probe: real application sources, synthetic keys.
// Only the C symbol SDL_GetKeyboardState is wrapped (no C++ ABI names), and no test switch
// exists in production code. The script observes the app's own log lines.
#ifdef main
#undef main
#endif
#include <SDL3/SDL.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <thread>

using namespace std::chrono_literals;

namespace {
std::array<std::atomic<bool>, SDL_SCANCODE_COUNT> keyboard{};
std::atomic<long> keyboardReads{0};
std::atomic<bool> finished{false}, failed{false};

void keys(std::initializer_list<SDL_Scancode> codes) {
  for (auto &key : keyboard)
    key = false;
  for (auto code : codes)
    keyboard[code] = true;
}

// The app reads the keyboard once per scancode per frame, so reads / count is frames.
long frames() { return keyboardReads.load() / SDL_SCANCODE_COUNT; }

template <class Predicate>
void waitFor(Predicate predicate, std::chrono::milliseconds timeout, const char *reason) {
  const auto end = std::chrono::steady_clock::now() + timeout;
  while (!finished && std::chrono::steady_clock::now() < end) {
    if (predicate())
      return;
    std::this_thread::sleep_for(5ms);
  }
  throw std::runtime_error(reason);
}

void quit() {
  keys({});
  SDL_Event event{};
  event.type = SDL_EVENT_QUIT;
  SDL_PushEvent(&event);
}

void script() {
  try {
    waitFor([] { return frames() >= 10; }, 30s, "application did not run 10 frames");
    // Hold Left for 3 s while tapping Space every 300 ms (160 ms down).
    const auto end = std::chrono::steady_clock::now() + 3s;
    while (std::chrono::steady_clock::now() < end) {
      keys({SDL_SCANCODE_LEFT, SDL_SCANCODE_SPACE});
      std::this_thread::sleep_for(160ms);
      keys({SDL_SCANCODE_LEFT});
      std::this_thread::sleep_for(140ms);
    }
    keys({});
    std::this_thread::sleep_for(300ms);
    // Left, then Right 16 ms later: inside the 4-tick chord window.
    keys({SDL_SCANCODE_LEFT});
    std::this_thread::sleep_for(16ms);
    keys({SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT});
    std::this_thread::sleep_for(300ms);
    keys({});
    std::this_thread::sleep_for(500ms);
    quit();
  } catch (const std::exception &error) {
    std::fprintf(stderr, "SMOKE_FAILURE %s\n", error.what());
    failed = true;
    quit();
  }
}
} // namespace

extern "C" const bool *__wrap_SDL_GetKeyboardState(int *count) {
  thread_local std::array<bool, SDL_SCANCODE_COUNT> copy{};
  for (std::size_t i = 0; i < copy.size(); ++i)
    copy[i] = keyboard[i];
  if (count)
    *count = static_cast<int>(copy.size());
  ++keyboardReads;
  return copy.data();
}

int game_main(int, char **);
int main(int argc, char **argv) {
  std::thread input(script);
  const int result = game_main(argc, argv);
  finished = true;
  input.join();
  return result ? result : failed ? 1 : 0;
}
