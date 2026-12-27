<!-- SPDX-License-Identifier: MPL-2.0 -->
<p align="center">
  <img src="release/icon.png" alt="" width="96" height="96">
</p>

<h1 align="center">Aura</h1>

<p align="center">Calm animated scenes for the iDrive screen of a BMW with NBT Evo, and in beta with NBT.</p>

> **Warning: installing or modifying this software can brick your head unit. Recovery may require professional service or replacement, at your expense. Provided AS IS; use at your own risk, subject to applicable law.** [Read the risk and liability disclaimer](DISCLAIMER.md).

Aura fills the central screen with something slow and quiet to look at: for
the passengers, for a pause in a car park, for an evening. It is an
application for [NBT Manager](https://github.com/NBTFoundry/manager), built on
the [NBT App SDK](https://github.com/NBTFoundry/sdk).

<p align="center">
  <img src="docs/screenshots/gallery.jpg" alt="The gallery of scenes: Fireplace chosen in the middle, Spectrum and Waterfall smaller at either side" width="720">
</p>

## Scenes

| Scene | What it shows | Sound |
| --- | --- | --- |
| **Spectrum** | Bars that move like a spectrum analyser's, with their reflections; the colour is yours to choose | none |
| **Fireplace** | A photographic loop of a real hearth | wood crackle, on by default |
| **Waterfall** | A photographic loop of a mountain waterfall and its rainbow; only the water moves | the rush of a stream, on by default |

<p align="center">
  <img src="docs/screenshots/spectrum.jpg" alt="Spectrum: blue bars over their reflections" width="32%">
  <img src="docs/screenshots/fireplace.jpg" alt="Fireplace: flames over the logs" width="32%">
  <img src="docs/screenshots/waterfall.jpg" alt="Waterfall: water falling over red rock under a rainbow" width="32%">
</p>

The scenes open from a gallery: the chosen one stands large in the middle,
moving, and turning the controller slides the row under it, either way round.

**Do not interact with Aura while driving.** It keeps running while the car
moves, for the passengers.

## Install

From the NBT Manager app on your phone: **Apps**, then **Aura**, then approve
the install on the car's screen. The package is built from this repository's
source and signed by NBTFoundry.

Requirements: **NBT Manager** installed, on one of these head units:

| Head unit | State | Drawn by |
| --- | --- | --- |
| **NBT Evo** (iDrive 6) | Aura's first versions run on a G30 with `NBTevo_Y21432J` and NBT Manager 0.37.1 | the GPU |
| **NBT**, the one before it | **beta, from Aura 0.4.0: tested on a desktop only, not in a car yet** | the CPU: this unit's GPU cannot run Aura's shaders |

NBT Manager's own support of the NBT is
[in beta too](https://github.com/NBTFoundry/manager/blob/main/docs/original-nbt.md).
All three scenes are there. How smoothly they move on the NBT is not known
yet; when frames run late, Aura lowers its quality by itself. If you try it,
please [tell us how it goes](https://github.com/avitek-software/nf-aura/issues):
your car, NBT Manager's version, and the number **Show FPS** gives in each
scene.

If you installed a build signed with your own developer key, uninstall it
before installing from the catalogue: NBT Manager takes an update only from
the key that signed the first install. Uninstalling also clears Aura's saved
colour.

## Controls

| | iDrive controller | Desktop build |
| --- | --- | --- |
| Choose a scene | turn, or tilt | arrows |
| Open the chosen scene | push | Return |
| In a scene: show its bar | turn or push | arrows or Return |
| In the bar: choose back, the scene's sound or microphone, or Spectrum's colour | turn | arrows |
| In the bar: do what is chosen | push | Return |
| Go back: from the colour strip, or from a scene to the gallery | BACK | Backspace |
| Quit Aura | hold BACK | Escape |

The bar over a scene hides after four seconds without input.

### Sound

Fireplace's crackle and Waterfall's rush are on when the scene opens. While
one is heard, Aura holds the car's audio, so the radio or the music pauses;
turning the sound off, or leaving the scene, gives the audio back. Each scene
remembers its own choice until Aura closes.

### Spectrum's colour

Open **Colour** in Spectrum's bar for the strip below the bars. Push
**Manual**, turn to see the colour on the bars, then push to keep it or press
BACK to cancel. **Default blue** brings back the original. The choice is
saved on the car and used again the next time.

### Microphone

Spectrum follows a generated, music-like signal. The SDK gives the car's
microphone only to native programs for now, and Aura runs inside NBT
Manager's runner, so its bar shows **Mic unavailable**. When the SDK offers
the microphone to applications like this one, the same place will switch
between the microphone and the generated signal.

### Settings

In NBT Manager, OPTION on Aura: **Frame rate** (30 or 60 a second), **Show
FPS** and **Debug log**.

## Build from source

LVGL is a submodule: clone with `--recursive`, or run
`git submodule update --init` after cloning. The build needs the NBT App SDK
next to this repository (`../sdk` at the commit in `release/sdk.ref`, or
`NBT_SDK_DIR`), gcc, Python 3, and the X11, EGL and GLESv2 development files;
Xvfb for the tests.

```sh
make -j"$(nproc)" host test test-asan check-static-init   # desktop build and tests
./build/nbt-aura-host                                    # an X11 window; Escape closes it
```

The tests start the desktop build as NBT Manager does: a health check without
a window, then launches under Xvfb driven through the controller's socket. The
package test needs NBT Manager's checkout (`../manager`, or `NBT_MGR_DIR`)
with `nbt-verify` built; it is skipped without.

For the head unit, with the NBT toolchain (`make -C ../sdk toolchain` once):

```sh
make -j"$(nproc)" module                              # build/nbt-aura.so
make vm-test                                          # in the SDK's VM
```

The NBT (x86) needs an SDK checkout from v0.24.0 on, with its toolchain, and a
build folder of its own. The same SDK shows on the desktop what the NBT will
draw: `NBT_VIDEO_CPU=1` opens a window without OpenGL.

```sh
make -j"$(nproc)" NBT_SDK_DIR=../sdk-x86 BUILD_DIR=build/x86 QNX_CPU=x86 module
make -j"$(nproc)" NBT_SDK_DIR=../sdk-x86 BUILD_DIR=build/nbt-sim host
NBT_VIDEO_CPU=1 ./build/nbt-sim/nbt-aura-host
```

Aura is a `module`: NBT Manager's `nbt-runner` loads it. The `Makefile` can
also build the `guest` and `native` forms; `FORM` there names the one a
package carries.

### Try a build on your own car

Sign with a key of your own and add its public half to the car once:

```sh
openssl genpkey -algorithm RSA -pkeyopt rsa_keygen_bits:3072 -out ~/.nbt/aura-key.pem  # keep it private
openssl pkey -in ~/.nbt/aura-key.pem -pubout -out my-public.pem
make APP_KEY=~/.nbt/aura-key.pem APP_VERSION=0.0.1 package    # build/aura-0.0.1.nbt
```

In the NBT Manager app: Car › Manage › Developer keys › Pick a key file, then
confirm the same fingerprint on the car. Packages signed with that key then
install from the phone: add the `.nbt` file on the app's Download page.
Never commit a private key.

## Source layout

| Folder | Holds | May use |
| --- | --- | --- |
| `src/core/` | what the app decides: the signal, the way through the screens, where the gallery's cards stand, films, quality, themes | the C and C++ libraries only |
| `src/look/` | pictures as pixels: computed once (the backdrop's light, the hue rail), or painted each frame where a head unit has no OpenGL shaders (a canvas, a card, a film: the twins of `src/gl/`'s shaders) | `core/`, the C and C++ libraries |
| `src/scenes/<scene>/` | a scene: its logic, and its drawing in files named `*_gl`, with OpenGL or on `look/`'s canvas | `core/`; OpenGL ES 2 and the SDK in `*_gl` files only |
| `src/gl/` | OpenGL ES 2 shared by the screens: shaders, a textured quad, a photographic film, a gallery card's frame, the backdrop, LVGL's display (also blended onto `look/`'s canvas) | `core/`, `look/`, the SDK, LVGL |
| `src/ui/` | the panels, in LVGL widgets | `core/`, `look/`, LVGL, the SDK |
| `src/platform/` | the outside world behind small functions: frame timing, the controller, the scenes' sound, the saved colour | `core/`, the SDK |
| `src/main.cpp` | the loop that puts them together | everything |

`tests/unit/` mirrors `src/`: `src/core/gallery.cpp` is tested by
`tests/unit/core/gallery_test.cpp`. Everything that needs no window runs there
under ASan and UBSan (`make unit-test`); `tests/test_aura.py` starts the built
app. The look is described in [docs/DESIGN.md](docs/DESIGN.md); the pictures
and sounds, and how to make them again, in [assets/README.txt](assets/README.txt).
Coding agents: [AGENTS.md](AGENTS.md).

## Releases

Aura is published through
[NBTFoundry's community applications](https://github.com/NBTFoundry/community-apps):
a version there pins a commit of this repository, NBTFoundry builds it from
that source and signs it. Each version's notes for car owners are in
[release/notes/](release/notes/). `release/package.args` describes the
package: its id, capabilities, settings, icon and name.

## Licence

Aura's code, tests, build scripts, documentation, icon and the Waterfall
recording are licensed under **[MPL-2.0](LICENSE)**. The build scripts, tests
and documentation started from NBTFoundry's application template.

| Part | Licence |
| --- | --- |
| [LVGL](https://lvgl.io) and its Montserrat fonts | MIT; SIL Open Font License 1.1 |
| [Fireplace footage](legal/fireplace.txt), adapted from *Kaminfeuer* by Larvis | CC BY-SA 4.0 |
| Fireplace crackle, from Joseph Sardin's *Fireplace 5*, BigSoundBank.com | CC0 1.0 |
| [Waterfall footage](legal/waterfall.txt), the author's own recording | MPL-2.0 |
| Waterfall rush, from Joseph Sardin's *Mountain Stream #7*, BigSoundBank.com | CC0 1.0 |

Every notice that ships with the package is in [legal/NOTICE.txt](legal/NOTICE.txt);
[legal/README.md](legal/README.md) lists them.

Not affiliated with or endorsed by BMW AG or NBTFoundry. BMW, iDrive and NBT
are trademarks of BMW AG.
