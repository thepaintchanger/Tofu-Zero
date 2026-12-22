#!/usr/bin/env python3
"""Turn a GIF (or any image) into an idle animation for the Tofu Zero screen.

Usage:
    pip install pillow
    python tools/gif_to_animation.py my.gif cat

This writes tofuzero/animations/cat.h. Use "cat" or "disc" to replace one of
the two animations that the firmware has. Rebuild the firmware afterwards.
"""
import argparse
import re
from pathlib import Path

from PIL import Image, ImageOps, ImageSequence

SIZE = 64


def frame_to_bytes(frame, threshold, invert):
    """One bit per pixel, in columns of 8 pixels, the way the OLED stores it."""
    frame = frame.convert("RGBA")
    background = Image.new("RGBA", frame.size, "white" if invert else "black")
    image = Image.alpha_composite(background, frame).convert("L")
    if invert:
        image = ImageOps.invert(image)
    image = ImageOps.pad(image, (SIZE, SIZE), color=0)
    pixels = image.load()
    return [
        sum((pixels[x, page * 8 + bit] >= threshold) << bit for bit in range(8))
        for page in range(SIZE // 8)
        for x in range(SIZE)
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image", type=Path, help="GIF or image to convert")
    parser.add_argument("name", help="name of the animation, such as cat or disc")
    parser.add_argument("--threshold", type=int, default=128, help="brightness (0-255) from which a pixel lights up")
    parser.add_argument("--invert", action="store_true", help="use for dark drawings on a light background")
    parser.add_argument("--max-frames", type=int, default=32, help="skip frames evenly above this number")
    args = parser.parse_args()

    if not re.fullmatch(r"[a-z][a-z0-9_]*", args.name):
        parser.error("name may only have lowercase letters, digits and _")
    if args.max_frames < 1:
        parser.error("--max-frames must be at least 1")

    with Image.open(args.image) as source:
        frames = [frame_to_bytes(f, args.threshold, args.invert) for f in ImageSequence.Iterator(source)]
    if len(frames) > args.max_frames:
        frames = [frames[i * len(frames) // args.max_frames] for i in range(args.max_frames)]

    lines = [
        "// Made with tools/gif_to_animation.py, so do not edit by hand.",
        "#pragma once",
        "",
        f"static const uint8_t PROGMEM {args.name}_frames[{len(frames)}][512] = {{",
    ]
    for frame in frames:
        lines.append("    {")
        for i in range(0, len(frame), 16):
            lines.append("        " + " ".join(f"0x{b:02x}," for b in frame[i : i + 16]))
        lines.append("    },")
    lines.append("};")

    target = Path(__file__).resolve().parent.parent / "tofuzero" / "animations" / f"{args.name}.h"
    target.write_text("\n".join(lines) + "\n")
    print(f"Wrote {len(frames)} frames to {target}")


if __name__ == "__main__":
    main()
