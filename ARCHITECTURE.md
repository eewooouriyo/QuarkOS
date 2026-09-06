# D-OS 1.0 architecture notes

The source deliberately separates the BIOS boot sector from the larger console stage.
A BIOS boot sector has only 512 bytes available, including its boot signature, so Stage 1
is a loader rather than the entire D-CMC implementation.

D-CMC owns the transition from firmware to the D-OS kernel. It does not claim to be the
D-OS virtual machine. Keeping those layers separate prevents the bootloader from depending
on VM facilities that do not exist yet.

Stage 1 stores the BIOS drive number supplied in DL. Both later disk operations reuse it.
EDD support is checked before using AH=42h. The disk address packet describes sector count,
destination segment:offset and 64-bit LBA.

Stage 2 is loaded at physical address 0x8000. Its fixed image is 32 sectors. The kernel is
placed at LBA 33, leaving a deterministic gap between the loader and kernel images.

The kernel image is 64 sectors and is loaded at physical address 0x10000 through segment
0x1000. It starts with a small D-OS signature used by the D-CMC CHECK command.

The protected-mode transition uses a minimal flat GDT: null, executable/readable code and
read/write data. The first kernel milestone is deliberately small: prove that control was
transferred and that 32-bit protected mode is active.

Future VM work should define an ABI independent from the BIOS. The kernel should expose a
stable service boundary to the VM rather than making VM instructions depend on firmware.
