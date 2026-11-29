#!/usr/bin/env python3
"""Generate the Space Invaders HUD PNGs using Pillow and the game's font."""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


GAME = Path(__file__).resolve().parents[1]
ASSETS = GAME / "assets" / "space_invaders"
NAVY = (13, 20, 42, 217)
CYAN = "#3DD6F5"
AMBER = "#FFB000"
RED = "#FF4D4D"
WHITE = "#EBEBEB"


def plate(size, border):
    image = Image.new("RGBA", size)
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((0, 0, size[0] - 1, size[1] - 1), radius=6,
                           fill=NAVY, outline=border, width=2)
    return image


def keycap(size, label, font):
    image = plate(size, CYAN)
    draw = ImageDraw.Draw(image)
    left, top, right, bottom = font.getbbox(label)
    at = ((size[0] - (right - left)) // 2 - left,
          (size[1] - (bottom - top)) // 2 - top)
    draw.text(at, label, font=font, fill=WHITE)
    return image


def bomb_icon():
    image = Image.new("RGBA", (16, 20))
    draw = ImageDraw.Draw(image)
    draw.line([(8, 8), (9, 4), (12, 3)], fill=WHITE, width=2)
    draw.line([(12, 1), (12, 5)], fill=AMBER)
    draw.line([(10, 3), (14, 3)], fill=AMBER)
    draw.ellipse((1, 7, 14, 19), fill=NAVY, outline=AMBER, width=2)
    draw.point((5, 11), fill=WHITE)
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", type=Path, required=True, help="path to SuperBouncer.ttf")
    args = parser.parse_args()
    heading_font = ImageFont.truetype(args.font, 24)
    key_font = ImageFont.truetype(args.font, 12)
    output = ASSETS / "ui"
    output.mkdir(exist_ok=True)
    sizes = []

    def save(name, image):
        filename = f"{name}.png"
        image.save(output / filename)
        sizes.append(f"{filename} {image.width} {image.height}\n")

    for name, size, border in (
        ("title", (464, 44), CYAN),
        ("score", (224, 52), AMBER),
        ("hi_score", (230, 52), AMBER),
        ("wave", (464, 44), CYAN),
        ("lives", (464, 44), CYAN),
        ("lives_warning", (464, 44), RED),
        ("bombs", (464, 44), CYAN),
        ("allocation", (464, 116), CYAN),
        ("controls", (464, 236), CYAN),
        ("banner", (520, 200), CYAN),
    ):
        image = plate(size, border)
        if name in ("allocation", "controls"):
            offset = 9 if name == "allocation" else 12
            draw = ImageDraw.Draw(image)
            draw.text((16, offset), name.upper(), font=heading_font, fill=WHITE)
            draw.line((16, offset + 27, size[0] - 17, offset + 27), fill=CYAN)
        save(name, image)

    with Image.open(ASSETS / "turret.png") as turret:
        save("life_icon", turret.convert("RGBA").resize((32, 20), Image.Resampling.NEAREST))
    save("bomb_icon", bomb_icon())
    for label, width in (("LEFT", 43), ("RIGHT", 43), ("SPACE", 57), ("R", 24)):
        save(f"key_{label.lower()}", keycap((width, 24), label, key_font))

    (output / "layout_sizes.txt").write_text("".join(sizes), encoding="ascii")


if __name__ == "__main__":
    main()
