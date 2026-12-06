# eSheep

`eSheep` is a native Haiku screen saver inspired by Tatsutoshi Nomura's
original 1990s Windows desktop sheep and Adriano Petrucci's modern eSheep
revival. Select and configure it in **Preferences → ScreenSaver**.

Enable **Show a desktop snapshot** in eSheep’s settings to capture the desktop
when the full-screen saver starts. The sheep can land on captured window
tops and fall off their edges. A local sprite sheet can replace the built-in
artwork.

The sheep occasionally naps on a window ledge or at the bottom of the screen,
then gets up and resumes walking. Custom walking sheets hold their first frame
while the sheep sleeps.

The snapshot is held in memory for the current run. This option is off by
default because open documents and windows in the snapshot are visible to
anyone looking at the screen while the saver runs. The preferences preview
and failed captures use the dusk background. Window ledges require Haiku’s
private window metadata header at build time.

Every 15 minutes of a full-screen snapshot run, a short wipe covers the scene
and reveals the original capture with the sheep reset. A fresh desktop
capture is taken on the next activation.

## Project goals

- Add more idle animations.
- Support multiple sheep and simple flock interactions.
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
3. Add multiple sheep and flock interactions.
4. Define packaging and a character-animation format.

## Building

From the `eSheep` project directory, run the portable movement tests:

```sh
make -C tests test
```

On Haiku with the development tools installed, build and install the add-on:

```sh
make -C src clean && make -C src install
```

Close and reopen **Preferences → ScreenSaver** after replacing a previous
build, then select **eSheep**.

The installer checks for Haiku's `instantiate_screen_saver` entry point
before copying the binary to your personal Screen Savers folder. If
ScreenSaver still cannot load it, check the installed file and libraries from
Terminal:

```sh
addon="$HOME/config/non-packaged/add-ons/Screen Savers/eSheep"
ls -l "$addon"
nm -D --defined-only "$addon" | grep instantiate_screen_saver
ldd "$addon"
```

### Choose the sheep artwork

The Haiku installer copies `resources/eSheep64-walk-local.png` when present.
eSheep uses that sheet by default and falls back to its drawn sheep if the
default sheet is missing or unreadable.

In eSheep’s settings, select **Choose sprite sheet…** to override the default
with another local PNG. ScreenSaver saves the selection. Select **Use default
sheep** to clear it. A missing or unreadable custom sheet also uses the default.

Use a PNG with four equally sized square walking frames across and two rows.
Put the right-facing animation on the top row and the left-facing animation
on the bottom row, in playback order. Frames can be up to 128 pixels square.
For example, a sheet with 32-pixel frames is 128 × 64 pixels. Transparent
pixels show the desktop scene underneath. To use Windows eSheep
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
