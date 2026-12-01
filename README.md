# Space Invaders (GEF engine)

A standalone Space Invaders game built on the GEF engine (memory-pool allocation,
event-driven gameplay). It is its own project: it has its own sources, tests and
build tree, and shares only the GEF engine with the other course games
(robot-factory-escape, Hollowkin).

## Quick start

**Build the game from this repository. No separate engine clone, sibling folder,
or edit to the engine is required.** CMake downloads the engine automatically,
pinned to the immutable commit `906d395ea0db7906c4016bd0b0a64f55a001de46`
(`main` right after GEF_engine PR #28, the memory-pool merge — the same tree as
commit `cbcc806` this game was built against), and its third-party dependencies.

The commands below use a **Linux shell and Ninja**. Linux is the validated
platform; macOS and Windows builds have not been verified for this game. Do not
copy a Linux executable to another OS and expect it to run — build the source on
the destination machine.

### 1. Check prerequisites

- Git, Ninja, and a C++20 compiler (GCC or Clang).
- CMake: the project declares **3.28+**; the documented build here is verified
  with **CMake 4.3.0, Ninja 1.13.2, and GCC 16.2.1** on Fedora Linux.
- Linux development libraries for an SDL desktop backend. For an X11/Xwayland
  build, example prerequisite commands are:

  **Ubuntu/Debian:**
  ```sh
  sudo apt-get update
  sudo apt-get install build-essential git cmake ninja-build pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev
  ```

  **Fedora:**
  ```sh
  sudo dnf install gcc-c++ git cmake ninja-build pkgconf-pkg-config libX11-devel libXext-devel libXrandr-devel libXcursor-devel libXi-devel libXfixes-devel libXScrnSaver-devel libxkbcommon-devel
  ```

  These are X11-focused examples, not a full native-Wayland/audio/GPU dependency
  list or a clean-OS installation test. See the
  [pinned engine's Linux setup](https://github.com/ShounakDeshmukh/GEF_engine/blob/906d395ea0db7906c4016bd0b0a64f55a001de46/README.md#linux)
  for its broader dependency list.
- Internet access for the first configure/build (GitHub downloads the engine and
  its own dependencies — SDL3, GLM, fmt, spdlog, nlohmann/json, cppzmq/ZeroMQ).
- A graphical desktop to run the game window.

### 2. Obtain the game

```sh
git clone --branch main --single-branch https://github.com/SuyeshJadhav/space-invaders-gef.git
cd space-invaders-gef
```

The sprites and UI art already ship in `assets/space_invaders/`; no extra asset
download is needed.

### 3. Configure and build

Run from the **game directory**. Use a fresh `build` directory when changing
compiler, generator, or source location.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_BUILD_TESTS=OFF
cmake --build build --parallel 2
```

The first build downloads and compiles the engine and its dependencies, so it
can take several minutes. `build/space_invaders` must be produced. Dependencies
are downloaded into `build/_deps/`. **Keep the game source/assets and build
directory in place after building** — the executable is not a standalone
portable binary.

### 4. Run

From the same game directory:

```sh
./build/space_invaders
./build/space_invaders --heap --seed 42   # heap allocation instead of the pool, fixed RNG seed
```

A game window should open. Close the window, or let the game end, to quit.

## Controls

| Key | Action |
| --- | --- |
| Left / Right | Move the turret |
| Space | Fire one shot at a time |
| Left+Right within 4 ticks | Smart bomb (3 charges, 300-tick cooldown) |
| R | Restart |

## Gameplay

- Four bunkers erode when either side shoots them or the rack reaches them.
  Player shots can also cancel alien shots. An alien blast briefly pauses the
  rack.
- Rolling shots aim at the turret's column. Plunger and Squiggly shots follow
  fixed column sequences. Reloads get quicker as your score rises, and the last
  alien moves faster.
- The saucer can appear after the rack descends if at least eight aliens
  remain. Its prize follows a 15-shot cycle, with 300 points on the ninth shot
  of each cycle if that shot hits the saucer. The prize appears where the
  saucer was hit.
- You start with three lives and earn one extra life at 1,500 points per round.
  The rack, alien fire, and saucer pause after a turret hit until it respawns.
- Clearing the rack starts a new wave after a short pause. Later racks use a
  repeating sequence of lower starting heights. The bunkers refill, and your
  score and lives carry over. Waves continue until you lose all lives or the
  rack reaches the turret row.

The HUD shows the score, session high score, wave, lives, smart bombs, and
allocation usage. Your high score survives restarts until you quit. The five
pools hold 55 aliens, one player shot, three alien shots, 296 bunker cells, and
eight effects. Use `--heap` to run the same rules with heap allocation.

The arcade HUD has score and allocation plates, life and bomb icons, and a
keycap legend. The lives plate turns red at one remaining life. A translucent
game-over panel appears when the round ends and clears on restart. The
artwork lives in `assets/space_invaders/ui/`; each missing or unreadable image
produces one startup warning and the corresponding HUD element falls back to
plain text or goes without decoration.

## Optional: use a local engine checkout

```sh
cmake -S . -B build-team -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DGEF_ENGINE_DIR="/absolute/path/to/GEF_engine" \
  -DGAME_BUILD_TESTS=OFF
cmake --build build-team --parallel 2
./build-team/space_invaders
```

The checkout must contain `include/engine/memory/objectAllocator.hpp` (GEF_engine
PR #28 or later) and `examples/hello_entity/assets/SuperBouncer.ttf`. Change the
engine path if it is elsewhere; return to automatic download with a fresh build
directory and `-DGEF_ENGINE_DIR=`.

## Optional: regression tests

```sh
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_BUILD_TESTS=ON
cmake --build build-tests --parallel 2
ctest --test-dir build-tests --output-on-failure
```

The headless app smoke test (`invaders_app_smoke`) needs `SDL_VIDEODRIVER=dummy
SDL_RENDER_DRIVER=software`; `ctest` sets these for its own tests automatically
through the test's registration. To regenerate the UI PNGs with Pillow, run
`python3 tools/make_invaders_ui.py --font /path/to/SuperBouncer.ttf`.

## Troubleshooting

- **Wrong working directory / executable not found:** run commands from the
  game source directory. Check that configuration and compilation both
  finished successfully, then check the executable path in step 3.
- **Missing compiler, Ninja, or old CMake:** install/check the prerequisites
  before configuring. A generator/compiler mismatch needs a new build
  directory, not an edit to the game's CMake files.
- **Download or Git failure:** the initial build needs working access to
  GitHub. Resolve the network/Git error and reconfigure.
- **Missing engine / allocator headers / HUD font:** use the default empty
  `GEF_ENGINE_DIR`, or supply a complete, compatible local engine checkout. Do
  not point it at the game, an older engine release without PR #28, or just the
  engine's `include/` directory.
- **No window / `wayland not available`:** use a terminal in your graphical
  desktop, not a headless SSH session. On a desktop with Xwayland, try
  `SDL_VIDEODRIVER=x11 ./build/space_invaders`, or
  `SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software ./build/space_invaders` if
  that still fails. Install desktop development dependencies before
  configuring; use a fresh build directory afterward.

## Verification scope

Verified on Linux (Fedora, GCC 16.2.1, CMake 4.3.0, Ninja 1.13.2) from a fresh
clone of this repository with the default `GEF_ENGINE_DIR` (no local override),
building `-DCMAKE_BUILD_TYPE=Release` and the full test suite: **100% tests
passed, 0 failed out of 54**, including the headless `invaders_app_smoke` test
that runs the real game binary. Engine source was fetched over the network for
real; the project's other third-party dependencies (SDL3, GLM, fmt, spdlog,
nlohmann/json, cppzmq/ZeroMQ) were supplied from a local cache of the same
upstream sources to avoid re-downloading several hundred megabytes, which does
not change what gets built or tested. A manual on-screen playthrough,
macOS, and Windows are not verified.

## Credits

- Requirements: CSC 481/581 HW5 (Section 3) course brief.
- Engine: [GEF_engine](https://github.com/ShounakDeshmukh/GEF_engine), by The
  Deadlock Engine Authors, under its
  [MIT license](https://github.com/ShounakDeshmukh/GEF_engine/blob/906d395ea0db7906c4016bd0b0a64f55a001de46/LICENSE).
- Sprites, UI art, font, and gameplay-value sources: see
  [`assets/space_invaders/CREDITS.md`](assets/space_invaders/CREDITS.md) for
  full attribution (Mumu's CC0 sprite sheet, the HUD font's freeware terms, and
  the Wikipedia/disassembly sources behind the arcade timing values).
- Supporting libraries: SDL3/image/ttf, GLM, fmt, spdlog, nlohmann/json, and
  cppzmq/ZeroMQ, fetched by the engine under their respective upstream
  licenses.
