# DOOM OS Project

## What This Is

A bare-metal i386 OS that boots directly into DOOM. Bootable as an ISO via QEMU.

## Current State

**Phase: Implementation — Task 1 partially complete (toolchain setup)**

We have a design spec and implementation plan written. No code has been written yet — only docs.

### What's Done
- Design spec: `docs/superpowers/specs/2026-03-11-doom-os-design.md`
- Implementation plan: `docs/superpowers/plans/2026-03-11-doom-os.md`
- 3 commits on `master` branch (spec, spec fixes, plan)

### What's Needed Next

1. **Finish installing WSL build dependencies** (Task 1)
   - Already installed: `gcc`, `make`, `ld`, `nasm`
   - Still needed: `gcc-multilib`, `xorriso`, `grub-pc-bin`, `grub-common`, `mtools`
   - Run: `sudo apt-get install -y gcc-multilib xorriso grub-pc-bin grub-common mtools`

2. **Execute the implementation plan** (Tasks 2-16)
   - The plan at `docs/superpowers/plans/2026-03-11-doom-os.md` has complete code for every file
   - Follow it sequentially — tasks are not parallelizable (each modifies kernel.c and Makefile)

## Architecture Summary

- **Bootloader:** GRUB (Multiboot spec)
- **Kernel:** C + NASM assembly, ring 0, single-tasking
- **DOOM engine:** doomgeneric (vendored from https://github.com/ozkl/doomgeneric)
- **WAD:** Shareware DOOM1.WAD loaded as GRUB multiboot module (ramdisk)
- **Display:** VESA 640x480x32bpp linear framebuffer
- **Input:** PS/2 keyboard via IRQ1
- **Timer:** PIT at ~1000Hz
- **Memory:** 8MB bump allocator (malloc/free/realloc)
- **No:** sound, mouse, filesystem, userspace, networking

## Build & Run

```bash
# Build (from project root, inside WSL/Linux)
make clean && make

# Run (QEMU)
# From Linux:
qemu-system-i386 -cdrom doom-os.iso -m 32 -display sdl
# From Windows:
"c:/program files/qemu/qemu-system-i386.exe" -cdrom doom-os.iso -m 32 -display sdl
```

## Key Technical Decisions

- **boot.s:** Must save multiboot registers (eax→esi, ebx→ebp) BEFORE zeroing BSS, since stack is in BSS
- **doomgeneric:** Uses `DG_Init()` (no args), screen size set via `-DDOOMGENERIC_RESX=640 -DDOOMGENERIC_RESY=400` compile flags
- **DG_DrawFrame:** Just blits DG_ScreenBuffer (already 640x400) to framebuffer — doomgeneric handles scaling internally
- **Pixel format:** 0xAARRGGBB (uint32), BGRA in memory on little-endian
- **malloc:** Bump allocator with 16-byte size header so realloc can copy old data
- **File I/O:** All fopen/fread/fseek calls are shimmed against the in-memory WAD ramdisk
- **Keyboard:** Uses `doomkeys.h` from doomgeneric for key constants, not custom defines
- **PIC:** Needs io_wait() delays between ICW commands
- **Linker:** .multiboot section must be in first 8KB, kernel at 0x100000

## File Structure (Target)

```
doom-os/
├── Makefile
├── linker.ld
├── src/
│   ├── boot.s              # Multiboot entry
│   ├── kernel.c / .h       # kernel_main
│   ├── gdt.c / .h           # GDT
│   ├── gdt_flush.s         # lgdt asm helper
│   ├── idt.c / .h           # IDT + PIC
│   ├── isr.s               # ISR/IRQ asm stubs
│   ├── isr.c / .h           # C interrupt dispatcher
│   ├── timer.c / .h         # PIT driver
│   ├── keyboard.c / .h     # PS/2 keyboard
│   ├── framebuffer.c / .h  # VESA framebuffer
│   ├── memory.c / .h       # Bump allocator
│   ├── ramdisk.c / .h      # WAD file I/O shims
│   ├── libc.c / .h         # libc shim
│   └── doom/               # Vendored doomgeneric
│       └── doomgeneric_doom_os.c  # Our platform impl
├── grub/grub.cfg
├── doom1.wad               # Shareware (not in git)
└── run.sh
```
