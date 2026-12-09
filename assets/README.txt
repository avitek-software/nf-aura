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
