"""Rebuild from any directory with Zig 0.13 or Arm GNU Toolchain."""
import argparse
from pathlib import Path
import os
import struct
import subprocess

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "build"


def run(*args):
    subprocess.run(args, check=True, cwd=ROOT)


def verify(path):
    data = path.read_bytes()
    if not 576 <= len(data) <= 512 * 1024:
        raise ValueError(f"{path}: invalid flash size")
    table = struct.unpack_from("<144I", data)
    elf = path.with_suffix(".elf").read_bytes()
    if struct.unpack_from("<I", elf, 24)[0] != table[1]:
        raise ValueError(f"{path}: ELF entry must match reset vector")
    if table[0] != 0x20014000:
        raise ValueError("bad stack pointer")
    for index in (1, 3, 15, 44, 56):
        address = table[index]
        if not (address & 1 and 0x08000240 <= address < 0x08000000 + len(data)):
            raise ValueError(f"{path}: invalid Thumb vector {index}")
    print(f"{path.name}  {len(data)} bytes  vectors OK")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--gnu", action="store_true", help="use arm-none-eabi-gcc and host cc")
    p.add_argument("--test-only", action="store_true")
    p.add_argument("--vref-mv", type=int, default=3300)
    p.add_argument("--rtos", action="store_true", help="also build 20 after rtos/fetch.py")
    p.add_argument("--only", type=int, choices=range(1, 21), help="select one lab")
    options = p.parse_args()
    if not 1 <= options.vref_mv <= 3600:
        p.error("expected a reference from 1 to 3600 mV")
    OUT.mkdir(exist_ok=True)
    zig = os.getenv("ZIG", "zig")
    host = [os.getenv("CC", "cc")] if options.gnu else [zig, "cc"]
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Iinclude"]
    test = OUT / ("test.exe" if os.name == "nt" else "test")
    run(*host, *flags, "src/signal_tools.c", "src/control.c", "tests/test.c", "-o", test)
    run(test)
    if options.test_only:
        return
    if options.gnu:
        cc = ["arm-none-eabi-gcc", "-mthumb", "-mcpu=cortex-m4"]
        copy = ["arm-none-eabi-objcopy"]
    else:
        cc = [zig, "cc", "-target", "thumb-freestanding-eabi", "-mcpu=cortex_m4"]
        copy = [zig, "objcopy"]
    labs = sorted((ROOT / "examples").glob("*.c"))
    if options.rtos or options.only == 20:
        labs.append(ROOT / "rtos/20_queue.c")
    for lab in labs:
        if options.only and not lab.name.startswith(f"{options.only:02}_"):
            continue
        extra = []
        if lab.parent.name == "rtos":
            kernel = OUT / "kernel"
            if not (kernel / "tasks.c").is_file():
                p.error("run python firmware/rtos/fetch.py first")
            port = kernel / "portable/GCC/ARM_CM3"
            extra = ["-DLAB_RTOS", "-Irtos", "-I", kernel / "include", "-I", port,
                     "rtos/memory.c", port / "port.c", kernel / "tasks.c",
                     kernel / "list.c", kernel / "queue.c"]
        elf, binary = (OUT / (lab.stem + ext) for ext in (".elf", ".bin"))
        run(*cc, *flags, "-Os", "-ffreestanding", "-fno-stack-protector",
            "-ffunction-sections", "-fdata-sections", "-mfloat-abi=soft",
            "-nostdlib", "-Wl,--gc-sections", "-Wl,-T,g474.ld",
            f"-DVREF_MV={options.vref_mv}", *sorted((ROOT / "src").glob("*.c")),
            *extra, lab, "-o", elf)
        run(*copy, "-O", "binary", elf, binary)
        verify(binary)


if __name__ == "__main__":
    main()
