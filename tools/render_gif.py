#!/usr/bin/env python3
"""Renders the demo's --frames output to an animated GIF (needs Pillow).

The frames come from a real headless run of the engine, so the GIF shows exactly
what the renderer draws; nothing is mocked up.

usage: tools/render_gif.py FRAMES OUT.gif [--ms 120] [--font PATH]
"""

import argparse

from PIL import Image, ImageDraw, ImageFont

# xterm-ish 16-colour palette, index = asciiforge::Color, 16 = Default.
PALETTE = [
    (0, 0, 0), (205, 49, 49), (13, 188, 121), (229, 229, 16),
    (36, 114, 200), (188, 63, 188), (17, 168, 205), (229, 229, 229),
    (102, 102, 102), (241, 76, 76), (35, 209, 139), (245, 245, 67),
    (59, 142, 234), (214, 112, 214), (41, 184, 219), (255, 255, 255),
    (204, 204, 204),
]
BG = (24, 24, 27)


def read_frames(path):
    frames = []
    lines = open(path, encoding="latin-1").read().split("\n")
    i = 0
    while i < len(lines):
        if lines[i] != "frame":
            i += 1
            continue
        j = i + 1
        block = []
        while j < len(lines) and lines[j] != "frame" and lines[j] != "":
            block.append(lines[j])
            j += 1
        half = len(block) // 2
        frames.append((block[:half], block[half:]))
        i = j
    return frames


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("frames")
    ap.add_argument("out")
    ap.add_argument("--ms", type=int, default=120)
    ap.add_argument("--font", default="/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf")
    args = ap.parse_args()

    font = ImageFont.truetype(args.font, 16)
    cw = round(font.getlength("M"))
    ch = 20
    frames = read_frames(args.frames)
    cols = max(len(r) for r in frames[0][0])
    rows = len(frames[0][0])
    images = []
    for chars, colours in frames:
        img = Image.new("RGB", (cols * cw + 24, rows * ch + 24), BG)
        draw = ImageDraw.Draw(img)
        for y, (row, crow) in enumerate(zip(chars, colours)):
            for x, (c, k) in enumerate(zip(row, crow)):
                if c != " ":
                    draw.text((12 + x * cw, 12 + y * ch), c, font=font, fill=PALETTE[int(k, 17)])
        images.append(img.convert("P", palette=Image.ADAPTIVE, colors=32))
    images[0].save(args.out, save_all=True, append_images=images[1:], duration=args.ms, loop=0, optimize=True)
    print(f"{len(images)} frames -> {args.out}")


if __name__ == "__main__":
    main()
