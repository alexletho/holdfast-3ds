# Holdfast

A match-3 tower defense game for the Nintendo 3DS and 2DS: **cats vs mice**. It is a port of the Game Boy Advance version (alexletho/holdfast-gba), with the same rules, redrawn art, both screens and touch controls.

By day you push tiles around to build cats. At night mice swim up from the sea, and your cats have to hold the cattery wall. How many days can you last?

<p>
  <img src="docs/title.png" width="24%" alt="Title screen">
  <img src="docs/day.png" width="24%" alt="Building cats by day">
  <img src="docs/night.png" width="24%" alt="Mice attacking at night in a storm">
  <img src="docs/reward.png" width="24%" alt="Choosing a reward after the Rat King">
</p>

It runs on a 3DS or 2DS with custom firmware (as a `.cia` from the home menu, or a `.3dsx` from the Homebrew Launcher) and in 3DS emulators such as Azahar.

## How to play

- **Day:** you get 7 to 10 moves. Push a tile one step to swap it with its neighbour. Three of a kind merge into one tile, one level up:
  - 3 Yarn make a **Tower Cat**, which hits mice on its cell and the 8 around it.
  - 3 Catnip make a **Gun Cat**, which fires along its row.
  - 3 Feathers make an **Archer Cat**, which shoots down its lane and out over the sea.
  - 3 Ice Cubes make an **Ice Cat**, which slows mice. Push one into the sea to make an Iceberg.
  - 3 Coins make a **Chest**, which opens for extra moves.
  - Three cats of the same level make one of the next level, up to IV.
- **Night:** Mice, Shrews and Rats come up the 7 lanes. Each one that reaches the wall costs hearts.
- **Every 7th night** the Rat King comes. Beat it to pick a reward. Some weeks also bring an event, such as Fog, Full Moon, Bounty Week, Earthquake or Festival.

| Button | Action |
| --- | --- |
| A | Pick up / put down a tile. At night, change the speed. |
| D-pad | Move |
| B (hold) | See a cat's range and what it can merge with |
| L | Undo |
| R twice | Start the night |
| START | Menu |
| Touch screen | Undo, Start night, Menu, night speed, rewards and every menu item |

The game saves to the SD card (`/3ds/Holdfast/`). There's a full *How to Play* guide on the title screen.

## Building

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the 3DS packages (`3ds-dev`: devkitARM, libctru, citro2d), installed in `/opt/devkitpro`. Then run:

```sh
3ds/tools/build.sh        # builds 3ds/holdfast.3dsx
3ds/tools/build.sh cia    # also packs 3ds/holdfast.cia for the home menu
```

The `.cia` also needs [makerom](https://github.com/3DSGuy/Project_CTR) and [bannertool](https://github.com/diasurgical/bannertool); the script looks for them in `~/Library/Application Support/holdfast-3ds-tools` (or `$HOLDFAST_3DS_TOOLS`), then on the `PATH`. The script also works from a folder whose path has spaces.

### Tests and tools (run on your computer, with a C compiler)

```sh
make test3ds    # the 3DS code's tests: session, saving, animation, effects, audio, tips
make test       # the shared game rules tests
```

`3ds/tools/build.sh script` builds a version that plays a list of button presses from the SD card and saves screenshots, and `3ds/tools/emu_run.sh` runs it in Azahar. `3ds/tools/build.sh stress` builds a worst-case night for measuring speed. The checklist for testing on a console is in `docs/superpowers/specs/2026-12-06-3ds-milestone-4-console-checklist.md`.

### Art

All graphics are drawn in code by the Swift tool in `tools/asset-generator` (needs macOS). It writes the sprite sheets in `3ds/gfx` and the animation tables in `3ds/source/rigdata.c`:

```sh
make art3ds
```

The generated files are committed, so you only need this if you change the art.

## Project layout

| Path | What it holds |
| --- | --- |
| `source/game.c`, `game.h`, `texts.c` | Game rules and wording, shared with the GBA version. No hardware code, so it is easy to test. |
| `3ds/source/session.c` | Input, menus and game flow on the 3DS |
| `3ds/source/fieldview.c`, `dash.c`, `menus.c` | The top screen (the field) and the bottom screen (dashboard, menus, touch buttons) |
| `3ds/source/puppet.c`, `rig.c`, `fx.c`, `weather.c`, `light.c` | Animated cats and mice, effects, weather and lighting |
| `3ds/source/synth.c`, `audio.c` | Music and sound effects, mixed in software |
| `3ds/gfx`, `3ds/cia` | Sprite sheets, the home-menu banner and the CIA settings |
| `tests/` | Rules tests and the 3DS tests |
| `tools/asset-generator` | The Swift art tool |

## Credits and legal

Holdfast is an independent fan-made homebrew game. All of its code, pixel art, text font, sound effects and music were made for this project. The rules are inspired by match-3 tower defense games such as *Draggy Towers*, but Holdfast uses none of their assets, names or code, and is not affiliated with or endorsed by their makers.

Nintendo 3DS, Nintendo 2DS and Game Boy Advance are trademarks of Nintendo. This project is not affiliated with or endorsed by Nintendo. The repository contains no Nintendo code or data.

A built app also contains libctru, citro2d, citro3d, devkitARM's startup code and parts of the newlib C library, each under its own license.

© 2026 alexletho. All rights reserved.
