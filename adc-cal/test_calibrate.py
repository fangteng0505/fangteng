import io
import unittest
from calibrate import Model, fit, load, report


class CalibrationTests(unittest.TestCase):
    def test_fit(self):
        points = [(100, 97), (1500, 1511), (3100, 3127)]
        m = fit(points)
        self.assertEqual(m, Model(1010000, -4000))
        self.assertIn("max_abs_mv=0", report(points, m))
        self.assertIn("(-4000LL)", m.header())

    def test_rounded_and_saturated(self):
        self.assertEqual(Model(500000, 0).apply(1), 1)
        self.assertEqual(Model(1000000, -20000).apply(1), 0)
        self.assertEqual(Model(1500000, 100).apply(65535), 65535)

    def test_reject_degenerate(self):
        for points in ([], [(1, 2)], [(1, 2), (1, 4)], [(1, 2), (2, 1)]):
            with self.assertRaises(ValueError):
                fit(points)

    def test_input(self):
        head = "measured_mv,reference_mv\n"
        self.assertEqual(load(io.StringIO(head + "0,1\n")), [(0, 1)])
        for text in ("a,b\n", head + "0,\n", head + "1,2,3\n",
                     head + "-1,2\n", head + "1,65536\n"):
            with self.assertRaises(ValueError):
                load(io.StringIO(text))

    def test_noisy_data(self):
        points = [(0, 0), (100, 110), (200, 200)]
        self.assertEqual(fit(points), Model(1000000, 3333))
        self.assertIn("max_abs_mv=7", report(points, fit(points)))


if __name__ == "__main__":
    unittest.main()
