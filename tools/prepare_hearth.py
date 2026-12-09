#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Prepare Aura's photographic hearth from Larvis's Kaminfeuer (see legal/fireplace.txt).

Art preparation only; requires ffmpeg and NumPy, never needed to build or run Aura.
Usage: python tools/prepare_hearth.py original.webm [--ffmpeg /path/to/ffmpeg]
"""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import subprocess

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
SOURCE_SHA = "6877a624fb725ea225c06b9341280a340240bf036fab90443be58cedb8dfd87e"
W, H, N, SOURCE_FPS = 800, 300, 72, 25
X0, Y0 = 224, 165
MARGIN, PACKED_MARGIN = 96, 8
OVERLAP = 4


def smooth(lo, hi, x):
    t = np.clip((x - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def vignette():
    y, x = np.indices((H, W), dtype=np.float32) + .5
    sx, sy = X0 + x, Y0 + y
    dx = np.abs(sx - 620)
    radius = np.sqrt((dx / 310) ** 2 + ((sy - 488) / 650) ** 2)
    fall = (1 - smooth(.48, 1.10, radius)) ** 1.05
    fall *= .25 + .75 * smooth(-.06, .22, (sy - 240) / 360)
    wall = np.maximum(1 - smooth(177, 277, dx), .025)
    edge = np.abs(2 * x / W - 1)
    ambient = np.stack((3 + 5 * (1 - edge ** 1.25), 3.3 + 1.6 * (1 - edge),
                        4.4 + .2 * (1 - edge)), axis=-1)
    return fall, wall, ambient


def grade(pixels, fall, wall, ambient):
    shade = (fall * (wall + (1 - wall) * smooth(37, 148, pixels.max(axis=2))))[:, :, None]
    rgb = 245 * (np.maximum(0, (pixels - 2) / 253)) ** .90
    return rgb * shade + ambient * (1 - shade)


def nv12(image):
    # Keep every original luma sample across the moving subject. Only the two
    # dim outer wings use area-averaged columns; the vertex strip expands them.
    def wing(pixels):
        return pixels.reshape(H, PACKED_MARGIN, MARGIN // PACKED_MARGIN, 3).mean(axis=2)

    p = np.concatenate((wing(image[:, :MARGIN]), image[:, MARGIN:-MARGIN],
                        wing(image[:, -MARGIN:])), axis=1)
    r, g, b = p.transpose(2, 0, 1)
    y = .299 * r + .587 * g + .114 * b
    uv = np.stack(((b - y) / 1.772 + 128, (r - y) / 1.402 + 128), axis=-1)
    uv = uv.reshape(H // 2, 2, p.shape[1] // 2, 2, 2).mean(axis=(1, 3))
    return b"".join(np.clip(a.round(), 0, 255).astype(np.uint8).tobytes() for a in (y, uv))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("--ffmpeg", default="ffmpeg")
    args = parser.parse_args()
    if hashlib.sha256(args.original.read_bytes()).hexdigest() != SOURCE_SHA:
        parser.error("unexpected source; the crop and matte are for the original Kaminfeuer.webm")
    # From the 960x360 base crop, zoom 1.2x about its centre and move the
    # subject down 168 display pixels. Never scale up a delivery video.
    vf = f"fps={SOURCE_FPS},crop={W}:{H}:{X0}:{Y0}:exact=1,unsharp=5:5:0.30:5:5:0"
    raw = subprocess.check_output([args.ffmpeg, "-v", "error", "-ss", "2.88", "-t", "4.2",
                                   "-i", str(args.original),
                                   "-an", "-vf", vf, "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])
    frames = np.frombuffer(raw, np.uint8).reshape(-1, H, W, 3)
    masks = vignette()
    # Pick a seam with similar silhouettes; only the last four frames dissolve.
    tiny = frames[:, ::8, ::8].astype(np.float32)
    # The 25 Hz container repeats an exposure roughly once per second.
    # Remove those holds before picking the seam, not after clocking playback.
    kept = [0]
    for i in range(1, len(frames)):
        if np.mean(np.abs(tiny[i] - tiny[kept[-1]])) > 1:
            kept.append(i)
    frames, tiny = frames[kept], tiny[kept]
    start = min(range(0, len(frames) - N - OVERLAP + 1),
                key=lambda i: np.mean((tiny[i:i+OVERLAP] - tiny[i+N:i+N+OVERLAP]) ** 2))
    out = io.BytesIO()
    with gzip.GzipFile(fileobj=out, mode="wb", mtime=0) as stream:
        for i in range(N):
            image = frames[start + OVERLAP + i].astype(np.float32)
            j = i - (N - OVERLAP)
            if j >= 0:
                w = smooth(0, OVERLAP, j + 1)
                image = image * (1 - w) + frames[start + j] * w
            stream.write(nv12(grade(image, *masks)))
    target = ROOT / "assets/fireplace_frames.nv12.gz"
    target.write_bytes(out.getvalue())
    print(f"{target.name}: {N} frames, crop {W}x{H}, {target.stat().st_size} bytes, "
          f"seam at {2.88 + kept[start]/SOURCE_FPS:.2f}s")


if __name__ == "__main__":
    main()
