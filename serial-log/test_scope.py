import tempfile
import unittest
from pathlib import Path
from scope import decode, demo, Trace


class ScopeTests(unittest.TestCase):
    def test_protocols(self):
        for line in ("0,4095,3300", "100,650,20,1000", "20,1,2,3,4,5,6,7,8"):
            self.assertEqual(decode(line)[-1], int(line.split(",")[-1]))
        for line in ("0,4096,0", "0,2000,0,0", "1,2", "0,1,-3", "1,=1,1"):
            with self.assertRaises(ValueError):
                decode(line)

    def test_serial_chunks(self):
        t = Trace()
        t.feed(b"ms,raw,mv\r\n4294967295,1")
        t.feed(b",2\r\n4,5,6\n" + b"x"*150 + b"\n")
        self.assertEqual((len(t.rows), t.rows[-1][0], t.bad), (2, 5, 1))
        t.feed(b"0,3,4\n")
        self.assertEqual(len(t.rows), 1)
        t.append(demo(50))
        self.assertEqual(len(t.rows), 1)

    def test_save(self):
        t = Trace()
        t.append(demo(10))
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "test.csv"
            t.save(path)
            self.assertEqual(decode(path.read_text().splitlines()[1]), demo(10))
            with self.assertRaises(FileExistsError):
                t.save(path)
