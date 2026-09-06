#!/usr/bin/env python3
"""
build.py - build the D-OS disk image

Behavior:
- If NASM is available in PATH, assemble the ASM sources into binary blobs.
- If NASM is not available, the script will look for prebuilt binaries in build/:
  stage1.bin, stage2.bin, kernel.bin. This allows running the image builder on
  machines without NASM as long as you supply the assembled binaries.

- Stage1 must be exactly 512 bytes and must include the 0x55AA boot signature.
- Stage2 must fit within 32 sectors (32 * 512 = 16384 bytes).
- Kernel must fit within 64 sectors (64 * 512 = 32768 bytes).

Output: build/D-OS-1.0.img
"""

from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[0]
OUT = ROOT / 'build'
OUT.mkdir(exist_ok=True)

SECTOR = 512
STAGE2_SECTORS = 32
KERNEL_SECTORS = 64
STAGE2_MAX = STAGE2_SECTORS * SECTOR
KERNEL_MAX = KERNEL_SECTORS * SECTOR

SRC_FILES = [
    ('dcms_stage1.asm', 'stage1.bin'),
    ('dcms_stage2.asm', 'stage2.bin'),
    ('dos_kernel.asm', 'kernel.bin'),
]


def run(cmd):
    print('>>>', ' '.join(cmd))
    res = subprocess.run(cmd)
    if res.returncode != 0:
        raise SystemExit(f"Command failed: {' '.join(cmd)}")


def assemble_with_nasm(nasm_path):
    for src, dst in SRC_FILES:
        src_path = ROOT / src
        out_path = OUT / dst
        if not src_path.exists():
            raise SystemExit(f"Source file not found: {src_path}")
        run([nasm_path, '-f', 'bin', str(src_path), '-o', str(out_path)])


def ensure_binaries(nasm_path=None):
    # If nasm available, assemble; otherwise expect prebuilt binaries in build/
    if nasm_path:
        assemble_with_nasm(nasm_path)
    else:
        print('nasm not found: expecting prebuilt binaries in build/')
        for _, dst in SRC_FILES:
            if not (OUT / dst).exists():
                raise SystemExit(f"Missing binary {dst} in build/. To build from sources install nasm or provide the binaries.")


def validate_and_pad():
    s1 = (OUT / 'stage1.bin').read_bytes()
    if len(s1) != SECTOR:
        raise SystemExit(f"stage1.bin must be exactly {SECTOR} bytes (got {len(s1)})")
    if s1[-2:] != b'\x55\xAA':
        raise SystemExit("stage1.bin missing boot signature 0x55AA")

    s2 = (OUT / 'stage2.bin').read_bytes()
    if len(s2) > STAGE2_MAX:
        raise SystemExit(f"stage2.bin ({len(s2)} bytes) exceeds reserved area ({STAGE2_MAX} bytes)")

    k = (OUT / 'kernel.bin').read_bytes()
    if len(k) > KERNEL_MAX:
        raise SystemExit(f"kernel.bin ({len(k)} bytes) exceeds reserved area ({KERNEL_MAX} bytes)")

    # No need to pad stage2/kernel on disk write; we'll write them into fixed LBA spaces
    return len(s1), len(s2), len(k)


def build_image():
    # choose image size: make sure it contains LBA 96 (end of kernel area)
    total_sectors = max(100, 97)  # 100 sectors is fine for v1.0 (100*512 bytes)
    img_path = OUT / 'D-OS-1.0.img'
    img_path.write_bytes(b'\0' * (total_sectors * SECTOR))

    with img_path.open('r+b') as f:
        placements = [(0, 'stage1.bin'), (1, 'stage2.bin'), (33, 'kernel.bin')]
        for lba, name in placements:
            data = (OUT / name).read_bytes()
            f.seek(lba * SECTOR)
            f.write(data)
    print('Wrote image to', img_path)
    return img_path


def main():
    nasm = shutil.which('nasm')
    if nasm:
        print('Found nasm at', nasm)
    else:
        print('nasm not found in PATH; will attempt to use prebuilt binaries in build/')

    ensure_binaries(nasm)
    validate_and_pad()
    img = build_image()
    print('Done:', img)


if __name__ == '__main__':
    main()
