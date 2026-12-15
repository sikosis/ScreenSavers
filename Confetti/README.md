# Confetti

Confetti is a native Haiku screen saver inspired by [CodexBar's quota reset
celebration](https://github.com/steipete/CodexBar/pull/4536). Two fans of white
tracers sweep in opposite directions from near the top-right corner. Each
tracer pops into coloured paper that tumbles off screen against a dark
background. The cycle repeats every 8.5 seconds at normal speed.

Use **Animation speed** in ScreenSaver Preferences to slow the motion to
half speed or increase it to 1.8×. The preview responds as you drag, and
ScreenSaver saves your selection.

On Haiku with the development tools installed, run `make -C src install`
from this folder. Reopen **Preferences → ScreenSaver** and select **Confetti**.

Run the portable animation tests with `make -C tests test`.

On Haiku, run `./build-package.sh` to test, build and create an HPKG under
`dist/`. If `umami` is on your PATH, the script publishes the verified
package from that directory.
