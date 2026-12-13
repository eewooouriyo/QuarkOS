#!/usr/bin/env python3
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
- Sector 0: Bootloader (512 bytes).
- Sectors 1-127: QuarkOS kernel.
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
IMAGE_SECTORS = 128
KERNEL_MAX = 127 * SECTOR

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
        raise SystemExit(
            f"\nERROR: comando fallido: {cmd[0]}"
        )

def assemble_boot():
    nasm = find_tool("nasm")

    if not nasm:
        raise SystemExit("ERROR: NASM no encontrado.")

    if not BOOT_SOURCE.exists():
        raise SystemExit("ERROR: falta boot.asm")

    run([
        nasm,
        "-f", "bin",
        str(BOOT_SOURCE),
        "-o", str(BOOT_BIN)
    ])

def compile_kernel():
    gcc = find_tool("i686-elf-gcc")
    ld = find_tool("i686-elf-ld")

    if not gcc or not ld:
        raise SystemExit(
            "ERROR: faltan i686-elf-gcc o i686-elf-ld."
        )

    if not KERNEL_SOURCE.exists():
        raise SystemExit("ERROR: falta kernel.c")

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
        raise SystemExit("ERROR: boot.bin no existe.")

    if not KERNEL_BIN.exists():
        raise SystemExit("ERROR: kernel.bin no existe.")

    boot = BOOT_BIN.read_bytes()
    kernel = KERNEL_BIN.read_bytes()

    if len(boot) != SECTOR:
        raise SystemExit(
            f"boot.bin debe medir 512 bytes. Actual: {len(boot)}"
        )

    if boot[510:512] != b"\x55\xAA":
        raise SystemExit("ERROR: firma de arranque 0x55AA incorrecta.")

    if len(kernel) == 0:
        raise SystemExit("ERROR: kernel.bin está vacío.")

    if len(kernel) > KERNEL_MAX:
        raise SystemExit(
            f"Kernel demasiado grande: {len(kernel)} bytes. "
            f"Máximo: {KERNEL_MAX}"
        )

    print("\nValidación correcta.")
    print("Bootloader:", len(boot), "bytes")
    print("Kernel:", len(kernel), "bytes")

def build_image():
    image_size = IMAGE_SECTORS * SECTOR

    with IMAGE.open("wb") as f:
        f.write(b"\x00" * image_size)

    with IMAGE.open("r+b") as f:
        # Sector 0: Bootloader
        f.seek(0)
        f.write(BOOT_BIN.read_bytes())

        # Sector 1: Kernel
        f.seek(SECTOR)
        f.write(KERNEL_BIN.read_bytes())

    print("\nImagen creada:", IMAGE)
    print("Tamaño:", image_size, "bytes")

def main():
    print("==========================")
    print("       QuarkOS Builder")
    print("          v0.0.2")
    print("==========================\n")

    assemble_boot()
    compile_kernel()
    validate()
    build_image()

    print("\nBUILD COMPLETADO")
    print("Archivo:", IMAGE)

if __name__ == "__main__":
    main()
