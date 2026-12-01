; Ring-3 entry: initial stack is [argc][argv...][NULL][strings].
BITS 64
global _start
extern editor_main
extern __bss_start
extern __bss_end
%define SYS_EXIT 60

section .text
_start:
    lea rdi, [rel __bss_start]
    lea rcx, [rel __bss_end]
    sub rcx, rdi
    shr rcx, 3
    xor eax, eax
    cld
    rep stosq
    pop rdi                 ; argc
    mov rsi, rsp            ; argv
    and rsp, -16
    call editor_main
    mov edi, eax
    mov eax, SYS_EXIT
    syscall
    ud2

section .note.GNU-stack noalloc noexec nowrite progbits
