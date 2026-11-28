#!/usr/bin/env python3
"""Cut the Space Invaders sprites out of Mumu's CC0 "16x16 Old School Shooter set".

Source:  https://opengameart.org/content/16x16-old-school-shooter-set  (8Bit.png, CC0)
Usage:   python3 tools/prepare_invaders_assets.py /path/to/8Bit.png [output_dir]

Each sprite is cropped from a box in the 170x170 sheet, trimmed to its opaque pixels,
centred on a transparent canvas with the aspect ratio of the on-screen box it fills
(so it is never stretched), then scaled up 4x with nearest-neighbour. The engine draws
textures with linear filtering; pre-scaling keeps the pixel art crisp when the game's
1920x1080 space is shown in a 1280x720 window.
"""
import hashlib
import math
import pathlib
import sys

from PIL import Image

SOURCE_SHA256 = "db22f09cd4d7798a3598439ec9c120277f942e4e82a0eb3e2f5104bcf99cda7d"
SCALE = 4

# name -> (crop box left, top, right, bottom in the source sheet, target aspect w:h, mode)
# mode "pad" centres the sprite on a transparent canvas of that aspect ratio; mode "stretch"
# repeats pixel rows so the sprite fills the whole ratio (used for the tall alien shot, whose
# source drip is only 7x7 pixels and would be almost invisible if it were merely padded).
SPRITES = {
    "alien_squid": ((123, 0, 139, 17), (3, 2), "pad"),   # top row, 30 points
    "alien_moth": ((104, 0, 123, 17), (3, 2), "pad"),    # rows 2-3, 20 points
    "alien_crab": ((86, 0, 104, 17), (3, 2), "pad"),     # rows 4-5, 10 points
    "turret": ((1, 36, 17, 50), (13, 8), "pad"),
    "alien_bullet": ((1, 55, 9, 63), (1, 3), "stretch"),
}


def trim(image):
    box = image.getchannel("A").getbbox()
    if box is None:
        raise SystemExit("empty crop: the crop box does not contain any sprite pixels")
    return image.crop(box)


def pad_to_aspect(image, ratio):
    w, h = image.size
    rw, rh = ratio
    if w * rh < h * rw:  # too narrow: widen
        cw, ch = math.ceil(h * rw / rh), h
    else:                # too wide or exact: heighten
        cw, ch = w, math.ceil(w * rh / rw)
    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    canvas.paste(image, ((cw - w) // 2, (ch - h) // 2))
    return canvas


def stretch_to_aspect(image, ratio):
    """Repeats whole pixel rows (nearest-neighbour) until the image has the given w:h ratio."""
    w, h = image.size
    rw, rh = ratio
    return image.resize((w, max(h, round(w * rh / rw))), Image.Resampling.NEAREST)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    source = pathlib.Path(sys.argv[1])
    out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else pathlib.Path("assets/space_invaders")
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    if digest != SOURCE_SHA256:
        raise SystemExit(f"unexpected source file (sha256 {digest}); crop boxes were made for {SOURCE_SHA256}")
    sheet = Image.open(source).convert("RGBA")
    out.mkdir(parents=True, exist_ok=True)
    for name, (box, ratio, mode) in SPRITES.items():
        cropped = trim(sheet.crop(box))
        sprite = stretch_to_aspect(cropped, ratio) if mode == "stretch" else pad_to_aspect(cropped, ratio)
        sprite = sprite.resize((sprite.width * SCALE, sprite.height * SCALE), Image.Resampling.NEAREST)
        sprite.save(out / f"{name}.png")
        print(f"{name}.png {sprite.width}x{sprite.height}")


if __name__ == "__main__":
    main()
