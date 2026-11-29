# Space Invaders (GEF engine)

A standalone Space Invaders game built on the GEF engine (memory-pool allocation, event-driven
gameplay). It is its own project, buildable on its own: it has its own sources, tests and build tree and shares only the GEF engine with the other games.

The game needs an engine with
`engine/memory/objectAllocator.hpp` (GEF_engine PR #28), which the default pinned engine
provides, so the normal build includes the game:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/space_invaders
./build/space_invaders --heap --seed 42   # heap allocation instead of the pool
```

With an older engine that lacks the memory pools, configuring stops with a clear error. To use a
local engine checkout instead, add
`-DGEF_ENGINE_DIR=/absolute/path/to/GEF_engine`.

Move with Left and Right, and press Space to fire one shot at a time. Press both
directions within four ticks to use a smart bomb. You get three charges with a
300-tick cooldown. Press R to restart. The game accepts `--seed N` for compatibility.
Gameplay follows a deterministic firing schedule.

- Four bunkers erode when either side shoots them or the rack reaches them. Player
  shots can also cancel alien shots. An alien blast briefly pauses the rack.
- Rolling shots aim at the turret's column. Plunger and Squiggly shots follow
  fixed column sequences. Reloads get quicker as your score rises, and the last
  alien moves faster.
- The saucer can appear after the rack descends if at least eight aliens remain.
  Its prize follows a 15-shot cycle, with 300 points on the ninth shot of each
  cycle if that shot hits the saucer. The prize appears where the saucer was hit.
- You start with three lives and earn one extra life at 1,500 points per round.
  The rack, alien fire, and saucer pause after a turret hit until it respawns.
- Clearing the rack starts a new wave after a short pause. Later racks use a
  repeating sequence of lower starting heights. The bunkers refill, and your
  score and lives carry over. Waves continue until you lose all lives or the
  rack reaches the turret row.

The HUD shows the score, session high score, wave, lives, smart bombs, and
allocation usage. Your high score survives restarts until you quit. The five
pools hold 55 aliens, one player shot, three alien shots, 296 bunker cells,
and eight effects. Use `--heap` to run the same rules with heap allocation.

Run the tests with `ctest --test-dir build --output-on-failure`.

The core sprites in `assets/space_invaders/` come from Mumu's CC0 "16x16 Old School
Shooter set" on OpenGameArt. See `assets/space_invaders/CREDITS.md` for the license,
source, and how the sprites were made with `tools/prepare_invaders_assets.py`.
Missing core sprite files produce a warning and fall back to solid colours. The
saucer, blasts, and bunker cells ship as solid colours.

## HUD artwork

The arcade HUD has score and allocation plates, life and bomb icons, and a
keycap legend. The lives plate turns red at one remaining life. A translucent
game-over panel appears when the round ends and clears on restart.

The artwork lives in `assets/space_invaders/ui/`. Each missing or unreadable
image produces one startup warning and the corresponding HUD element falls back
to plain text or goes without decoration. The headless app smoke test checks for
`invaders: ui loaded 16/16` with the shipped artwork and `invaders: ui loaded 0/16`
when the entire `ui/` directory is absent. It exercises both allocation modes.

To regenerate the PNGs and size manifest with Pillow, run
`python3 tools/make_invaders_ui.py --font /path/to/SuperBouncer.ttf`.
