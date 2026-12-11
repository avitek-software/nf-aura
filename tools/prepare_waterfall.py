#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Prepare Aura's waterfall from the author's own recording and Joseph Sardin's
"Mountain Stream #7" recording (see legal/waterfall.txt).

Art preparation only; requires ffmpeg, NumPy and Pillow, never needed to build
or run Aura.
Usage: python tools/prepare_waterfall.py [--video IMG_7702.MOV] [--sound mountain_stream_7.wav]
       [--ffmpeg /path/to/ffmpeg]
"""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
VIDEO_SHA = "11b9dacab994b3f0ea6553d6673acdcfd8fcc8b47776df721ffa65bc9f80de81"
SRC_W, SRC_H, SOURCE_FPS = 2160, 1428, 30
W, H, N = 800, 300, 36
# The whole clip is used: 43 frames, hand-held, the camera moving a few pixels.
# Its middle frame is the reference and the 8:3 window below is cut from it:
# all the foot of the fall, and of the sky side only what the rainbow needs.
# The window follows the camera's movement, so the picture stands still.
T0, DURATION, REFERENCE = 0.0, 1.5, 0.7
CROP_W, CROP_H, CROP_X, CROP_Y = 2112, 792, 24, 552
OVERLAP = 7
# Where the window shows rock and no water, as shares of its width and height
# (x0, y0, x1, y1): the camera's movement is measured there.
ROCK = [(0, .32, .26, 1), (0, 0, .2, .32), (.6, 0, .74, .42), (.72, .44, 1, .72), (.3, .62, .42, .8)]
BLOCK = 128
LEVEL_ROWS, LEVEL_COLS = 6, 16
# Luma change through the loop (standard deviation, 0 to 255) below which a
# place is at rest and above which it is water, after a blur of this radius.
REST_LOW, REST_HIGH, REST_BLUR = 3.2, 4.8, 3.0

SOUND_RATE, SOUND_SECONDS, SOUND_FADE = 22050, 8, 1.0
SOUND_RMS = 0.028  # about -31 dBFS: steady water sits under speech and music


def smooth(lo, hi, x):
    t = np.clip((x - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def correlate(a, b, window):
    """Where `a` sits against `b`: the offset in pixels, and how sure the match is."""
    h, w = a.shape
    cross = np.fft.rfft2((a - a.mean()) * window) * np.conj(np.fft.rfft2((b - b.mean()) * window))
    peak = np.fft.irfft2(cross / (np.abs(cross) + 1e-3), s=(h, w))
    y, x = np.unravel_index(np.argmax(peak), peak.shape)

    def fine(lo, hi):
        return (lo - hi) / (2 * (lo - 2 * peak[y, x] + hi) - 1e-9)

    fy = y + fine(peak[(y - 1) % h, x], peak[(y + 1) % h, x])
    fx = x + fine(peak[y, (x - 1) % w], peak[y, (x + 1) % w])
    return (fx - w if fx > w / 2 else fx), (fy - h if fy > h / 2 else fy), peak[y, x]


def tilt(luma, reference):
    """Each frame's whole-pixel offset from the reference frame."""
    half = luma[:, ::2, ::2]
    window = np.outer(np.hanning(half.shape[1]), np.hanning(half.shape[2])).astype(np.float32)
    offsets = [correlate(a, half[reference], window)[:2] for a in half]
    return np.rint(2 * np.array(offsets)).astype(int)


