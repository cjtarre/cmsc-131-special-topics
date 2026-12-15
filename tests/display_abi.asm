; Test-only probe: call a cdecl routine with six stack words, then verify
; EBX, ESI, EDI and EBP. Extra argument words are harmless to a cdecl callee.
BITS 32
%ifidn __OUTPUT_FORMAT__, win32
global _tle_display_abi_check
%define CHECK_ABI _tle_display_abi_check
%else
global tle_display_abi_check
%define CHECK_ABI tle_display_abi_check
%endif

section .text
; int check_abi(function, const uint32_t args[6]);
CHECK_ABI:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    push ebp                           ; Recovery frame after EBP is seeded.
    mov edx, [ebp+12]
    push dword [edx+20]
    push dword [edx+16]
    push dword [edx+12]
    push dword [edx+8]
    push dword [edx+4]
    push dword [edx]
    mov ebx, 0x13579bdf
    mov esi, 0x2468ace0
    mov edi, 0x31415926
    mov ebp, 0x27182818
    call [esp+48]                      ; Function pointer in the original frame.
    add esp, 24                        ; cdecl caller removes all argument words.
    xor eax, eax
    cmp ebx, 0x13579bdf
    jne .done
    cmp esi, 0x2468ace0
    jne .done
    cmp edi, 0x31415926
    jne .done
    cmp ebp, 0x27182818
    jne .done
    inc eax
.done:
    pop ebp
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
