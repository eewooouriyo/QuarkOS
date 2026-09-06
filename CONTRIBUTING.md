# Contributing to D-OS

Keep the first release small enough to debug.

## Rules

- Do not add a dependency without documenting why it is required.
- Do not hide generated code in the repository.
- Do not call something implemented if it is only a mock.
- Keep boot-time assumptions documented.
- Keep the VM ABI independent from the bootloader.
- Every new disk layout change must update `README.md` and `make_disk.py`.
- Every new kernel header field must be versioned.

## Testing

At minimum:

1. Build from a clean checkout.
2. Verify stage1 is 512 bytes.
3. Verify the boot signature.
4. Verify stage2 fits its reserved sectors.
5. Verify the kernel fits its reserved area.
6. Boot the image in VirtualBox with BIOS firmware.
7. Run `CHECK` in D-CMC.
8. Run `BOOT`.
