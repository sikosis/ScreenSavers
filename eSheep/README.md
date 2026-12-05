# eSheep

`eSheep` is a native Haiku desktop companion inspired by Tatsutoshi Nomura's
original 1990s Windows desktop sheep and Adriano Petrucci's modern eSheep
revival. A traditional Haiku screen saver mode is planned.

The first prototype draws an original pixel sheep in a small borderless
window with a solid background. It walks along the bottom of the screen,
animates its legs and turns at the edges. Click the sheep window to quit.

## Project goals

- Render a small animated pixel sheep over the Haiku desktop.
- Use native Haiku APIs for windows, workspaces, screen geometry and input.
- Let sheep walk on screen and window edges, fall, turn around and sleep.
- Support multiple sheep and simple flock interactions.
- Provide a conventional `BScreenSaver` add-on as a self-contained mode.
- Keep the simulation and animation state independent of the Haiku user
  interface so that behaviour can be tested on other hosts.
- Investigate a documented character format for additional companions without
  assuming compatibility with third-party XML files or artwork.

## Proposed layout

- `src/` — portable companion engine and Haiku integration
- `tests/` — host-side tests for movement, collision and animation behaviour
- `assets/` — original or explicitly licensed animation assets
- `docs/` — design notes and format documentation

`src/` and `tests/` are present in this prototype.

## Initial milestones

1. Build a portable sheep state machine with walking, turning, falling and
   sleeping states.
2. Add deterministic tests for screen-edge and platform collisions.
3. Render an original placeholder sheep in a Haiku `BScreenSaver` add-on.
4. Prototype a live desktop companion using the most suitable public Haiku
   APIs, keeping private API use isolated if it proves unavoidable.
5. Add multiple sheep, window awareness and flock interactions.
6. Define packaging, configuration and a character-animation format.

## Building

From the `eSheep` project directory, run the portable movement tests:

```sh
make -C tests test
```

On Haiku with the development tools installed, build and launch the desktop
app:

```sh
make -C src
./src/eSheep
```

### Use a local walking sprite sheet

```sh
./src/eSheep /path/to/walking-sprites.png
```

Use a PNG with four equally sized square walking frames across and two rows.
Put the right-facing animation on the top row and the left-facing animation
on the bottom row, in playback order. Frames can be up to 128 pixels square.
For example, a sheet with 32-pixel frames is 128 × 64 pixels. Transparent
pixels show the companion window's solid background. To use Windows eSheep
artwork locally, arrange your walking frames in this layout first.

## Attribution and references

- Original eSheep concept and 16-bit utility: Tatsutoshi Nomura
- Modern eSheep revival: Adriano Petrucci
- [eSheep - Stray Sheep](https://esheep.petrucci.ch/)
- [Desktop Pet eSheep page](https://adrianotiger.github.io/desktopPet/Pets/esheep64/)
- [eSheep 64bit in the Microsoft Store](https://www.microsoft.com/en-au/p/esheep-64bit/9mx2v0tqt6rm)

The project is unrelated to Scott Draves's **Electric Sheep** fractal screen
saver.

## Licence and asset policy

The licence for this Haiku implementation will be selected before source code
is distributed. Original eSheep code, sprites, sounds and companion definitions
must not be copied into this repository until their licences and redistribution
terms have been verified. New placeholder artwork should be original and its
licence recorded alongside it.
