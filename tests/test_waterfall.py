# SPDX-License-Identifier: MPL-2.0
"""Check the waterfall's actual strip and sound, not just the playback clock."""
import gzip
import struct
import unittest
from pathlib import Path

ASSETS = Path(__file__).resolve().parents[1] / "assets"


class WaterfallAssetTest(unittest.TestCase):
    WIDTH, HEIGHT, COUNT = 800, 300, 36

    def setUp(self):
        self.raw = gzip.decompress((ASSETS / "waterfall_frames.nv12.gz").read_bytes())
        self.stride = self.WIDTH * self.HEIGHT * 3 // 2

    def region(self, columns, rows):
        """The luma of a part of the picture, frame by frame."""
        return [[self.raw[f * self.stride + y * self.WIDTH + x] for y in rows for x in columns]
                for f in range(self.COUNT)]

    def change(self, samples):
        """How much each frame differs from the one before; the first from the last."""
        return [sum(abs(a - b) for a, b in zip(samples[f - 1], samples[f])) / len(samples[f])
                for f in range(self.COUNT)]

    def test_water_falls_without_a_cut_or_a_flash(self):
        self.assertEqual(len(self.raw), self.stride * self.COUNT)
        for name, columns, rows in (("the main fall", range(300, 450, 6), range(10, 140, 6)),
                                    ("the cascade at its foot", range(430, 670, 6), range(195, 290, 6))):
            water = self.region(columns, rows)
            change = self.change(water)
            self.assertGreater(min(change), 1.5, f"held frame in {name}")
            self.assertLess(change[0], 1.5 * sum(change[1:]) / (self.COUNT - 1),
                            f"cut at the loop point in {name}")
            # A scene left on at night: no frame stands out from its neighbours.
            light = [sum(row) / len(row) for row in water]
            self.assertLess(max(light) - min(light), 4, f"the light pulses in {name}")

    def test_only_the_water_moves(self):
        """The recording was hand-held. After stabilising it and putting what
        is not water at rest, the rock does not change from frame to frame:
        nothing of the camera's movement is left to see."""
        for name, columns, rows in (("the rock in shadow", range(20, 250, 6), range(160, 290, 6)),
                                    ("the red rock", range(560, 780, 6), range(135, 200, 6))):
            self.assertLess(max(self.change(self.region(columns, rows))), 0.6, name)
        fall = self.change(self.region(range(300, 450, 6), range(10, 140, 6)))
        self.assertGreater(min(fall), 1.5)

    def test_the_rush_is_a_steady_quiet_loop(self):
        raw = (ASSETS / "waterfall_rush.s16le").read_bytes()
        self.assertEqual(len(raw), 176400 * 2)  # 8 s at 22050 Hz, as waterfall_rush.S expects
        samples = struct.unpack(f"<{len(raw) // 2}h", raw)
        self.assertLess(max(abs(s) for s in samples), 16384, "no peak near full scale")
        tenth = 2205
        levels = [(sum(s * s for s in samples[i:i + tenth]) / tenth) ** .5
                  for i in range(0, len(samples), tenth)]
        mean = sum(levels) / len(levels)
        self.assertGreater(mean, 300)  # audible: not silence
        # Steady water: no tenth of a second, the seam's included, far from the rest.
        self.assertLess(max(levels), 1.3 * mean)
        self.assertGreater(min(levels), 0.7 * mean)
        self.assertLess(abs(samples[0] - samples[-1]), 500, "a click at the loop point")
