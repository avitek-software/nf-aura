<!-- SPDX-License-Identifier: MPL-2.0 -->
<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/logo-dark.svg">
    <img src="docs/assets/logo-light.svg" alt="NBTFoundry" height="44">
  </picture>
</p>

<h1 align="center">Aura for NBT Manager</h1>

> **Warning: installing or modifying this software can brick your head unit. Recovery may require professional service or replacement, at your expense. Provided AS IS; use at your own risk, subject to applicable law.** [Read the risk and liability disclaimer](DISCLAIMER.md).

Calm animated scenes for the iDrive screen, made for relaxing and for the
passengers, on the [NBT App SDK](https://github.com/NBTFoundry/sdk), installed
and launched through [NBT Manager](https://github.com/NBTFoundry/manager).

It opens on a welcome, then a gallery of scenes: the chosen one stands large
in the middle, moving, and turning the knob slides the row under it, either
way round: after the last scene comes the first. The first scene is
**Spectrum**, bars that move like a spectrum analyser's. **Fireplace** plays
a photographic loop of a real hearth with optional wood crackle. Its flames
move independently of the microphone and the sound toggle. **Waterfall**
fills the screen with a photographic loop of a mountain waterfall and its
rainbow, and the optional rush of falling water; each of the two scenes remembers its own sound toggle
while the app runs.

Spectrum follows a generated, music-like signal for now: the SDK gives the
car's microphone to native programs only, and Aura is a module. The scene's
panel already has the microphone's place; when the SDK supports it, a push
there will switch between the microphone and the generated signal.

In Spectrum, open **Colour** for the colour strip below the bars. Push **Manual**,
turn to preview the hue on the bars and their reflections, then push to keep
it or press BACK to cancel. **Default blue** restores the original palette.
The card uses the same colour. The choice is saved as soon as it is confirmed
when the app has a private data directory; it does not recolour the backdrop or
Fireplace.

Automatic cabin-colour matching is not enabled. The iDrive CDS catalogue
lists `comfort.ambientColour`, but does not document how its hue and layer
values map to the active cabin lighting on the G30. Aura does not request
access to car data for an unverified colour.

## Controls

| | iDrive controller | Desktop build |
| --- | --- | --- |
| Choose a scene | turn, or tilt | arrows |
| Open the scene | push | Return |
| In a scene: choose back, the scene's control, or Spectrum's colour menu | turn | arrows |
| In a scene: show the panel, then do what is chosen | push | Return |
| Cancel a colour edit, close the strip, or return from the scene to the list | BACK | Backspace |
| Quit | BACK, held | Escape |

Settings (NBT Manager, OPTION on Aura): **Frame rate** 30 or 60 a second,
**Show FPS**, **Debug log**. The UI accent follows the car's make.

**Supported head units:** BMW NBT Evo (iDrive 6).

Not affiliated with or endorsed by BMW AG. BMW, iDrive and NBT are trademarks
of BMW AG.

## Source layout

| Folder | Holds | May use |
| --- | --- | --- |
| `src/core/` | what the app decides: the signal, the way through the screens, where the gallery's cards stand, quality, themes | the C and C++ libraries only |
| `src/scenes/<scene>/` | a scene: its logic, and its drawing in files named `*_gl` | `core/`; OpenGL ES 2 and the SDK in `*_gl` files only |
| `src/look/` | pictures computed once into pixels: the backdrop's light, the hue rail | `core/`, the C and C++ libraries |
| `src/gl/` | OpenGL ES 2 shared by the screens: shaders, a textured quad, a photographic film, a gallery card's frame, the backdrop, LVGL's display | `look/`, the SDK, LVGL |
| `src/ui/` | the panels, in LVGL widgets | `core/`, `look/`, LVGL, the SDK |
| `src/platform/` | the outside world behind small functions: frame timing, the controller, the scenes' audio output, the saved colour | `core/`, the SDK |
| `src/main.cpp` | the loop that puts them together | everything |

`tests/unit/` mirrors `src/`: `src/core/navigator.cpp` is tested by
`tests/unit/core/navigator_test.cpp`. Everything that needs no window is
there and runs under ASan and UBSan with `make unit-test`;
`tests/test_aura.py` starts the built app as NBT Manager does.

## Build

LVGL is a submodule: `git submodule update --init` after cloning.

Coding agents: [AGENTS.md](AGENTS.md).

Needs the NBT App SDK next to this repository (`../sdk`, or `NBT_SDK_DIR`),
gcc, Python 3, and the X11, EGL and GLESv2 development files; Xvfb for the
tests.

```sh
make -j"$(nproc)" host test test-asan check-static-init   # host binary and tests
./build/nbt-aura-host                                    # on the desktop (X11); Escape closes it
```

The tests start the desktop build as NBT Manager does: a health check without
a window, then a launch under Xvfb. The package test needs NBT Manager's
checkout (`../manager`, or `NBT_MGR_DIR`) with `nbt-verify` built
(`make -C ../manager host`); it is skipped without.

Head unit, with the NBT toolchain (`make -C ../sdk toolchain` once):

```sh
make -j"$(nproc)" module                              # build/nbt-aura.so
make vm-test                                          # in the SDK's VM
make APP_KEY=/path/to/apps-signing-key.pem package    # build/aura-<version>.nbt
```

`release/package.args` describes the package: the id, the capabilities and
the settings. `release/sdk.ref` is the SDK commit CI and releases build
against. `make notice` writes `legal/NOTICE.txt`; `make test` fails when it
lags.

## Your own key

Without NBTFoundry's apps key, sign with a key of your own and add it to your
car once (an NBT Manager with developer keys):

```sh
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out ~/.nbt/aura-key.pem  # keep it private
openssl pkey -in ~/.nbt/aura-key.pem -pubout -out release/developer-public.pem
make APP_KEY=~/.nbt/aura-key.pem package
```

- **On the car:** copy `release/developer-public.pem` to the phone; in the
  NBT Manager app, Car › Manage › Developer keys › Pick a key file, then
  confirm the same fingerprint on the car. Packages signed with that key then
  install from the phone.
- **Releases from CI:** the private key, base64, as `APPS_SIGNING_KEY` in the
  `release` environment, and `public-key: release/developer-public.pem` under
  `with:` in `.github/workflows/release.yml`.

## The form

An application reaches the head unit in one of three forms. `FORM` in the
`Makefile` names it; `vm-test` and `package` follow it.

| `FORM` | For | Builds | Package |
| --- | --- | --- | --- |
| `module` (the default) | code that is not GPL or LGPL: NBT Manager's `nbt-runner` loads it into its own process | `make module`, `build/nbt-aura.so` | bridge 1.7, `runner` |
| `guest` | GPL or LGPL code, even one file: `nbt-runner` starts it as its child process | `make guest`, `build/nbt-aura.guest` | bridge 1.7, `runner` |
| `native` | a program that needs the car's own libraries, other processes or sockets, without the runner: NBT Manager starts it itself | `make native native-check`, `build/nbt-aura-native` | bridge 1.5, no `runner` |

For another form than `module`: set `FORM` in the `Makefile` and the last two
lines of `.github/workflows/release.yml`; for `native`, also move
`release/native.args`'s lines into `release/package.args`. `APP_LICENSE` in
the `Makefile` names the licence of every linked object: the link refuses GPL
or LGPL code in a module.

## Releases

`.github/workflows/ci.yml` runs the host tests, the same under ASan/UBSan and
the head-unit builds on every push and pull request. A `vX.Y.Z` tag runs
`.github/workflows/release.yml`: NBT Manager's application release workflow
builds the payload, signs it with the apps key after a maintainer approves
the run (the `release` environment, secret `APPS_SIGNING_KEY`) and publishes
`aura-X.Y.Z.nbt`, sequence `X*1000000 + Y*1000 + Z`. Before the tag, write
`release/notes/X.Y.Z.md`: what the release changes for a car owner (headings
`### New`, `### Improved`, `### Fixed`, `### Changed`, `### Good to know`). The
build fails without it, and it tops the release's page.

## License

Copyright (c) 2026 Fabien Poussin. Original code, tests, build scripts and
documentation are licensed under **MPL-2.0**; see [LICENSE](LICENSE).

Original NBTFoundry logos and artwork are MPL-2.0; copyright permission for
artwork does not grant trademark rights or imply endorsement by BMW AG.

See [legal/README.md](legal/README.md) for third-party license notices.
The [Fireplace footage](legal/fireplace.txt) is adapted from *Kaminfeuer*
by Larvis and remains licensed under CC BY-SA 4.0. The crackle is an excerpt of
Joseph Sardin's *Fireplace 5* from BigSoundBank.com, dedicated to the public
domain (CC0 1.0). The [Waterfall footage](legal/waterfall.txt) is the author's own recording.
Its rush is an excerpt of Joseph Sardin's *Mountain Stream #7* from
BigSoundBank.com, dedicated to the public domain (CC0 1.0).

### Application artwork

Keep the app's artwork and its license in its own repository, for example
`release/icon.svg`, `release/icon.png`, and `release/ICON-LICENSE.md`. Export a
non-interlaced 256 x 256, 8-bit RGBA PNG, at most 128 KiB. Add these arguments to
the package description (with a Manager packaging workflow that supports icons):

```text
--icon
release/icon.png
--name
My app
```

The signed `.nbt` stores these as `nbt/icon.png` and `nbt/name.txt`. They follow
normal asset installation, updates and rollback. Old packages without artwork
still install and show a letter fallback. The website catalog references the
repository path with `iconSource`; it copies the release tag's PNG directly.
