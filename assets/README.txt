Fireplace crackle loop
======================
Source recording: FIREBurn_Fireplace 5 (ID 2857) by Joseph Sardin, BigSoundBank.com,
CC0 1.0 (public domain dedication); see legal/fireplace.txt.
Processed for Aura: mono S16LE, 22050 Hz, 8 s seamless loop with crossfade
(fireplace_crackle.s16le, 176399 samples). fireplace_crackle.S embeds it in the
application with .incbin; platform/crackle.cpp plays it at the output's rate.

Fireplace picture loop
======================
From “Kaminfeuer”, by Larvis (CC BY-SA 4.0); see legal/fireplace.txt.
The image is a single fixed shot, not a separate photograph plus a simulated
flame. Moving light, bark and foreground flames stay registered in the loop.
To regenerate, download the original linked on the source page, and run:
  python3 tools/prepare_hearth.py Kaminfeuer.webm
Only regeneration needs NumPy and ffmpeg. Ordinary builds embed the checked-in
strip. The 800x300 crop is taken from the original 1280x720 file at (224,165).
Its 608 central columns retain native luminance detail. The 96 near-black
columns at either side are area-filtered to eight each and expanded by the mesh.
Full-range 8-bit Y and interleaved CbCr preserve the shadow gradations.
The 72 frames occupy 19.28 MiB of texels, uploaded four per loop right after
ready (while the welcome shows), so ready is not held; Fireplace opens once
they are all up. Playback uses 24 distinct exposures/s, interpolated at the
default 30 draws/s. One opaque draw call, four samples per fragment at full
quality, two for the card and lower quality; no video decoder, FBO or uploads
during playback.
The card shares the frames, but uses the central 480 columns and feathers
the fire onto the card colour instead of drawing a black plate.

Waterfall picture loop
======================
From “20171112 Kuang Si Falls in Laos”, by Jakub Hałun (CC BY-SA 4.0); see
legal/waterfall.txt. A single shot, hand-held: the camera tilts up and down,
and rests from about 5.6 s to 7.9 s, where the loop is cut. To regenerate,
download the original linked on the source page, and run:
  python3 tools/prepare_waterfall.py --video 20171112_Kuang_Si_Falls_in_Laos.ogv
Only regeneration needs NumPy, Pillow and ffmpeg. Ordinary builds embed the
checked-in strip. A 1856x696 window of the 1920x1080 frame follows the little
movement left (whole pixels by phase correlation, then the turn and lean,
measured on the banks and trees at either side); it is reduced to 800x300 and
shown over the whole 1280x480 window, with no dark side. Each frame's light
and contrast are brought, region by region, to the loop's median. Then only
water moves: a place that hardly changes through the loop shows the loop's
median in every frame, so rock, banks and trunks cannot float.
The 72 frames occupy 24.72 MiB of texels, uploaded four per loop after the
fireplace's; Waterfall opens once they are all up. Playback is 30 exposures/s,
the default draw rate, so a draw is one exposure and the loop lasts 2.4 s; ten
frames dissolve at the seam. One opaque draw call, four samples per fragment
at full quality, two for the card and lower quality; no video decoder, FBO or
uploads during playback.
The card shows the central 480 columns, feathered onto the card.

Waterfall rush loop
===================
Source recording: Mountain Stream #7 (ID 3222) by Joseph Sardin,
BigSoundBank.com, CC0 1.0 (public domain dedication); see legal/waterfall.txt.
Processed for Aura by the same tool (--sound, from the site's WAV): mono
S16LE, 22050 Hz, the steadiest 8 s as a seamless loop with a 1 s equal-power
crossfade, at about -31 dBFS (waterfall_rush.s16le, 176400 samples).
waterfall_rush.S embeds it for the scene's sound.
