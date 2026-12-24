# Pet test

A test version of the firmware with a virtual cat and six games. It has everything from the normal version, which stays as it is.

![A day with the cat](../../../docs/pet_test.gif)

Copy [firmware/tofuzero_pet_test.uf2](../../../firmware/tofuzero_pet_test.uf2) to the keyboard to try it, or build it with `make tofuzero:pet_test`. To go back, copy the normal `tofuzero_vial.uf2`. Save your VIAL layout first, because switching versions resets it. Your cat and high scores from an older test version are kept.

## Opening it

Hold the knob and choose **Pet** or **Games**. Hold the knob again to leave. VIAL also has keys for the pet, the games, Snake and Memory in the **User** tab.

## Your cat

It starts in a box. Press 10 keys and it jumps out, and you give it a name. After that it lives its own life in its room: it eats, washes, naps, looks out of the window and comes to look at you once it trusts you.

Turn the knob to choose what to do, and press to do it. Keys keep doing their normal job.

| | |
|---|---|
| **Feed** | Fills the bowl. **Every key you press while you work also adds a little food**, and the cat walks over to eat when it is hungry |
| **Pet** | Turn the knob slowly to stroke it. It closes its eyes, purrs, and the keys glow. **When its ears go flat, press to stop**, or it bites |
| **Play** | Turn the knob to move the feather. Let the cat get close, then keep the feather near where it was when it jumps. A feather that hangs still is boring |
| **Clean** | Cleans the room and the cat |
| **Vet** | For when it is ill. It needs two doses, ten minutes apart |
| **Games** | Opens the list of games |
| **About** | Its needs, trust, character, gifts and name. Turn for the next page |

### Trust

Trust goes from no hearts to five. It grows when you pet, play, clean, feed it when it is hungry, and simply work next to it. Bites and neglect lower it. A cat that trusts you can be stroked for longer and brings gifts. There are six to collect.

When it looks at you and slowly closes its eyes, it says that it likes you. Press the knob to blink back.

### Character

Every kitten is born different: it loves food, playing, cuddles or sleep, or it is a bit shy. You find out which when it trusts you.

### Needs

It gets hungry and bored in about five hours. Needs hardly change while the screen is off, and stop when the keyboard has no power, so you can go away without worry. The key screen shows for a few seconds what is going on, such as "Miso is hungry", and then a small cat with a "!" until you help. After an hour of an empty stomach or a very dirty room it becomes ill. **It never dies.**

It grows into a young cat at 150 points, a cat at 500 and a king at 2500. A key press is 1 point, and care and games give more. It doesn't grow while it is grumpy, ill or asleep.

![Screens of the cat and the games](../../../docs/pet_test.png)

## The games

![The four arcade games](../../../docs/pet_games.gif)

Playing makes the cat happier and helps it grow. Each game saves your best score. Press the knob to start or pause.

- **Snacks:** food falls from the sky. Turn the knob to catch it, and avoid the bombs. You have three hearts.
- **Clouds:** the cat bounces from cloud to cloud. Turn the knob to steer. Dotted clouds vanish after one bounce, a fish is worth 3, and leaving on one side brings you back on the other.
- **Run:** press any key to jump over cucumbers and the vacuum cleaner. Press again in the air for a second jump. A fish is worth 3. There is no pause, because the knob jumps too.
- **Mice:** each key is a hole. Press the green keys before the mouse hides, and leave the red dog alone. You have three hearts.
- **Snake:** turn the knob to steer, or use the four lit keys around the middle one.
- **Memory:** watch the lights and press the same keys in the same order. Each round adds one. The screen shows the same pattern, so it also works with the lights off.

## Files

| File | What it has |
|---|---|
| `pet.c` | Needs, trust, health and growth. The numbers to tune are at the top |
| `cat.c` | What the cat decides to do, and its animations |
| `pet_touch.c` | Petting, the feather and the slow blink |
| `pet_name.c` | Choosing a name |
| `pet_screen.c` | The room, the actions and the About pages |
| `games.c` | The list of games |
| `arcade.c` | What the arcade games share: lives, score, pause and lights |
| `game_*.c`, `snake.c`, `memory.c` | One file for each game |
| `app.c` | Connects them to the knob, menu, screen and lights |
| `sprites.h` | The pictures, made with `tools/make_pet_sprites.py` |
