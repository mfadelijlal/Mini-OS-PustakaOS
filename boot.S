/* boot.S - titik masuk kernel + stub interrupt (Multiboot, 32-bit x86) */
.set MAGIC,    0x1BADB002
.set FLAGS,    0
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .text
.globl _start
_start:
    mov $stack_top, %esp
    push %ebx                /* argumen 2: pointer info dari bootloader */
    push %eax                /* argumen 1: magic number dari bootloader */
    call kmain
1:  cli
    hlt
    jmp 1b

/* ---- Stub interrupt: simpan semua register, panggil C, tukar stack (CONTEXT SWITCH) ---- */
.macro SWITCH_STUB name, handler
.globl \name
\name:
    pusha                   /* simpan eax,ecx,edx,ebx,esp,ebp,esi,edi */
    push %esp               /* argumen: stack pointer thread yang sedang jalan */
    call \handler           /* handler mengembalikan stack pointer thread berikutnya */
    add $4, %esp
    mov %eax, %esp          /* <-- pindah ke stack thread lain = context switch */
    popa                    /* pulihkan register thread berikutnya */
    iret                    /* lanjutkan eksekusi thread berikutnya */
.endm

SWITCH_STUB irq0_stub,  timer_handler     /* interrupt timer (preemption) */
SWITCH_STUB yield_stub, yield_handler     /* int 0x80 (thread menyerahkan CPU) */

/* ---- Stub exception CPU (untuk debugging) ---- */
.macro EXC n
.globl exc\n
exc\n:
    pushl $\n
    jmp exc_common
.endm
EXC 0
EXC 6
EXC 8
EXC 13
EXC 14
exc_common:
    call exc_handler
1:  cli
    hlt
    jmp 1b
