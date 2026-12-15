# Confetti

Confetti is a native Haiku screen saver inspired by [CodexBar's quota reset
celebration](https://github.com/steipete/CodexBar/pull/4536). A centre burst
fires first, followed quickly by smaller bursts on the left and right.
The pieces overlap as they flutter down against a dark background. The
seven-second cycle repeats on its own at normal speed.

Use **Animation speed** in ScreenSaver Preferences to slow the motion to
half speed or increase it to 1.8×. The preview responds as you drag, and
ScreenSaver saves your selection.

On Haiku with the development tools installed, run `make -C src install`
from this folder. Reopen **Preferences → ScreenSaver** and select **Confetti**.

Run the portable animation tests with `make -C tests test`.
