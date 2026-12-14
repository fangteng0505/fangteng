"""Install only the files used by lab 20, from a checksum-pinned kernel ZIP."""
import argparse
import hashlib
import io
from pathlib import Path
import urllib.request
import zipfile

URL = "https://codeload.github.com/FreeRTOS/FreeRTOS-Kernel/zip/refs/tags/V11.1.0"
SHA256 = "d5875acad2479817b35b2031dc1c7c22d100f45c7f3c9f6039cb217437a298a2"
DEST = Path(__file__).resolve().parents[1] / "build" / "kernel"


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--zip", type=Path, help="local copy of the official V11.1.0 archive")
    args = p.parse_args()
    if args.zip:
        data = args.zip.read_bytes()
    else:
        with urllib.request.urlopen(URL, timeout=60) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != SHA256:
        raise SystemExit("Unexpected archive digest. No files written.")
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        for name in archive.namelist():
            rel = name.removeprefix("FreeRTOS-Kernel-11.1.0/")
            if not rel.endswith("/") and (rel.startswith(("include/", "portable/GCC/ARM_CM3/"))
                    or rel in ("LICENSE.md", "tasks.c", "queue.c", "list.c")):
                out = DEST / rel
                if DEST.resolve() not in out.resolve().parents:
                    raise ValueError(name)
                out.parent.mkdir(exist_ok=True, parents=True)
                out.write_bytes(archive.read(name))
    print("FreeRTOS-Kernel V11.1.0 verified and extracted")


if __name__ == "__main__":
    main()
