# DOOM OS Design Spec

A bare-metal i386 operating system that does nothing but boot into DOOM. Bootable as an ISO via QEMU.

## Architecture

Single-tasking, ring 0 kernel. DOOM runs as the kernel itself — no userspace, no scheduler, no filesystem. GRUB handles bootloading via the Multiboot specification.

### Boot Flow

1. GRUB loads `kernel.elf` + `DOOM1.WAD` (as a Multiboot module)
2. `boot.s` entry: sets up stack, zeroes BSS, calls `kernel_main()`
3. `kernel_main` initializes GDT, IDT, PIT, keyboard, framebuffer
4. Registers ramdisk (WAD) address from Multiboot info struct
5. Calls `doomgeneric_Create(argc, argv)` with dummy args (e.g., `{"-iwad", "doom1.wad", NULL}`) — this enters the DOOM main loop and **never returns**

### GRUB Configuration

- Multiboot-compliant kernel loaded at 0x100000 (1MB)
- DOOM1.WAD (shareware, ~4MB, freely distributable) loaded as a Multiboot module
- Zero-delay auto-boot, no menu interaction needed

## Kernel Components

### GDT (Global Descriptor Table)

Flat memory model with three entries:
- Null descriptor
- Code segment: base 0, limit 4GB, ring 0, execute/read
- Data segment: base 0, limit 4GB, ring 0, read/write

Loaded via `lgdt` instruction from a small assembly helper.

### IDT (Interrupt Descriptor Table)

256-entry table. Only essential handlers:
- **IRQ0 (PIT timer):** increments a millisecond tick counter
- **IRQ1 (keyboard):** reads PS/2 scancodes, pushes to ring buffer
- **CPU exceptions (ISR 0-31):** halt on fault (no recovery)

PIC remapped so IRQs start at IDT entry 32. Both master and slave PICs initialized with ICW1-ICW4. All IRQs masked except IRQ0 (timer) and IRQ1 (keyboard). IRQ handlers must send EOI to the PIC(s) before returning.

### PIT Timer

Programmed to ~1000 Hz (1ms ticks). Provides:
- `DG_GetTicksMs()` — returns tick counter
- `DG_SleepMs(ms)` — spin-waits on tick counter

### PS/2 Keyboard Driver

- Reads scancode set 1 from port 0x60
- Translates scancodes to DOOM key constants (`KEY_LEFTARROW`, `KEY_FIRE`, etc.)
- Ring buffer stores key events (pressed/released + key code)
- Consumed by `DG_GetKey()`

### VESA Framebuffer

- Requested via Multiboot header flag bit 2, with preferred mode 640x480x32bpp linear framebuffer
- GRUB sets the video mode before transferring control
- Framebuffer address obtained from Multiboot info struct
- doomgeneric internally scales DOOM's native 320x200 to `DOOMGENERIC_RESX` x `DOOMGENERIC_RESY` (set to 640x400 at compile time) and writes the result to `DG_ScreenBuffer`
- `DG_DrawFrame()` copies `DG_ScreenBuffer` (already 640x400) to the VESA framebuffer, centered vertically with 40px black bars top and bottom. No additional scaling needed.
- Pixel format: `DG_ScreenBuffer` uses 0xAARRGGBB (uint32), which is BGRA in memory on little-endian. Must match or convert to the VESA framebuffer's pixel format (typically also BGRA in 32bpp modes).

### Memory Manager

Bump allocator backed by a ~16MB static arena, placed after the kernel BSS end. With `-m 32` QEMU provides 32MB; budget: ~2MB kernel, ~4MB WAD, ~1.2MB VESA FB, ~1MB DG_ScreenBuffer, leaving ~24MB — 16MB arena fits comfortably. DOOM's memory usage is bounded and predictable.
- `malloc(size)` — advances pointer, returns aligned address
- `free(ptr)` — no-op
- No fragmentation concerns since DOOM allocates at startup and rarely frees

### Ramdisk (WAD File I/O)

The WAD file is in memory as a Multiboot module. File I/O functions are shimmed to operate on this in-memory blob:
- `fopen(path, mode)` — if path contains "doom1.wad" (case-insensitive), returns a handle to the ramdisk
- `fread(buf, size, count, f)` — copies from ramdisk at current cursor
- `fseek(f, offset, whence)` — adjusts cursor (SEEK_SET, SEEK_CUR, SEEK_END)
- `ftell(f)` — returns cursor position
- `fclose(f)` — no-op
- `feof(f)` — checks cursor vs size

Multiple simultaneous open handles supported (DOOM opens the WAD from multiple call sites).

## libc Shim

Minimal implementations of C standard library functions that doomgeneric depends on:

