<!-- SPDX-License-Identifier: MPL-2.0 -->
# Aura's look

Aura is made for BMW's head unit: a 1280x480 window, dark only, read at arm's
length and worked with the iDrive controller alone.

## The idea

**The scene is the picture; everything else is night.** A card of the gallery
is its scene, filled to the edge and moving when chosen. The chosen card
stands large in the middle with a fine line and a soft light in the accent;
its neighbours are smaller and darker, and the ones beyond fade at the
window's edges. Turning the knob moves the row; the middle stays the place
that is chosen. The row is a ring: either way round leads to every scene.

## Colour

| Role | Value | Where |
| --- | --- | --- |
| Accent | `#81c4ff` | the chosen card's line and light, the line under the place a push acts on, the chosen tick (`Theme::accent`, BMW) |
| Ground | `#080808` and the blue light from above (`look/lamp`) | behind the gallery and Spectrum |
| Card ground | `#15191c` | a card whose scene has no picture of its own (`kCardGround`) |
| Text | `#ffffff` | names, titles, controls |
| Text, secondary | `#a9abae` | hints, names of cards not chosen, a control that cannot act |

One accent only. It is never the sole sign of a state: the chosen card is also
the large one, a control also says its state in words.

Measured (WCAG 2.x): accent on the ground 10.8:1, secondary text 8.7:1. The
accent is far from the red NBT Manager marks its own tiles with.

## Type

Montserrat Medium, the face LVGL carries (SIL Open Font License), in three
sizes: 48 for the name on the welcome, 28 for titles and the chosen card's
name, 20 for everything else. Nothing smaller.

## Measures

`src/ui/metrics.hpp`: spaces in multiples of 4, 40 px from the window's edge,
a 4 px line for the place a push acts on. The gallery's places are in
`src/core/gallery.cpp`: the chosen card 512x304, its neighbours 320x208, a
corner's radius a nineteenth of the card's height.

## Icon

`release/icon.svg`: a corona, light appearing round something dark, as an
aura does. One ring, thicker at its lower left, about a disc of night, on a
tile that runs from the accent's deep blue to night. It follows the icons NBT
Manager's other apps have: a 64-unit square with a 10-unit corner, a two-stop
diagonal ground and one plain light figure. The ring alone, in one colour, is
`docs/assets/aura-mark.svg`.

Measured (WCAG 2.x): white on the tile 7.1:1 at its lightest corner. The ring
is 3.5 units at its thinnest, so it stays open at 16 pixels.

## Motion

The row eases to the chosen card in about 0.3 s, quick off the mark and soft
on arrival. Nothing else moves but the scenes themselves.
