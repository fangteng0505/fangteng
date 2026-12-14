"""Validate the repository index, links, generated Keil targets and firmware ZIP."""
import hashlib
import re
import struct
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
FW = ROOT / "firmware"
BUILD = FW / "build"


def check():
    examples = sorted((FW / "examples").glob("*.c")) + [FW / "rtos/20_queue.c"]
    assert [int(p.name[:2]) for p in examples] == list(range(1, 21))
    index = (ROOT / "README.md").read_text(encoding="utf-8")
    for path in examples:
        assert path.relative_to(ROOT).as_posix() in index, path
    for md in ROOT.rglob("*.md"):
        if "build" in md.parts or ".git" in md.parts:
            continue
        for link in re.findall(r'\]\(([^)]+)\)', md.read_text(encoding="utf-8")):
            if link.startswith(("https://", "http://", "#")):
                continue
            assert (md.parent / link.split("#")[0]).exists(), (md, link)
    for svg in (ROOT / "docs").glob("*.svg"):
        ET.parse(svg)
    files = []
    for src in examples:
        binary = BUILD / (src.stem + ".bin")
        vectors = struct.unpack_from("<144I", binary.read_bytes())
        assert vectors[0] == 0x20014000
        assert all(vectors[i] % 2 for i in (1, 3, 15, 44, 56))
        if src.parent.name == "examples":
            project = FW / "keil" / (src.stem + ".uvprojx")
            paths = [x.text.replace("\\", "/") for x in ET.parse(project).iter("FilePath")]
            assert [x for x in paths if "/examples/" in x] == ["../examples/" + src.name]
            assert all((project.parent / x).is_file() for x in paths)
        files.append(binary)
    files += [ROOT / "LICENSE", ROOT / "NOTICE.md", ROOT / "CHANGELOG.md"]
    dest = BUILD / "NUCLEO-G474RE-BIN.zip"
    with ZipFile(dest, "w", compression=ZIP_DEFLATED) as archive:
        sums = []
        for path in files:
            data = path.read_bytes()
            archive.writestr(path.name, data)
            sums.append(f"{hashlib.sha256(data).hexdigest()}  {path.name}\n")
        archive.writestr("SHA256SUMS", "".join(sums))
    with ZipFile(dest) as archive:
        assert archive.testzip() is None
    print(f"20 images, 19 Keil targets and links verified. Wrote {dest.name}")


if __name__ == "__main__":
    check()
