"""
build.py - QuarkOS disk image builder

Behavior:
- Uses NASM to assemble boot.asm into boot.bin.
- Uses i686-elf-gcc to compile kernel.c into kernel.o.
- Uses i686-elf-ld to generate kernel.bin.
- Creates a bootable QuarkOS disk image.

Requirements:
- NASM
- i686-elf-gcc
- i686-elf-ld

Disk layout:
- LBA 0: Bootloader (512 bytes).
- LBA 1: Start of QuarkOS kernel.
- LBA 1-127: Reserved kernel area.
- Sector size: 512 bytes.
- Kernel load address: 0x10000.

Validation:
- Bootloader must be exactly 512 bytes.
- Bootloader must contain the 0x55AA boot signature.
- Kernel must not exceed 127 sectors.

Output:
- build/QuarkOS.img

Architecture:
- x86 (i686)
- 32-bit protected mode kernel
"""

from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "build"
OUT.mkdir(exist_ok=True)

SECTOR = 512
KERNEL_SECTORS = 127
KERNEL_MAX = KERNEL_SECTORS * SECTOR
IMAGE_SECTORS = 128

BOOT_SOURCE = ROOT / "boot.asm"
KERNEL_SOURCE = ROOT / "kernel.c"

BOOT_BIN = OUT / "boot.bin"
KERNEL_OBJ = OUT / "kernel.o"
KERNEL_BIN = OUT / "kernel.bin"
IMAGE = OUT / "QuarkOS.img"


def find_tool(*names):
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    return None


def run(cmd):
    print(">>>", " ".join(map(str, cmd)))
    result = subprocess.run(cmd, cwd=ROOT)

    if result.returncode != 0:
        raise SystemExit(f"Command failed: {cmd[0]}")


def assemble_boot():
    nasm = find_tool("nasm")

    if not nasm:
        raise SystemExit("ERROR: NASM not found.")

    if not BOOT_SOURCE.exists():
        raise SystemExit("ERROR: boot.asm not found.")

    run([
        nasm, "-f", "bin",
        str(BOOT_SOURCE),
        "-o", str(BOOT_BIN)
    ])


def compile_kernel():
    gcc = find_tool("i686-elf-gcc")
    ld = find_tool("i686-elf-ld")

    if not gcc or not ld:
        raise SystemExit("ERROR: i686-elf toolchain not found.")

    if not KERNEL_SOURCE.exists():
        raise SystemExit("ERROR: kernel.c not found.")

    run([
        gcc,
        "-m32",
        "-ffreestanding",
        "-fno-pie",
        "-fno-stack-protector",
        "-c",
        str(KERNEL_SOURCE),
        "-o", str(KERNEL_OBJ)
    ])

    run([
        ld,
        "-m", "elf_i386",
        "-Ttext", "0x10000",
        "-e", "kernel_main",
        "--oformat", "binary",
        str(KERNEL_OBJ),
        "-o", str(KERNEL_BIN)
    ])


def validate():
    if not BOOT_BIN.exists():
        raise SystemExit("ERROR: boot.bin missing.")

    if not KERNEL_BIN.exists():
        raise SystemExit("ERROR: kernel.bin missing.")

    boot = BOOT_BIN.read_bytes()
    kernel = KERNEL_BIN.read_bytes()

    if len(boot) != SECTOR:
        raise SystemExit(
            f"boot.bin must be 512 bytes (got {len(boot)})."
        )

    if boot[510:512] != b"\x55\xAA":
        raise SystemExit("Invalid boot signature.")

    if not kernel:
        raise SystemExit("ERROR: kernel.bin is empty.")

    if len(kernel) > KERNEL_MAX:
        raise SystemExit(
            f"Kernel too large: {len(kernel)} bytes. "
            f"Maximum: {KERNEL_MAX}."
        )

    print("\nValidation successful.")
    print("Bootloader:", len(boot), "bytes")
    print("Kernel:", len(kernel), "bytes")


def build_image():
    with IMAGE.open("wb") as f:
        f.write(b"\x00" * (IMAGE_SECTORS * SECTOR))

    with IMAGE.open("r+b") as f:
        # LBA 0: Bootloader
        f.seek(0)
        f.write(BOOT_BIN.read_bytes())

        # LBA 1: Kernel
        f.seek(SECTOR)
        f.write(KERNEL_BIN.read_bytes())

    print("\nImage created:", IMAGE)
    print("Image size:", IMAGE.stat().st_size, "bytes")


def main():
    print("========================")
    print("    QuarkOS Builder")
    print("========================\n")

    assemble_boot()
    compile_kernel()
    validate()
    build_image()

    print("\nBUILD COMPLETED")
    print("Output:", IMAGE)


if __name__ == "__main__":
    main()

