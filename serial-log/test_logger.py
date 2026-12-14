import io
import unittest
from logger import capture, parse, read_port


class LoggerTests(unittest.TestCase):
    def test_parse(self):
        self.assertIsNone(parse("ms,raw,mv\r\n"))
        self.assertIsNone(parse(" "))
        self.assertEqual(parse("4294967295,4095,3300\r\n"), (4294967295, 4095, 3300))
        for bad in ("123", "-1,2,3", "0,4096,1", "1,2,65536",
                    "4294967296,1,1", "1,２,3", "1,2,=cmd"):
            with self.assertRaises(ValueError):
                parse(bad)

    def test_wrap_reset_and_stats(self):
        out = io.StringIO()
        s = capture(["4294967290,0,0", "4,1,10", "noise", "1,2,20"], out)
        self.assertEqual((s.count, s.bad, s.rollovers, s.resets), (3, 1, 1, 1))
        self.assertIn("0,10,4,1,10", out.getvalue())
        self.assertIn("1,0,1,2,20", out.getvalue())
        self.assertIn("mean=10.00 sd=8.16", str(s))

    def test_limit_and_empty(self):
        self.assertEqual(capture(["!", "1,0,1", "3,2,1"], io.StringIO(), 1).count, 1)
        self.assertEqual(capture([], io.StringIO()).count, 0)

    def test_partial_serial_frame(self):
        class Fake:
            data = iter([b"", b"xx", b"1,2,3\n", b"2,3,4\r\n"])

            def read_until(self, sep, size):
                return next(self.data)

        s = capture(read_port(Fake()), io.StringIO(), 1)
        self.assertEqual((s.bad, s.count, s.low), (1, 1, 4))


if __name__ == "__main__":
    unittest.main()
