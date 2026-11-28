#!/usr/bin/env python3
"""Cut the Space Invaders sprites out of Mumu's CC0 "16x16 Old School Shooter set".

Source:  https://opengameart.org/content/16x16-old-school-shooter-set  (8Bit.png, CC0)
Usage:   python3 tools/prepare_invaders_assets.py /path/to/8Bit.png [output_dir]

Each sprite is cropped from a box in the 170x170 sheet and trimmed to its opaque pixels.
Aliens and the turret are then centred on a transparent canvas with the aspect ratio of the
on-screen box they fill (so they are not stretched), using equal padding on both sides so that
swapping between two frames never shifts the sprite sideways. The tall alien shot is the one
exception: its source drip is only 7x7 pixels, so it is stretched vertically by repeating pixel
rows to fill its box. Everything is finally scaled up 4x with nearest-neighbour. The engine
draws textures with linear filtering; pre-scaling keeps the pixel art crisp when the game's
1920x1080 space is shown in a 1280x720 window.

The sheet holds one frame per creature, so each alien also gets a generated second frame
(<name>_b.png): the lower part of the sprite, its legs, is shifted one source pixel to the
right. The game swaps the two frames on every rack step.

The PNG pixels are reproducible from the original sheet; the exact PNG bytes can differ with the
Pillow and zlib versions used.
"""
import hashlib
import math
import pathlib
import sys

from PIL import Image

SOURCE_SHA256 = "db22f09cd4d7798a3598439ec9c120277f942e4e82a0eb3e2f5104bcf99cda7d"
SCALE = 4
LEG_SHIFT = 1          # source pixels the legs move in frame B
LEG_FRACTION = 0.45    # the lowest 45 percent of the sprite's rows count as legs

# name -> (crop box left, top, right, bottom in the source sheet, target aspect w:h, mode)
# mode "pad" centres the sprite on a transparent canvas of that aspect ratio; mode "stretch"
# repeats pixel rows so the sprite fills the whole ratio; "pad2" is "pad" plus a frame B.
SPRITES = {
    "alien_squid": ((123, 0, 139, 17), (3, 2), "pad2"),   # top row, 30 points
    "alien_moth": ((104, 0, 123, 17), (3, 2), "pad2"),    # rows 2-3, 20 points
    "alien_crab": ((86, 0, 104, 17), (3, 2), "pad2"),     # rows 4-5, 10 points
    "turret": ((1, 36, 17, 50), (13, 8), "pad"),
    "alien_bullet": ((1, 55, 9, 63), (1, 3), "stretch"),
}


def trim(image):
    box = image.getchannel("A").getbbox()
    if box is None:
        raise SystemExit("empty crop: the crop box does not contain any sprite pixels")
    return image.crop(box)


def canvas_size(width, height, ratio, margin):
    """Smallest canvas with the given w:h ratio that leaves `margin` empty pixels on each side
    and equal padding left and right (and top and bottom)."""
    rw, rh = ratio
    min_w, min_h = width + 2 * margin, height
    cw = max(min_w, math.ceil(min_h * rw / rh))
    ch = max(min_h, math.ceil(cw * rh / rw))
    cw = max(cw, math.ceil(ch * rw / rh))
    if (cw - width) % 2:
        cw += 1
    if (ch - height) % 2:
        ch += 1
    return cw, ch


def pad_symmetric(image, size):
    cw, ch = size
    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    canvas.paste(image, ((cw - image.width) // 2, (ch - image.height) // 2))
    return canvas


def second_frame(image):
    """The same canvas with the lowest rows (the legs) shifted LEG_SHIFT pixels to the right."""
    w, h = image.size
    split = h - max(1, round(h * LEG_FRACTION))
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    out.paste(image.crop((0, 0, w, split)), (0, 0))
    out.paste(image.crop((0, split, w, h)), (LEG_SHIFT, split))
    return out


def stretch_to_aspect(image, ratio):
    """Repeats whole pixel rows (nearest-neighbour) until the image has the given w:h ratio."""
    w, h = image.size
    rw, rh = ratio
    return image.resize((w, max(h, round(w * rh / rw))), Image.Resampling.NEAREST)


def save_scaled(image, path):
    scaled = image.resize((image.width * SCALE, image.height * SCALE), Image.Resampling.NEAREST)
    scaled.save(path)
    print(f"{path.name} {scaled.width}x{scaled.height}")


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
        if mode == "stretch":
            save_scaled(stretch_to_aspect(cropped, ratio), out / f"{name}.png")
            continue
        size = canvas_size(cropped.width, cropped.height, ratio, LEG_SHIFT if mode == "pad2" else 0)
        frame_a = pad_symmetric(cropped, size)
        save_scaled(frame_a, out / f"{name}.png")
        if mode == "pad2":
            save_scaled(second_frame(frame_a), out / f"{name}_b.png")


if __name__ == "__main__":
    main()
