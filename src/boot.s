; Multiboot constants
MBOOT_MAGIC     equ 0x1BADB002
MBOOT_FLAGS     equ 0x00000007  ; align | meminfo | video
MBOOT_CHECKSUM  equ -(MBOOT_MAGIC + MBOOT_FLAGS)

section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM
    dd 0, 0, 0, 0, 0   ; header/load addr fields (unused)
    dd 0    ; mode_type (0 = linear graphics)
    dd 640  ; width
    dd 480  ; height
    dd 32   ; depth

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main
extern __bss_start
extern __bss_end

_start:
    ; Save multiboot registers in callee-saved regs that rep stosd won't clobber
    ; eax = magic, ebx = info pointer (on entry from GRUB)
    mov esi, eax        ; save magic
    mov ebp, ebx        ; save info pointer

    ; Zero BSS FIRST (before using the stack, which is in BSS)
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    shr ecx, 2
    xor eax, eax
    rep stosd

    ; NOW set up stack (BSS is zeroed, stack area is valid)
    mov esp, stack_top

    ; Push multiboot args for kernel_main(magic, mbi_pointer)
    push ebp            ; arg2: multiboot info pointer
    push esi            ; arg1: multiboot magic number
    call kernel_main

    ; Should never return, but halt if it does
    cli
.hang:
    hlt
    jmp .hang
