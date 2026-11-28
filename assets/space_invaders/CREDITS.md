# Space Invaders sprite credits

The sprites in this directory are cut from one public-domain sprite sheet.

| | |
|---|---|
| Title | 16x16 Old School Shooter set |
| Author | Mumu |
| Page | https://opengameart.org/content/16x16-old-school-shooter-set |
| File | `8Bit.png` (170x170 RGBA) |
| License | CC0 1.0 Universal (public domain dedication), https://creativecommons.org/publicdomain/zero/1.0/ . No attribution is required; it is given here anyway. |
| Retrieved | 2026-11-28 |
| Source sha256 | `db22f09cd4d7798a3598439ec9c120277f942e4e82a0eb3e2f5104bcf99cda7d` |

## What was changed

`tools/prepare_invaders_assets.py` crops each sprite out of the sheet, trims it to its opaque
pixels, centres it (equal padding left and right) on a transparent canvas with the aspect ratio
of the box it fills in the game (the alien shot is instead stretched vertically by repeating
pixel rows, because the source drip is only 7x7 pixels), and scales it 4x with nearest-neighbour.
The sheet has one frame per alien, so the script also generates each alien's second frame
(`*_b.png`) by moving the lower 45 percent of the sprite, its legs, one source pixel to the
right. Re-running the script on the original `8Bit.png` reproduces these files pixel for pixel
(the PNG bytes can differ with the Pillow version).

| File | Used for |
|---|---|
| `alien_squid.png` | top alien row, 30 points |
| `alien_moth.png` | alien rows 2 and 3, 20 points |
| `alien_crab.png` | alien rows 4 and 5, 10 points |
| `alien_squid_b.png`, `alien_moth_b.png`, `alien_crab_b.png` | second animation frame of each alien, shown on every other rack step (generated, see above) |
| `turret.png` | the player's ship |
| `alien_bullet.png` | alien shots |

## How the source was chosen

The r/gamedev FAQ (archived copy of https://www.reddit.com/r/gamedev/wiki/faq taken 2026-01-22,
not the live page) answers "Where can I find art resources for my game?" with opengameart.org.
Reddit itself blocked direct fetching, so the FAQ snapshot was read through the Wayback Machine.
On OpenGameArt the CC0 filter was used, and this set was picked because it is classic
NES-style invader art.
