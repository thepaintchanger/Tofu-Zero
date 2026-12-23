# Tofu-Zero

Open Source Macro Keyboard based on QMK with VIAL integration. It runs on an RP2040 Zero and comes with 1 OLED screen, 1 encoder, a 3x3 matrix, and RGB lighting.

## Components

**Required:**
- 1x Custom PCB
- 1x RP2040 Zero
- 1x OLED 128x64
- 1x Rotary Encoder with Switch
- 9x WS2812B-2020 RGB LEDs
- 9x Mechanical Switches
- 9x Rectifier Diodes

**Optional:**
- Enclosure
- Keycaps
- M2 Screws and Spacers

## Assembly Guide

### 1. Soldering the WS2812B-2020 LEDs

Start with the WS2812B-2020 LEDs as they are the only SMD components. We recommend using a heat gun soldering station or heated bed, but you can also use a soldering iron with caution.

**⚠️ IMPORTANT - LED Orientation**

The footprint displayed on the PCB may not match the actual LED orientation (especially for LEDs from AliExpress). You **must** verify the pin alignment with a multimeter before soldering.

![LED Footprint Reference](https://github.com/user-attachments/assets/748cdca5-cc81-4f36-9494-4d9022a87ade)

**Steps:**
1. Take an LED from the strip
2. Use a multimeter to identify each pin connection
3. Confirm the correct orientation with the PCB traces
4. Rotate the LED accordingly before soldering

### 2. Soldering the Diodes

Solder the diodes next, as they become difficult to access after mounting the switches.

**⚠️ Note:** Diodes are polarized! The side with the stripe must be in the correct orientation as marked on the PCB.

### 3. Mounting the OLED Screen and RP2040 Zero

You have two assembly options:

**Option A - Direct Mounting:**
1. Solder the RP2040 Zero first
2. Solder the OLED screen carefully to avoid shorts
3. Trim the pins close to the board

*Result: Screen sits close to the board*

**Option B - Elevated Mounting (Recommended):**
1. Solder 4 female pin headers to the OLED position
2. Cut the headers to appropriate height
3. Solder the RP2040 Zero
4. Mount the OLED on the headers
5. Use M2 spacers and nuts to secure the screen

*Result: Screen sits elevated above the board (looks better and easier to assemble)*

### 4. Remaining Components

Solder the rotary encoder - it only fits one way, making installation straightforward.

**You're done with assembly!** Now proceed to programming.

## Firmware

The firmware is based on QMK with VIAL, so you can change every key without programming.

![Screens of the Tofu-Zero](docs/screens.png)

### What it does

- **The screen shows what every key does** on the current layer. It follows the changes you make in VIAL.
- **The knob** changes the volume, zooms or scrolls, depending on the layer. The screen shows what it is doing.
- **Press the knob** to go to the next layer. Layers without keys are skipped.
- **Hold the knob** for half a second to open the settings.
- **The lights** show the colour of the layer. Keys without a function stay dark, and a key flashes white when you press it.
- After 30 seconds the screen shows an animation. After 5 minutes the screen and lights go off until you touch the keyboard.

### Layers

| Layer | Keys | Knob |
|---|---|---|
| MEDIA | Previous, play, next / mute, screenshot, calculator / files, show desktop, lock | Volume |
| EDIT | Undo, redo, find / cut, copy, paste / select all, save, screenshot | Zoom |
| OBS | F13 to F21, for scenes and other OBS hotkeys | Volume |
| MACRO | Macros M0 to M8, which you record in VIAL | Scroll |

The shortcuts in EDIT, and screenshot, desktop and lock, detect Windows, macOS or Linux and send the right keys for it.

To use the OBS layer, open **Settings > Hotkeys** in OBS, click a scene and press a key on the Tofu-Zero.

### Settings

Turn the knob to choose, press to change, turn to adjust and press again to save. Any other key closes the menu.

| Setting | What it changes |
|---|---|
| Lights | Light effect, or off. "Layers" gives each layer its own colour |
| Colour, Bright, Speed | Look of the light effect |
| Screen | Brightness of the screen |
| Idle | Cat, disc, or keep showing the keys |
| Sleep | When the screen and lights go off |
| Update | Restarts the keyboard so that you can copy new firmware to it |

### Changing the keys with VIAL

1. Install VIAL from [https://get.vial.today/](https://get.vial.today/) and plug in the keyboard.
2. Change keys, the knob, macros, tap dances and combos. The knob button is the separate key on the right.
3. The Tofu-Zero's own keys, such as Copy, Knob and Menu, are in the **User** tab.
4. If VIAL asks you to unlock the keyboard, hold the left and right keys of the middle row.

The "Layers" light effect can only be chosen in the settings of the keyboard, because VIAL has a fixed list of effects.

### Installing the firmware

Installing a new version can reset your VIAL layout, so save it first with **File > Save current layout**.

1. Download [firmware/tofuzero_vial.uf2](firmware/tofuzero_vial.uf2).
2. Start the bootloader in one of these ways:
   - Hold the knob and choose **Update** (from version 2.0).
   - Hold the BOOT button on the RP2040 Zero while you plug it in.
   - Hold the first key (top left) while you plug it in.
3. A drive called RPI-RP2 appears. Copy the `.uf2` file to it, and the keyboard restarts.

### Building it yourself

1. Install [QMK MSYS](https://msys.qmk.fm/) and get [vial-qmk](https://github.com/vial-kb/vial-qmk) with its submodules.
2. Copy the `tofuzero` folder to `vial-qmk/keyboards/`.
3. In the `vial-qmk` folder, run:

```bash
make tofuzero:vial
```

The result is `tofuzero_vial.uf2` in the same folder.

| To change | Edit |
|---|---|
| Default keys, layer names and layer colours | `tofuzero/keymaps/default/keymap.c` (the VIAL version uses the same file) |
| Names of keys on the screen | `tofuzero/labels.c` |
| Layout of the screen | `tofuzero/display.c` |
| Knob, settings and shortcuts | `tofuzero/tofuzero.c` |

### Test version with a pet and games

There is a test version with a virtual pet, Snake and a memory game. See [tofuzero/keymaps/pet_test](tofuzero/keymaps/pet_test/README.md).

### Your own animation

You need [Python](https://www.python.org/) for this. It replaces the cat with your own GIF:

```bash
pip install pillow
python tools/gif_to_animation.py my.gif cat
```

Then build the firmware again. Images with one main colour on a dark background work best. Add `--invert` for dark drawings on a light background, or use `disc` instead of `cat` to replace the disc.

## Electrical Schematic

![Circuit Diagram](https://github.com/user-attachments/assets/428d17b6-ffaf-4d72-b75a-794e290490d2)

![PCB Layout](https://github.com/user-attachments/assets/e1d5e043-dcdf-40a2-8cfe-6a1a88485f12)

## Additional Files

All project files, including PCB design files, firmware source code, and 3D models for the enclosure, can be found in the repository.

## Contributing

Contributions are welcome! Feel free to:
- Submit bug reports
- Propose new features
- Submit pull requests with improvements

## License

This project is open source. Please check the LICENSE file for details.

## Support

For questions, issues, or suggestions, please open an issue in the repository.

---

**Enjoy your Tofu-Zero macro keyboard!**
