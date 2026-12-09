# SPDX-License-Identifier: MPL-2.0
"""Check the actual photographic strip, not just the playback clock."""
import gzip
import unittest
from pathlib import Path


class HearthAssetTest(unittest.TestCase):
    def test_flames_move_above_and_in_front_of_the_wood_without_a_cut(self):
        width, height, count = 624, 300, 72
        path = Path(__file__).resolve().parents[1] / "assets/fireplace_frames.nv12.gz"
        raw = gzip.decompress(path.read_bytes())
        stride = width * height * 3 // 2
        self.assertEqual(len(raw), stride * count)

        def luma(frame, x, y):
            return raw[frame * stride + y * width + x]

        for f in range(count):
            for x in (0, width - 1):
                for y in range(0, height, 12):
                    self.assertLessEqual(luma(f, x, y), 7, "visible wall at a screen edge")
        for top, bottom in [(55, 180), (245, 295)]:
            samples = [[luma(f, x, y) for y in range(top, bottom, 8)
                        for x in range(60, width - 60, 8)] for f in range(count)]
            change = [sum(abs(a - b) for a, b in zip(samples[f - 1], samples[f]))
                      / len(samples[f]) for f in range(count)]
            self.assertGreater(min(change), 2.4, "held frame or a missing layer")
            self.assertLess(change[0], 2.5 * sum(change[1:]) / (count - 1),
                            "cut at the loop point")
