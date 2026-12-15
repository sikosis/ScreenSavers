# ScreenSavers

Native screen savers for [Haiku](https://www.haiku-os.org/), maintained and
packaged for current Haiku R1/beta6 systems.

Each screen saver lives in its own folder with its source code, configuration
panel, build files, documentation and HPKG release script. Ready-to-install
packages are available from the [GitHub Releases](https://github.com/sikosis/ScreenSavers/releases)
page.

## Screen savers and releases

| Screen saver | Description | Package version | Release |
| --- | --- | ---: | --- |
| [BeWake](BeWake/) | A colourful fading wake stretched between two independently bouncing points. | 1.2.0-1 | [Release](https://github.com/sikosis/ScreenSavers/releases/tag/BeWake) · [x86_64 HPKG](https://github.com/sikosis/ScreenSavers/releases/download/BeWake/bewake_screensaver-1.2.0-1-x86_64.hpkg) |
| [BinaryClock](BinaryClock/) | A binary-coded decimal clock with optional ttfx effects and LED-style bit columns. | 1.0.0-1 | Not yet released |
| [BrainWash](BrainWash/) | Layered mathematical colour fields with continuously cycling palettes. | 1.4.0-1 | Not yet released |
| [GodzillaCity](GodzillaCity/) | A top-down pixel city under siege by a giant monster that smashes buildings and breathes blue fire. | 1.0.0-1 | Not yet released |
| [KanjiSaver](KanjiSaver/) | Large, randomly coloured Japanese kanji with selectable CJK fonts and optional ttfx block assembly. | 1.2.1-1 | Not yet released |
| [Space](Space/) | A smooth, configurable flight through a three-dimensional star field. | 1.3.0-1 | [Release](https://github.com/sikosis/ScreenSavers/releases/tag/Space-1.3) · [x86_64 HPKG](https://github.com/sikosis/ScreenSavers/releases/download/Space-1.3/space_screensaver-1.3.0-1-x86_64.hpkg) |
| [Substrate](Substrate/) | Intersecting straight and circular cracks deposit translucent coloured sand into crystalline patterns. | 1.1.0-1 | [Release](https://github.com/sikosis/ScreenSavers/releases/tag/Substrate-v1.0) · [x86_64 HPKG](https://github.com/sikosis/ScreenSavers/releases/download/Substrate-v1.0/substrate_screensaver-1.1.0-1-x86_64.hpkg) |
| [ttfx-text](ttfx-text/) | Configurable block text animated with nine native visual effects. | 1.0.0-1 | [Release](https://github.com/sikosis/ScreenSavers/releases/tag/ttfx-text-v1.0) · [x86_64 HPKG](https://github.com/sikosis/ScreenSavers/releases/download/ttfx-text-v1.0/ttfx_text_screensaver-1.0.0-1-x86_64.hpkg) |
| [ttfx-time](ttfx-time/) | A full-screen block clock with rotating text effects, colour palettes and 12- or 24-hour time. | 1.0.0-1 | [Release](https://github.com/sikosis/ScreenSavers/releases/tag/ttfx-time-v1.0) · [x86_64 HPKG](https://github.com/sikosis/ScreenSavers/releases/download/ttfx-time-v1.0/ttfx_time_screensaver-1.0.0-1-x86_64.hpkg) |

Release versions in the table are taken from the published HPKG filenames. A
release title or tag may use a shortened version label.

## Screen saver previews

<table>
  <tr>
    <td width="50%" align="center">
      <a href="BeWake/"><img src="BeWake/BeWake.png" alt="BeWake screen saver preview"></a><br>
      <strong>BeWake</strong>
    </td>
    <td width="50%" align="center">
      <a href="BrainWash/"><img src="BrainWash/BrainWash.png" alt="BrainWash screen saver preview"></a><br>
      <strong>BrainWash</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <a href="KanjiSaver/"><img src="KanjiSaver/KanjiSaver.png" alt="KanjiSaver screen saver preview"></a><br>
      <strong>KanjiSaver</strong>
    </td>
    <td width="50%" align="center">
      <a href="Space/"><img src="Space/Space.png" alt="Space screen saver preview"></a><br>
      <strong>Space</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <a href="Substrate/"><img src="Substrate/Substrate.png" alt="Substrate screen saver preview"></a><br>
      <strong>Substrate</strong>
    </td>
    <td width="50%" align="center">
      <a href="ttfx-text/"><img src="ttfx-text/ttfx-text.png" alt="ttfx-text screen saver preview"></a><br>
      <strong>ttfx-text</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <a href="ttfx-time/"><img src="ttfx-time/ttfx-time.png" alt="ttfx-time screen saver preview"></a><br>
      <strong>ttfx-time</strong>
    </td>
    <td width="50%" align="center">
      <a href="BinaryClock/"><img src="BinaryClock/BinaryClock.png" alt="BinaryClock screen saver preview"></a><br>
      <strong>BinaryClock</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <a href="GodzillaCity/"><img src="GodzillaCity/GodzillaCity.png" alt="GodzillaCity screen saver preview"></a><br>
      <strong>GodzillaCity</strong>
    </td>
    <td width="50%"></td>
  </tr>
</table>

## Installing a release

Download the HPKG for the screen saver you want, then open it with HaikuDepot
or install it from Terminal:

```sh
pkgman install /path/to/downloaded-package.hpkg
```

Open **Preferences → ScreenSaver** and select the newly installed screen saver.

If you previously installed an unpackaged development copy, remove it from
`~/config/non-packaged/add-ons/Screen Savers` first. An unpackaged copy can
shadow the version supplied by the HPKG.

## Building from source

Builds must be performed on Haiku with the development tools installed. Enter
the selected project folder and build its native add-on:

```sh
cd Space
make -C src
```

Projects with a `tests` folder can run their portable test suite first:

```sh
make -C tests test
```

To create an installable HPKG, run the project-owned release script:

```sh
./build-package.sh
```

See the README inside each project folder for its complete build, testing and
attribution details.

## Repository layout

- `BeWake`, `BinaryClock`, `BrainWash`, `GodzillaCity`, `KanjiSaver`, `Space`,
  `Substrate`, `ttfx-text` and `ttfx-time` contain the maintained screen savers.
- [Confetti](Confetti/) is a native saver inspired by CodexBar's quota reset
  celebration.
- `BeWake-Original` preserves the original BeWake source for reference and is
  not a separate release.
- `BrainWash/BrainWash-Old` preserves the original BrainWash source for
  reference and is not a separate release.
- `KanjiSaver-Original` preserves the original KanjiSaver source for reference
  and is not a separate release.
- `Space-Original` preserves the original Space source for reference and is not
  a separate release.

## Licences

Licensing and attribution vary by project. Consult the README and licence file
inside each screen saver folder before redistributing its source or package.