- **Memory:** `malloc`, `free`, `memcpy`, `memset`, `memmove`, `memcmp`
- **Strings:** `strlen`, `strcpy`, `strncpy`, `strcmp`, `strncmp`, `strcat`, `strchr`, `strrchr`, `strdup`, `atoi`, `toupper`, `tolower`
- **Formatting:** `sprintf`, `snprintf` (supporting `%d`, `%i`, `%s`, `%x`, `%c`, `%u`, `%%`, width/padding modifiers like `%02d`, `%ld`/`%lu`)
- **Character classification:** `isdigit`, `isspace`, `isalpha`, `isalnum`, `isupper`, `islower`
- **Other:** `exit` (halts CPU), `abs`, `rand`/`srand`, `qsort`, `strtol`, `sscanf` (minimal)
- **Stubs:** `printf`, `fprintf`, `stderr` — no-op or ignored (DOOM error/debug paths reference these)

This list is a starting point; the final set will be determined by link-time unresolved symbols. Debug output can go to QEMU's serial port if needed.

## doomgeneric Integration

doomgeneric is a portable DOOM engine requiring 6 platform functions:

| Function | Implementation |
|---|---|
| `DG_Init()` | No-op (hardware already initialized). Takes no arguments — screen size is set via `DOOMGENERIC_RESX`/`DOOMGENERIC_RESY` compile defines. |
| `DG_DrawFrame()` | Copy `DG_ScreenBuffer` (640x400, already scaled by doomgeneric) to VESA framebuffer, centered vertically |
| `DG_SleepMs(ms)` | Spin-wait using PIT tick counter |
| `DG_GetTicksMs()` | Return PIT millisecond counter |
| `DG_GetKey(pressed, key)` | Pop from keyboard ring buffer, return scancode → DOOM key mapping |
| `DG_SetWindowTitle(title)` | No-op (no window title on bare-metal framebuffer) |

doomgeneric source is vendored into `src/doom/` (not a git submodule, to keep the build self-contained).

## Project Structure

```
doom-os/
├── Makefile
├── linker.ld
├── src/
│   ├── boot.s                      # Multiboot entry, stack, BSS zero, call kernel_main
│   ├── kernel.c / kernel.h         # kernel_main, initialization sequence
│   ├── gdt.c / gdt.h               # GDT setup
│   ├── gdt_flush.s                 # lgdt + segment reload
│   ├── idt.c / idt.h               # IDT setup
│   ├── isr.s                       # ISR/IRQ assembly stubs
│   ├── isr.c / isr.h               # C-level interrupt dispatcher
│   ├── timer.c / timer.h           # PIT driver
│   ├── keyboard.c / keyboard.h     # PS/2 keyboard driver
│   ├── framebuffer.c / framebuffer.h # VESA framebuffer blitting
│   ├── memory.c / memory.h         # Bump allocator
│   ├── ramdisk.c / ramdisk.h       # WAD ramdisk + fopen/fread/etc shims
│   ├── libc.c / libc.h             # String, formatting, misc shims
│   └── doom/                       # doomgeneric source files
│       ├── doomgeneric.h
│       ├── doomgeneric.c
│       ├── ... (DOOM engine sources)
│       └── doomgeneric_doom_os.c   # Our DG_* implementations
├── grub/
│   └── grub.cfg
├── doom1.wad                       # Shareware WAD (manually placed or downloaded by Makefile)
└── run.sh                          # Calls `wsl make` then launches QEMU from Windows
```

## Build Pipeline

**Toolchain:** WSL Ubuntu with `gcc` (`-m32 -ffreestanding -nostdlib`), `nasm`, `grub-mkrescue`, `xorriso`.

**Steps:**
1. `nasm -f elf32` compiles all `.s` files
2. `gcc -m32 -ffreestanding -fno-pie -nostdlib -nostdinc` compiles all `.c` files
3. `ld -T linker.ld` links into `kernel.elf`
4. `grub-mkrescue` builds ISO: `kernel.elf` at `/boot/kernel.elf`, `DOOM1.WAD` at `/boot/DOOM1.WAD`

**Linker script:** `ENTRY(_start)`. Places `.multiboot` first (must be in first 8KB for GRUB), then `.text`, `.rodata`, `.data`, `.bss`. Defines `__bss_start` and `__bss_end` symbols for BSS zeroing in `boot.s`. Kernel base at 0x100000.

## Run

```bash
"c:/program files/qemu/qemu-system-i386.exe" -cdrom doom-os.iso -m 32
```

## Scope Exclusions

- No sound (no PC speaker, no SB16)
- No mouse support
- No filesystem (WAD is ramdisk only)
- No userspace / process isolation
- No networking
- No real hardware support (QEMU only, though ISO would likely work on real i386 hardware with VESA-compatible GPU)

## Success Criteria

1. `make` produces `doom-os.iso` with no errors
2. QEMU boots the ISO directly into DOOM's title screen
3. Keyboard input works: arrow keys move, Ctrl fires, Enter selects menu items, space opens doors
4. Game is playable at reasonable frame rate (~35 fps, DOOM's native rate)
5. No crashes during normal gameplay of E1M1
