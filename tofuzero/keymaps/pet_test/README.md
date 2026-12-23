# Pet test

A test version of the firmware with a virtual pet and two games. It has everything from the normal version, which stays as it is.

![Screens of the pet and the games](../../../docs/pet_test.png)

Copy [firmware/tofuzero_pet_test.uf2](../../../firmware/tofuzero_pet_test.uf2) to the keyboard to try it, or build it with `make tofuzero:pet_test`. To go back, copy the normal `tofuzero_vial.uf2`. Save your VIAL layout first, because switching versions resets it.

## Opening it

Hold the knob and choose **Pet**, **Snake** or **Memory**. Hold the knob again to leave. VIAL also has a key for each of them in the **User** tab.

## The pet

It starts in a box. Press 10 keys and it comes out.

- **Every key you press feeds it a little**, also while you work. Keys keep doing their normal job on the pet screen.
- Turn the knob to choose what to do and press to do it: feed, cuddle, play, wash, sleep, play a game or see how it is doing.
- It gets hungry and bored in about five hours, and needs a wash after a few. It naps by itself when it is tired.
- If you ignore it, it gets grumpy, and the small cat at the top of the key screen blinks with a "!". It never dies.
- It grows from kitten to cat at 200 points and to king cat at 1500. A key press is 1 point, care is 3, and games give up to 30. It doesn't grow while it is grumpy or asleep.
- After 30 seconds without input it appears on the screen, in place of the normal cat.

Time only passes while the keyboard has power. The pet is saved after care, after games and every 10 minutes.

## The games

- **Snake:** turn the knob to steer, or use the four lit keys around the middle one. Press the knob to start or pause.
- **Memory:** watch the lights and press the same keys in the same order. Each round adds one. The screen shows the same pattern, so it also works with the lights off.

## Files

| File | What it has |
|---|---|
| `pet.c` | Needs, moods and growth. The numbers to tune are at the top |
| `pet_screen.c` | Animations and the pet screen |
| `snake.c`, `memory.c` | The games |
| `app.c` | Connects them to the knob, menu, screen and lights |
| `sprites.h` | The pictures, made with `tools/make_pet_sprites.py` |
