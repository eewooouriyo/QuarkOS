# D-OS 1.0

D-OS is a hobby operating-system project designed to run first inside VirtualBox.

## Current architecture

BIOS -> D-CMC Stage 1 -> D-CMC Stage 2 -> D-OS Kernel (unfinished)

D-CMC means D-tech CoMmand Console.

Stage 1 is the 512-byte BIOS boot sector. Stage 2 is the real D-CMC console.
The console loads the D-OS kernel from fixed disk sectors and transfers control
to it.

## Why two D-CMC stages?

A BIOS boot sector has only one sector available. Trying to put a complete
console into those 512 bytes would be artificial. Stage 1 therefore does the
minimum required boot work and loads the real console as Stage 2.

This is also why the project can have well over 1000 source lines without
pretending that a 1000-line boot sector can fit into 512 bytes.

## Disk layout

| LBA | Content |
|- - -|  - - -  |
| 0 | D-CMC Stage 1 |
| 1-32 | D-CMC Stage 2 |
| 33-96 | D-OS kernel area |

D-CMC Stage 2 reads the kernel from LBA 33.

## Build

Windows PowerShell:

    .\tools\build.ps1

Linux/macOS:

    ./tools/build.sh

Requirements:

- NASM
- Python 3
- VirtualBox

The build script checks the hard size contracts before producing the disk
image.

## VirtualBox

Create a new VM:

- Type: Other
- Architecture: x86
- Firmware: BIOS
- Storage: attach `build/D-OS-1.0.img` as a virtual hard disk
- Boot order: Hard Disk first

VirtualBox uses BIOS firmware by default unless EFI is selected. D-CMC 1.0 is
a BIOS bootloader and therefore intentionally does not target EFI yet.

## Current limitations

D-CMC 1.0 does not contain:

- a filesystem
- a protected-mode driver stack
- a multitasking kernel
- a VM implementation
- a real device abstraction layer

Those are D-OS components, not things to fake inside the bootloader.

The first VM milestone should define the D-OS instruction set, memory model,
register model, stack model, program format, and I/O ABI. Once that ABI is
stable, the kernel can initialize and run the VM.

## License

Choose a license before publishing the repository. MIT is a simple option for
a hobby project, but the final choice belongs to the project owner.