def sway(luma, offsets, reference):
    """What the whole-pixel offsets leave: a hand-held camera also turns and
    leans a little. For each frame, six numbers (x: a + b*x + c*y, then y) say
    where a point of the reference window is. They are measured against the
    reference frame itself, on blocks of rock only (ROCK), by a fit that
    drops the blocks that do not agree with the rest."""
    window = np.outer(np.hanning(BLOCK), np.hanning(BLOCK)).astype(np.float32)

    def cut(i):
        x, y = CROP_X + offsets[i][0], CROP_Y + offsets[i][1]
        return luma[i][y:y + CROP_H, x:x + CROP_W]

    still = cut(reference)

    def fit(i):
        frame = cut(i)
        found = []
        for x0, y0, x1, y1 in ROCK:
            for by in range(int(y0 * CROP_H), int(y1 * CROP_H) - BLOCK + 1, BLOCK // 2):
                for bx in range(int(x0 * CROP_W), int(x1 * CROP_W) - BLOCK + 1, BLOCK // 2):
                    dx, dy, sure = correlate(frame[by:by + BLOCK, bx:bx + BLOCK],
                                             still[by:by + BLOCK, bx:bx + BLOCK], window)
                    if abs(dx) < 12 and abs(dy) < 12:
                        found.append((bx + BLOCK / 2, by + BLOCK / 2, dx, dy, sure))
        # The surest two thirds: a blurred block matches less well.
        found = np.array(sorted(found, key=lambda block: -block[4])[:len(found) * 2 // 3])
        if len(found) < 12:
            raise SystemExit(f"too little rock found in frame {i}")
        design = np.c_[np.ones(len(found)), found[:, 0], found[:, 1]]
        keep = np.ones(len(found), bool)
        for _ in range(4):
            fitted = [np.linalg.lstsq(design[keep], found[keep, k], rcond=None)[0] for k in (2, 3)]
            miss = np.hypot(found[:, 2] - design @ fitted[0], found[:, 3] - design @ fitted[1])
            keep = miss < max(.12, 2.5 * np.median(miss))
        return np.concatenate(fitted)

    return np.array([np.zeros(6) if i == reference else fit(i) for i in range(len(luma))])


def level(still):
    """The sun's veil over the picture changes as the camera tilts. Bring each
    frame's light and contrast, region by region, to the loop's own middle."""
    luma = still @ np.float32([.299, .587, .114])
    cells = luma.reshape(len(still), LEVEL_ROWS, H // LEVEL_ROWS, LEVEL_COLS, W // LEVEL_COLS)
    mean, spread = cells.mean(axis=(2, 4)), cells.std(axis=(2, 4))
    to_mean, to_spread = np.median(mean, axis=0), np.median(spread, axis=0)

    def wide(grid):
        return np.asarray(Image.fromarray(grid.astype(np.float32)).resize((W, H), Image.BICUBIC))

    out = np.empty_like(still)
    for i, image in enumerate(still):
        gain = np.clip(wide(to_spread / spread[i]), .6, 1.6)[:, :, None]
        out[i] = (image - wide(mean[i])[:, :, None]) * gain + wide(to_mean)[:, :, None]
    return out


def rest(still):
    """Only water moves. Where a place hardly changes through the loop (rock,
    bank, trunk, leaves) every frame shows the loop's median there, so what is
    left of the camera's movement cannot be seen as a floating picture; where
    it changes, the frame's own water shows. Returns the frames and the share
    of the picture that moves."""
    luma = still @ np.float32([.299, .587, .114])
    # Pillow blurs bytes: eighths of a level are fine enough here.
    change = Image.fromarray(np.clip(luma.std(axis=0) * 8, 0, 255).astype(np.uint8))
    change = np.asarray(change.filter(ImageFilter.GaussianBlur(REST_BLUR)), dtype=np.float32) / 8
    moving = smooth(REST_LOW, REST_HIGH, change)[:, :, None]
    return np.median(still, axis=0) * (1 - moving) + still * moving, float(moving.mean())


def grade(image):
    """Calmer and darker than daylight: the haze is taken down, the edges fall off."""
    y, x = np.indices((H, W), dtype=np.float32)
    edge = np.hypot((x - W / 2) / (W / 2), (y - H / 2) / (H / 2) * .55)
    shade = (1 - .36 * smooth(.45, 1.15, edge))[:, :, None]
    lifted = np.maximum(0, (image - 14) / 241)
    return 230 * lifted ** 1.36 * shade


def nv12(image):
    r, g, b = image.transpose(2, 0, 1)
    y = .299 * r + .587 * g + .114 * b
    uv = np.stack(((b - y) / 1.772 + 128, (r - y) / 1.402 + 128), axis=-1)
    uv = uv.reshape(H // 2, 2, W // 2, 2, 2).mean(axis=(1, 3))
    return b"".join(np.clip(a.round(), 0, 255).astype(np.uint8).tobytes() for a in (y, uv))


def prepare_frames(ffmpeg, original):
    if hashlib.sha256(original.read_bytes()).hexdigest() != VIDEO_SHA:
        raise SystemExit("unexpected video; the window and the grade are for the original file")
    raw = subprocess.check_output([ffmpeg, "-v", "error", "-ss", str(T0), "-t", str(DURATION),
                                   "-i", str(original), "-an", "-pix_fmt", "rgb24",
                                   "-f", "rawvideo", "-"])
    frames = np.frombuffer(raw, np.uint8).reshape(-1, SRC_H, SRC_W, 3)
    if len(frames) < N + OVERLAP:
        raise SystemExit(f"{len(frames)} frames: the loop needs {N + OVERLAP}")
    luma = np.array([frame @ np.float32([.299, .587, .114]) for frame in frames])
    reference = int(round((REFERENCE - T0) * SOURCE_FPS))
    offsets = tilt(luma, reference)
    moves = sway(luma, offsets, reference)
    still = []
    for frame, (dx, dy), move in zip(frames, offsets, moves):
        # Pillow's affine takes, for a point of the result, its place in the source.
        place = (1 + move[1], move[2], CROP_X + dx + move[0],
                 move[4], 1 + move[5], CROP_Y + dy + move[3])
        corners = [(place[0] * x + place[1] * y + place[2], place[3] * x + place[4] * y + place[5])
                   for x in (0, CROP_W) for y in (0, CROP_H)]
        if not all(0 <= x <= SRC_W and 0 <= y <= SRC_H for x, y in corners):
            raise SystemExit(f"the window leaves the frame at offset {dx},{dy}")
        cut = Image.fromarray(frame).transform((CROP_W, CROP_H), Image.AFFINE, place, Image.BICUBIC)
        still.append(np.asarray(cut.resize((W, H), Image.LANCZOS), dtype=np.float32))
    still, moving = rest(level(np.array(still)))
    # Start where the water OVERLAP frames before the loop looks most like the
    # water at its end; those frames dissolve into the last ones.
    tiny = still[:, ::4, ::4].mean(axis=3)
    start = min(range(0, len(still) - N - OVERLAP + 1),
                key=lambda i: np.mean((tiny[i:i + OVERLAP] - tiny[i + N:i + N + OVERLAP]) ** 2))
    out = io.BytesIO()
    with gzip.GzipFile(fileobj=out, mode="wb", mtime=0) as stream:
        for i in range(N):
            image = still[start + OVERLAP + i]
            j = i - (N - OVERLAP)
            if j >= 0:
                w = smooth(0, OVERLAP + 1, j + 1)
                image = image * (1 - w) + still[start + j] * w
            stream.write(nv12(grade(image)))
    target = ROOT / "assets/waterfall_frames.nv12.gz"
    target.write_bytes(out.getvalue())
    print(f"{target.name}: {N} frames of {W}x{H}, {target.stat().st_size} bytes, from "
          f"{T0 + (start + OVERLAP) / SOURCE_FPS:.2f} s, tilt {offsets[:, 1].min()} to "
          f"{offsets[:, 1].max()} rows, sway up to {np.abs(moves[:, [0, 3]]).max():.1f} px, "
          f"{100 * moving:.0f}% of the picture moves")


def prepare_sound(ffmpeg, original):
    raw = subprocess.check_output([ffmpeg, "-v", "error", "-i", str(original), "-ac", "1",
                                   "-ar", str(SOUND_RATE), "-f", "s16le", "-"])
    x = np.frombuffer(raw, np.int16).astype(np.float64) / 32768
    count, fade = SOUND_RATE * SOUND_SECONDS, int(SOUND_RATE * SOUND_FADE)
    # The steadiest stretch: the one whose tenths of a second differ least in level.
    tenth = SOUND_RATE // 10
    level = 10 * np.log10((x[:len(x) // tenth * tenth].reshape(-1, tenth) ** 2).mean(axis=1))
    span = (count + fade) // tenth + 1
    first = min(range(5, len(level) - span - 5), key=lambda i: level[i:i + span].std())
    piece = x[first * tenth:first * tenth + count + fade]
    # The water before the loop fades in over its end, at equal power: the
    # two are unrelated noise, so their powers add, not their amplitudes.
    t = np.linspace(0, np.pi / 2, fade)
    loop = piece[fade:].copy()
    loop[-fade:] = loop[-fade:] * np.cos(t) + piece[:fade] * np.sin(t)
    loop *= SOUND_RMS / np.sqrt((loop ** 2).mean())
    if np.abs(loop).max() >= 1:
        raise SystemExit("the loop clips at this level")
    target = ROOT / "assets/waterfall_rush.s16le"
    target.write_bytes(np.rint(loop * 32767).astype("<i2").tobytes())
    print(f"{target.name}: {len(loop)} samples at {SOUND_RATE} Hz from {first / 10:.1f} s, "
          f"peak {np.abs(loop).max():.2f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--video", type=Path)
    parser.add_argument("--sound", type=Path)
    parser.add_argument("--ffmpeg", default="ffmpeg")
    args = parser.parse_args()
    if not args.video and not args.sound:
        parser.error("nothing to prepare: give --video, --sound or both")
    if args.video:
        prepare_frames(args.ffmpeg, args.video)
    if args.sound:
        prepare_sound(args.ffmpeg, args.sound)


if __name__ == "__main__":
    main()
