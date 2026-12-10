# SPDX-License-Identifier: MPL-2.0
"""Check the waterfall's actual strip and sound, not just the playback clock."""
import gzip
import struct
import unittest
from pathlib import Path

ASSETS = Path(__file__).resolve().parents[1] / "assets"


class WaterfallAssetTest(unittest.TestCase):
    def test_water_falls_everywhere_in_the_middle_without_a_cut_or_a_flash(self):
        width, height, count = 800, 300, 72
        raw = gzip.decompress((ASSETS / "waterfall_frames.nv12.gz").read_bytes())
        stride = width * height * 3 // 2
        self.assertEqual(len(raw), stride * count)

        def luma(frame, x, y):
            return raw[frame * stride + y * width + x]

        water = [[luma(f, x, y) for y in range(40, 260, 8) for x in range(240, 620, 8)]
                 for f in range(count)]
        change = [sum(abs(a - b) for a, b in zip(water[f - 1], water[f])) / len(water[f])
                  for f in range(count)]
        self.assertGreater(min(change), 1.5, "held frame")
        self.assertLess(change[0], 1.5 * sum(change[1:]) / (count - 1), "cut at the loop point")
        # A scene left on at night: never a bright frame, and no frame that
        # stands out from its neighbours.
        light = [sum(row) / len(row) for row in water]
        self.assertLess(max(light), 150)
        self.assertLess(max(light) - min(light), 3, "the light pulses within the loop")

    def test_the_banks_stand_still(self):
        """The shot was hand-held: after stabilising and putting what is not
        water at rest, the dark trees at either side change far less from
        frame to frame than the water does."""
        width, height, count = 800, 300, 72
        raw = gzip.decompress((ASSETS / "waterfall_frames.nv12.gz").read_bytes())
        stride = width * height * 3 // 2

        def change(columns):
            total = n = 0
            for f in range(1, count):
                for y in range(20, 160, 6):
                    for x in columns:
                        total += abs(raw[f * stride + y * width + x] - raw[(f - 1) * stride + y * width + x])
                        n += 1
            return total / n

        banks = change(list(range(10, 90, 6)) + list(range(700, 790, 6)))
        water = change(range(300, 560, 6))
        self.assertLess(banks, 1.5)
        self.assertGreater(water, 2 * banks)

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
