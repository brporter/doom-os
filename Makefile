CC = gcc
AS = nasm
LD = ld

CFLAGS = -m32 -ffreestanding -fno-pie -nostdlib -nostdinc -Wall -Wextra -O2 \
         -isystem /usr/lib/gcc/x86_64-linux-gnu/13/include \
         -fno-stack-protector -Isrc/include -Isrc -Isrc/doom \
         -DDOOMGENERIC_RESX=640 -DDOOMGENERIC_RESY=400
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

# Source files
ASM_SRCS = src/boot.s src/gdt_flush.s src/isr_stubs.s
C_SRCS = src/kernel.c src/gdt.c src/idt.c src/isr.c src/timer.c \
         src/keyboard.c src/framebuffer.c src/memory.c src/ramdisk.c src/libc.c

# DOOM source files
DOOM_SRCS = $(wildcard src/doom/*.c)
DOOM_OBJS = $(DOOM_SRCS:.c=.o)

# Object files
ASM_OBJS = $(ASM_SRCS:.s=.o)
C_OBJS = $(C_SRCS:.c=.o)
OBJS = $(ASM_OBJS) $(C_OBJS) $(DOOM_OBJS)

# Output
KERNEL = kernel.elf
ISO = doom-os.iso

.PHONY: all clean iso

all: iso

$(KERNEL): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ --start-group $^ --end-group

%.o: %.s
	$(AS) $(ASFLAGS) -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

iso: $(KERNEL)
	mkdir -p isodir/boot/grub
	cp $(KERNEL) isodir/boot/kernel.elf
	cp grub/grub.cfg isodir/boot/grub/grub.cfg
	@if [ -f doom1.wad ]; then cp doom1.wad isodir/boot/doom1.wad; fi
	grub-mkrescue -o $(ISO) isodir 2>/dev/null
	rm -rf isodir

clean:
	rm -f $(OBJS) $(KERNEL) $(ISO)
	rm -rf isodir
