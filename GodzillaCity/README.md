# GodzillaCity

`GodzillaCity` is a native Haiku screen saver that renders a top-down pixel-art
city while a giant monster wanders through it. Buildings collapse into rubble,
fires spread, smoke drifts across the streets and, if you leave it enabled, a
military response sends tanks and jet aircraft after the monster.

![GodzillaCity screen saver](GodzillaCity.png)

The simulation lives in a portable C++17 engine with no Haiku dependencies, so
its city generation and monster behaviour can be tested on any host. The screen
saver only adds the Haiku view, settings panel and drawing code.

## Features

- Top-down pixel city with a road grid, kerbs, dashed lane markings, zebra
  crossings, manholes, pavements, parks and trees
- Full-block upright façade sprites with varied office, apartment, warehouse
  and art-deco styling, rooflines, windows, doors, signs and cast shadows
- A giant monster that walks toward buildings, smashes them and breathes a
  cone of layered blue flame
- Destructible buildings that leave rubble, fires and drifting smoke
- Cars with wheels, windscreens, mirrors, headlights and glazed roofs that drive
  the streets and are crushed on contact
- Optional military response with detailed tanks, jet attack passes, missiles
  and shell explosions
- Day and night palettes with street lights and car headlights
- Configurable rampage speed, fire, city density and pixel size
- “Build a new city” button for a fresh layout
- Bounded particle and vehicle pools to keep CPU use predictable
- Flicker-free double-buffered rendering at 30 frames per second
- Deterministic, host-testable city generation
- Haiku R1/beta6-compatible build and HPKG packaging

## Settings

| Setting | Range | Default | Effect |
| --- | ---: | ---: | --- |
| Rampage speed | 1–10 | 5 | How quickly the monster walks and attacks |
| Fires and explosions | 0–10 | 7 | Chance of fires and how readily they spread |
| City density | 1–10 | 7 | How many city blocks become buildings rather than parks |
| Pixel size | 4–24 | 10 | Size of each city cell in screen pixels |
| Night city | On/Off | On | Switch between the night and day palettes |
| Military response | On/Off | On | Spawn tanks and attacking jets |
| Traffic | On/Off | On | Cars drive along the road grid |
| Build a new city | Button | — | Regenerate the city with a new random seed |

Changing city density or pixel size regenerates the city because both affect
its layout. Rampage speed, fire, night, military and traffic apply live.

## How it works

The screen saver fills the view with a top-down road grid and divides the
remaining space into blocks. Each block becomes either a building or a park
with grass and trees. Buildings are drawn as upright façade sprites on the map,
giving the city a hybrid board-game perspective. Buildings are tracked as whole
structures and collapse into rubble after enough of their footprint has taken
structural damage.

The monster picks a nearby surviving building as its target, turns toward it and
smashes the cells around its body as it moves. Every few seconds it stops and
breathes a cone of blue flame down the street ahead, which can destroy several
buildings at once. Tanks drive the roads and fire shells while jets make fast
attack passes and launch missiles at the monster.

Particles, fires, vehicles and shells each have a fixed upper bound. The engine
clamps frame deltas, so a paused or delayed screen saver cannot produce a large
simulation step.

## Building and testing

Run the portable engine tests:

```sh
make -C tests test
```

Build the native screen saver on Haiku with the development tools installed:

```sh
make -C src
```

Install an unpackaged development copy:

```sh
mkdir -p "/boot/home/config/non-packaged/add-ons/Screen Savers"
cp src/GodzillaCity "/boot/home/config/non-packaged/add-ons/Screen Savers/GodzillaCity"
screen_blanker GodzillaCity
```

Then open **Preferences → ScreenSaver** and select **Godzilla City**.

## Packaging

Create and verify an installable package on Haiku:

```sh
./build-package.sh
```

The script runs the tests, performs a clean native build and creates
`dist/godzilla_city_screensaver-1.0.0-1-<architecture>.hpkg`.

Install it with HaikuDepot or from Terminal:

```sh
pkgman install dist/godzilla_city_screensaver-1.0.0-1-$(getarch).hpkg
```

Remove any copy from
`/boot/home/config/non-packaged/add-ons/Screen Savers` before testing the
packaged version, otherwise the unpackaged add-on may shadow it.

## Source layout

- `src/GodzillaCityEngine.*` — portable city generation and simulation
- `src/GodzillaCity.*` — Haiku screen saver, rendering and effects
- `src/GodzillaCityConfigView.*` — settings panel
- `tests/` — host-side engine tests

## Version and licence

- Version: 1.0.0
- Licence: MIT
