#!/usr/bin/env python3
"""Draw the sprites of the virtual pet and write them as a C header.

Usage:
    pip install pillow
    python tools/make_pet_sprites.py [--preview sheet.png]

The grown-up cat is based on tofuzero/animations/cat.h, with new faces on top.
Everything else is drawn here, as text or with simple shapes.
"""
import argparse
import re
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
CAT = ROOT / "tofuzero/animations/cat.h"
TARGET = ROOT / "tofuzero/keymaps/pet_test/sprites.h"


def art(text):
    rows = [r.strip() for r in text.strip().splitlines()]
    image = Image.new("1", (max(map(len, rows)), len(rows)))
    for y, row in enumerate(rows):
        for x, char in enumerate(row):
            image.putpixel((x, y), char == "#")
    return image


# ---- Grown-up cat ----

CAT_BOX = (14, 11, 58, 50)  # part of the 64x64 frames that has the cat


def cat_frames():
    data = [int(x, 16) for x in re.findall(r"0x(..),", CAT.read_text())]
    frames = []
    for start in range(0, len(data), 512):
        frame = Image.new("1", (64, 64))
        for i, byte in enumerate(data[start : start + 512]):
            for bit in range(8):
                frame.putpixel((i % 64, i // 64 * 8 + bit), byte >> bit & 1)
        frames.append(frame.crop(CAT_BOX))
    return frames


def cat_face(base, eyes, mouth="calm", down=0):
    """Paint new eyes, and maybe a mouth, on a frame of the cat."""
    image = base.copy()
    d = ImageDraw.Draw(image)
    top = 10 + down
    if eyes != "keep":
        d.rectangle((3, top, 21, top + 6), fill=1)  # cover the old eyes
    for left in (4, 14):
        x, y = left, top + 1
        if eyes == "happy":  # ^ ^
            d.line([(x, y + 4), (x + 2, y + 1), (x + 3, y + 1), (x + 5, y + 4)], fill=0)
            d.line([(x, y + 3), (x + 2, y), (x + 3, y), (x + 5, y + 3)], fill=0)
        elif eyes == "closed":
            d.line([(x, y + 2), (x + 1, y + 3), (x + 4, y + 3), (x + 5, y + 2)], fill=0)
        elif eyes == "angry":  # \ /
            slope = [(x, y), (x + 5, y + 3)] if left == 4 else [(x, y + 3), (x + 5, y)]
            d.line(slope, fill=0)
            d.line([(a, b + 1) for a, b in slope], fill=0)
            d.rectangle((x + 2, y + 3, x + 3, y + 5), fill=0)
    if mouth == "open":
        d.rectangle((9, top + 7, 15, top + 11), fill=1)
        d.ellipse((9, top + 7, 14, top + 11), fill=0)
    return image


# ---- Kitten ----

KITTEN = """
..#..........#..............
.###........###.............
.####......####.............
.##############.............
################............
################............
################............
################............
################............
#######..#######............
.######..######.............
..############..............
....########................
...##########...............
...###########..............
..#############.............
..####.###.#####............
..####.###.#####............
..####.###.#####............
..########.####.............
"""
KITTEN_TAILS = [
    [(16, 18), (19, 18), (21, 16), (21, 12), (22, 11)],
    [(16, 18), (20, 18), (22, 16), (23, 13), (25, 12)],
    [(16, 18), (21, 18), (24, 17), (26, 15)],
]


def kitten(tail, eyes="open", mouth="calm"):
    image = art(KITTEN)
    d = ImageDraw.Draw(image)
    d.line(KITTEN_TAILS[tail], fill=1, width=2)
    for x in (3, 10):
        if eyes == "open":
            d.rectangle((x, 5, x + 2, 8), fill=0)
            d.point((x, 5), fill=1)
        elif eyes == "happy":
            d.line([(x - 1, 7), (x + 1, 5), (x + 3, 7)], fill=0)
        elif eyes == "closed":
            d.line([(x, 7), (x + 2, 7)], fill=0)
        elif eyes == "angry":
            d.line([(x - 1, 4), (x + 3, 7)] if x == 3 else [(x - 1, 7), (x + 3, 4)], fill=0)
            d.rectangle((x + (1 if x == 3 else 0), 6, x + (2 if x == 3 else 1), 8), fill=0)
        elif eyes == "wide":
            d.rectangle((x, 4, x + 3, 8), fill=0)
            d.point((x + 1, 5), fill=1)
    if mouth == "open":
        d.rectangle((6, 9, 9, 11), fill=0)
    return image


# ---- Curled up and asleep ----


def curled(width, height, breath):
    image = Image.new("1", (width, height))
    d = ImageDraw.Draw(image)
    head = height * 2 // 3
    d.ellipse((head // 2, 2 - breath, width - 1, height + 3), fill=1)  # back
    d.arc((head, height // 2, width - 4, height + 6), 200, 350, fill=0)  # leg
    top = height - head
    d.ellipse((-1, top - 1, head + 5, height + 1), fill=0)  # gap around the head
    d.ellipse((0, top, head + 3, height), fill=1)
    for x in (1, head - 3):  # ears
        d.polygon([(x, top + 3), (x + 2, top - 3), (x + 5, top + 2)], fill=1)
    eye = top + head // 2
    for x in (head // 4, head * 3 // 4):
        d.line([(x - 1, eye), (x, eye + 1), (x + 1, eye + 1), (x + 2, eye)], fill=0)
    d.rectangle((head // 2 + 1, eye + 3, head // 2 + 2, eye + 3), fill=0)
    return image


# ---- Box, before the kitten comes out ----


def box(lean, eyes):
    image = Image.new("1", (34, 26))
    d = ImageDraw.Draw(image)
    d.rectangle((4 + lean, 10, 29 + lean, 25), outline=1)
    d.line([(4 + lean, 10), (0 + lean // 2, 5)], fill=1)
    d.line([(29 + lean, 10), (33, 5)], fill=1)
    d.line([(4 + lean, 14), (29 + lean, 14)], fill=1)
    d.line([(16 + lean, 14), (16 + lean, 20)], fill=1)
    if eyes:  # someone is peeking out
        d.polygon([(9, 9), (11, 2), (15, 6), (18, 6), (22, 2), (24, 9)], fill=1)
        d.rectangle((12, 7, 13, 8), fill=0)
        d.rectangle((20, 7, 21, 8), fill=0)
    return image


ICONS = {
    "icon_feed": """
        .........
        ..###..#.
        .#####.##
        #.######.
        ########.
        .#####.##
        ..###..#.
        .........""",
    "icon_cuddle": """
        .........
        .##...##.
        ####.####
        #########
        .#######.
        ..#####..
        ...###...
        ....#....""",
    "icon_play": """
        ..#####..
        .#..#..#.
        #...#...#
        #..###..#
        ###...###
        #.....#.#
        .#...#.#.
        ..#####..""",
    "icon_wash": """
        ....#....
        ...###...
        ..#####..
        .#######.
        .#.#####.
        .#..####.
        ..#####..
        ...###...""",
    "icon_sleep": """
        ...###...
        ..###....
        .###.....
        .###.....
        .###....#
        .####..##
        ..######.
        ...####..""",
    "icon_snake": """
        .........
        .#####...
        .#...#.#.
        .#...#...
        .#...####
        .#......#
        .#..#####
        .........""",
    "icon_memory": """
        .##.##.##
        .##.##.##
        .........
        .##.##.##
        .##.##.##
        .........
        .##.##.##
        .##.##.##""",
    "icon_stats": """
        .......##
        .......##
        ....##.##
        ....##.##
        .##.##.##
        .##.##.##
        .##.##.##
        .........""",
    "icon_exit": """
        .........
        .##...##.
        ..##.##..
        ...###...
        ...###...
        ..##.##..
        .##...##.
        .........""",
}

PROPS = {
    "crown": """
        #....#....#
        ##..###..##
        ###########
        #.##.#.##.#
        ###########""",
    "heart": """
        .##.##.
        #######
        #######
        .#####.
        ..###..
        ...#...""",
    "zed": """
        #####
        ...#.
        ..#..
        .#...
        #####""",
    "ball": """
        ..####..
        .##..##.
        ##....##
        #.####.#
        #.####.#
        ##....##
        .##..##.
        ..####..""",
    "poop_0": """
        .....#....
        ....##....
        ...####...
        ..##.###..
        ..######..
        .###..###.
        ##########
        .########.""",
    "poop_1": """
        ....#.....
        ....##....
        ...####...
        ..###.##..
        ..######..
        .###..###.
        ##########
        .########.""",
    "bubble": """
        ..###..
        .#...#.
        #.#...#
        #.....#
        #.....#
        .#...#.
        ..###..""",
    "bubble_small": """
        .##.
        #..#
        #..#
        .##.""",
    "bowl_0": """
        ....##.###.##...
        ..############..
        ################
        .##############.
        .##..######..##.
        ..############..""",
    "bowl_1": """
        ................
        .....##..###....
        ################
        .##############.
        .##..######..##.
        ..############..""",
    "bowl_2": """
        ................
        ................
        ################
        .##############.
        .##..######..##.
        ..############..""",
    "puff": """
        #.#..#.#
        .#....#.
        #......#
        ........
        #......#
        .#....#.
        #.#..#.#""",
    "apple": """
        .##.
        ####
        ####
        .##.""",
    "head": """
        #.....#..
        ##...##..
        #######..
        #.###.#..
        #.###.#..
        #######..
        .##.##...
        ..###....""",
}


def build():
    base = cat_frames()
    calm, low = base[0], base[5]
    s = {f"cat_idle_{i}": f for i, f in enumerate(base)}
    s["cat_happy_0"] = cat_face(base[1], "happy", down=1)
    s["cat_happy_1"] = cat_face(base[4], "happy", down=1)
    s["cat_eat_0"] = cat_face(calm, "keep", "open")
    s["cat_eat_1"] = cat_face(low, "happy", down=2)
    s["cat_angry_0"] = cat_face(low, "angry", down=2)
    s["cat_angry_1"] = cat_face(base[6], "angry", down=2)
    s["cat_wash_0"] = cat_face(base[1], "closed", down=1)
    s["cat_wash_1"] = cat_face(low, "closed", down=2)
    s["cat_play_0"] = base[7]
    s["cat_play_1"] = cat_face(base[4], "happy", "open", down=1)
    s["cat_sleep_0"], s["cat_sleep_1"] = curled(40, 21, 0), curled(40, 21, 1)

    for i, tail in enumerate((0, 1, 2, 1)):
        s[f"kitten_idle_{i}"] = kitten(tail)
    s["kitten_idle_4"] = kitten(0, "closed")
    s["kitten_happy_0"], s["kitten_happy_1"] = kitten(0, "happy"), kitten(2, "happy")
    s["kitten_eat_0"], s["kitten_eat_1"] = kitten(1, "wide", "open"), kitten(1, "happy")
    s["kitten_angry_0"], s["kitten_angry_1"] = kitten(2, "angry"), kitten(1, "angry")
    s["kitten_wash_0"], s["kitten_wash_1"] = kitten(0, "closed"), kitten(1, "closed")
    s["kitten_play_0"], s["kitten_play_1"] = kitten(0, "wide"), kitten(2, "happy", "open")
    s["kitten_sleep_0"], s["kitten_sleep_1"] = curled(28, 15, 0), curled(28, 15, 1)

    s["box_0"], s["box_1"], s["box_2"] = box(0, False), box(-2, False), box(2, False)
    s["box_3"] = box(0, True)
    for name, text in {**ICONS, **PROPS}.items():
        s[name] = art(text)
    return s


def c_code(sprites):
    out = ["// Made with tools/make_pet_sprites.py, so do not edit by hand.", "#pragma once", "", '#include "display.h"', ""]
    for name, image in sprites.items():
        w, h = image.size
        data = [
            sum(bool(image.getpixel((x, page * 8 + b))) << b for b in range(8) if page * 8 + b < h)
            for page in range((h + 7) // 8)
            for x in range(w)
        ]
        out.append(f"static const uint8_t PROGMEM {name}_data[] = {{")
        out += ["    " + " ".join(f"0x{b:02x}," for b in data[i : i + 16]) for i in range(0, len(data), 16)]
        out += ["};", f"static const sprite_t {name} = {{{w}, {h}, {name}_data}};", ""]
    return "\n".join(out)


def preview(sprites, path):
    scale, cols = 4, 8
    cell = (56 * scale, 48 * scale)
    sheet = Image.new("RGB", (cols * cell[0], -(-len(sprites) // cols) * cell[1]), (0, 0, 40))
    d = ImageDraw.Draw(sheet)
    for i, (name, image) in enumerate(sprites.items()):
        x, y = i % cols * cell[0], i // cols * cell[1]
        sheet.paste(image.convert("RGB").resize((image.width * scale, image.height * scale), 0), (x + 4, y + 16))
        d.text((x + 4, y + 2), name, fill="yellow")
    sheet.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--preview", type=Path, help="also save all sprites as one picture")
    args = parser.parse_args()
    sprites = build()
    TARGET.write_text(c_code(sprites))
    print(f"Wrote {len(sprites)} sprites to {TARGET}")
    if args.preview:
        preview(sprites, args.preview)


if __name__ == "__main__":
    main()
