"""Focused Linux checks, independent of weights and the game."""
import hashlib
from pathlib import Path
import tempfile
import unittest

import numpy as np

from fetch import verify
from frames import CONTEXT, FPS, batches, select, VIEWS
from geometry import calibration, centres, spans, validate
from measure import boundaries, colour, compare, coverage


class SurveyTests(unittest.TestCase):
    def test_selection(self):
        photos = dict(select("seg", "test"))
        self.assertEqual(len(photos), 32)
        self.assertEqual(photos["real/q290.jpg"], "survey/qanat-photogrammetry/frames/Q_0870.jpg")
        self.assertTrue(photos["real/e3188.jpg"].endswith("Q_12752.jpg"))
        self.assertEqual(photos["sim/e3216.png"], "test/e3216.png")
        chunks = dict(batches(True))
        self.assertEqual(len(chunks["q_keys"]), 7)
        self.assertEqual(len(chunks["e_keys"]), 9)
        for name, frames in chunks.items():
            self.assertLessEqual(len(frames), 32)
            self.assertEqual(sorted(set(frames)), frames)
            if not name.endswith("keys"):
                route = name[0]
                frames.remove(CONTEXT[route][int(name[-1])] * FPS[route])
                self.assertEqual(len(frames), 31)
                self.assertEqual(set(np.diff(frames)), {1, 2} if route == "q" else {2})

    def test_scale_fit_withholds_middle_camera(self):
        times = [290, 294, 300]
        positions = np.array([[0, 0, 0], [3, 0, 4], [10, 0, 0]])
        anchors, scale = calibration("q", times, positions)
        self.assertEqual(list(anchors), [290, 300])
        self.assertAlmostEqual(scale, np.hypot(22.44, 75.78) / 10)
        rows = spans("q_keys", times, positions)
        self.assertAlmostEqual(rows[1]["rescaled_error_pct"], 0.)
        self.assertNotAlmostEqual(rows[0]["rescaled_error_pct"], 0.)
        with self.assertRaises(ValueError):
            calibration("q", times, np.zeros((3, 3)))

    def test_content_check(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "file"
            path.write_bytes(b"abc")
            self.assertTrue(verify(path, 3, hashlib.sha256(b"abc").hexdigest()))
            self.assertFalse(verify(path, 3, hashlib.sha256(b"abd").hexdigest()))
            self.assertFalse(verify(path, 4, hashlib.sha256(b"abc").hexdigest()))

    def test_missing_and_neutral(self):
        values = np.repeat(np.arange(4)[:, None], 3, axis=1)
        self.assertAlmostEqual(colour(values)["luma_p50"], 1.5, places=5)
        self.assertAlmostEqual(colour(values)["luma_iqr"], 1.5, places=5)
        self.assertEqual(colour(values[:0]), {})
        self.assertIsNone(coverage(np.zeros((4, 6), bool))["left_share_pct"])

    def test_signed_boundaries(self):
        film = np.zeros((8, 12), bool)
        film[2:7, 1:6] = True
        sim = np.roll(film, (-2, 3), (0, 1))
        result = boundaries(film, sim)
        self.assertEqual(result["left_bias_px"], 3)
        self.assertEqual(result["right_bias_px"], 3)
        self.assertEqual(result["top_bias_px"], -2)
        self.assertEqual(result["bottom_bias_px"], -2)
        self.assertEqual(coverage(film)["left_share_pct"], 100)

    def test_dynamic_union(self):
        a = np.array([[0, 13, 0, 2], [2, 2, 2, 0]])
        b = np.array([[0, 0, 11, 2], [2, 2, 0, 0]])
        real = np.zeros((*a.shape, 3), np.uint8)
        sim = real + 4
        sim[0, 1:3] = 255
        rows, frame = compare(real, sim, a, b, list(range(19)), VIEWS[0])
        self.assertEqual(frame["excluded_pct"], 25)
        self.assertAlmostEqual(frame["pixel_agreement"], 5 / 6)
        self.assertEqual(rows[0]["intersection_px"], 2)
        self.assertAlmostEqual(rows[0]["iou"], 2 / 3)
        self.assertEqual(rows[0]["rgb_mae"], 4)
        self.assertIsNone(rows[1]["iou"])
        self.assertEqual(len(rows), 11)

    def test_world_to_camera(self):
        rotation = np.array([[0, 0, -1], [0, 1, 0], [1, 0, 0]])
        positions = np.array([[0, 0, 0], [3, 0, 4]])
        extrinsics = np.stack([np.column_stack((rotation, -rotation @ p)) for p in positions])
        np.testing.assert_allclose(centres(extrinsics), positions)
        row, = spans("q_keys", [290, 294], positions)
        self.assertAlmostEqual(row["survey_xz_m"], np.hypot(6.93, 30.22))
        self.assertAlmostEqual(row["da3_3d_m"], 5)
        self.assertLess(row["error_pct"], 0)

    def test_invalid_depth(self):
        values = dict(depth_m=np.ones((2, 4, 4)), confidence=np.ones((2, 4, 4)),
                      sky=np.zeros((2, 4, 4), bool), intrinsics=np.stack([np.eye(3)] * 2),
                      extrinsics=np.stack([np.eye(4)[:3]] * 2), seconds=np.array([0., 1.]))
        validate(values)
        values["depth_m"][1, 1, 1] = np.nan
        with self.assertRaises(ValueError):
            validate(values)


if __name__ == "__main__":
    unittest.main()
