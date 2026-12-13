# Contributing to QuarkOS

Keep the first release small enough to debug.

## Rules

- Do not add a dependency without documenting why it is required.
- Do not hide generated code in the repository.
- Do not call something implemented if it is only a mock.            
- Keep boot-time assumptions documented.
- Keep the VM ABI independent from the bootloader.
- Every new disk layout change must update `README.md`.
- Every new kernel header field must be versioned.

## Testing

At minimum:

1. Build from a clean checkout.
2. Verify the boot signature.
3. Verify the kernel.
4. Boot the image in VirtualBox with BIOS firmware.

