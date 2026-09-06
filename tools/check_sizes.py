#!/usr/bin/env python3
"""
tools/check_sizes.py

Assemble the boot and kernel sources with nasm and verify size constraints:
- stage1 must be exactly 512 bytes and end with 0x55 0xAA
- stage2 must fit within 32 sectors (32 * 512 = 16384 bytes)
- kernel must fit within 64 sectors (64 * 512 = 32768 bytes)

Exits with non-zero code on failure.
"""

import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
BUILD.mkdir(exist_ok=True)

STAGE1_SRC = ROOT / "dcms_stage1.asm"
STAGE2_SRC = ROOT / "dcms_stage2.asm"
KERNEL_SRC = ROOT / "dos_kernel.asm"

STAGE1_BIN = BUILD / "stage1.bin"
STAGE2_BIN = BUILD / "stage2.bin"
KERNEL_BIN = BUILD / "kernel.bin"

SECTOR = 512
STAGE2_SECTORS = 32
KERNEL_SECTORS = 64

STAGE2_MAX = STAGE2_SECTORS * SECTOR
KERNEL_MAX = KERNEL_SECTORS * SECTOR


def run_cmd(cmd, cwd=None):
    print(f">>> {' '.join(cmd)}")
    res = subprocess.run(cmd, cwd=cwd)
    if res.returncode != 0:
        print(f"Command failed: {' '.join(cmd)}", file=sys.stderr)
        sys.exit(res.returncode)


def check_nasm():
    try:
        subprocess.run(["nasm", "-v"], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except (subprocess.CalledProcessError, FileNotFoundError):
        print("nasm is not installed or not found in PATH. Please install nasm.", file=sys.stderr)
        sys.exit(2)


def assemble(src: Path, out: Path):
    if not src.exists():
        print(f"Source file not found: {src}", file=sys.stderr)
        sys.exit(3)
    run_cmd(["nasm", "-f", "bin", str(src), "-o", str(out)])
    if not out.exists():
        print(f"Expected output not created: {out}", file=sys.stderr)
        sys.exit(4)
    return out.stat().st_size


def check_boot_signature(path: Path):
    with open(path, "rb") as f:
        data = f.read()
        if len(data) < 2:
            return False
        return data[-2:] == b"\x55\xAA"


def main():
    check_nasm()

    print("Assembling stage1...")
    s1_size = assemble(STAGE1_SRC, STAGE1_BIN)
    print(f"stage1 size: {s1_size} bytes")

    if s1_size != SECTOR:
        print(f"ERROR: stage1 must be exactly {SECTOR} bytes (got {s1_size})", file=sys.stderr)
        sys.exit(5)

    if not check_boot_signature(STAGE1_BIN):
        print("ERROR: stage1 is missing boot signature 0x55AA", file=sys.stderr)
        sys.exit(6)

    print("Assembling stage2...")
    s2_size = assemble(STAGE2_SRC, STAGE2_BIN)
    print(f"stage2 size: {s2_size} bytes (max {STAGE2_MAX})")
    if s2_size > STAGE2_MAX:
        print(f"ERROR: stage2 ({s2_size} bytes) exceeds reserved area ({STAGE2_MAX} bytes)", file=sys.stderr)
        sys.exit(7)

    print("Assembling kernel...")
    k_size = assemble(KERNEL_SRC, KERNEL_BIN)
    print(f"kernel size: {k_size} bytes (max {KERNEL_MAX})")
    if k_size > KERNEL_MAX:
        print(f"ERROR: kernel ({k_size} bytes) exceeds reserved area ({KERNEL_MAX} bytes)", file=sys.stderr)
        sys.exit(8)

    print("All size checks passed.")


if __name__ == '__main__':
    main()
