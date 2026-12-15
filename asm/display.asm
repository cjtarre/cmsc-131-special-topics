; Display preference rules. C owns controls, preview drawing and the Apply callback.
BITS 32

%macro EXPORT 1
%ifidn __OUTPUT_FORMAT__, win32
    global _%1
    %define %1 _%1
%else
    global %1
%endif
%endmacro

EXPORT tle_display_copy_asm
EXPORT tle_display_defaults_asm
EXPORT tle_display_valid_asm
EXPORT tle_display_commit_asm
EXPORT tle_display_size_asm
EXPORT tle_display_preset_asm
EXPORT tle_display_toggle_contrast_asm
EXPORT tle_display_cycle_asm
EXPORT tle_display_preset_index_asm

%define SIZE 0
%define CONTRAST 4

section .text

; Copy(destination, source): begin a draft without changing saved preferences.
tle_display_copy_asm:
    xor eax, eax
    mov ecx, [esp+4]
    mov edx, [esp+8]
    test ecx, ecx
    jz .done
    test edx, edx
    jz .done
    mov eax, [edx+SIZE]
    mov edx, [edx+CONTRAST]             ; Load both fields before any writes.
    mov [ecx+SIZE], eax
    mov [ecx+CONTRAST], edx
    mov eax, 1
.done:
    ret

; Defaults(draft): change only the draft; Apply remains a separate operation.
tle_display_defaults_asm:
    xor eax, eax
    mov ecx, [esp+4]
    test ecx, ecx
    jz .done
    mov dword [ecx+SIZE], 18
    mov dword [ecx+CONTRAST], 0
    inc eax
.done:
    ret

; Valid(draft): text size must be 14-22 and contrast must be exactly 0 or 1.
tle_display_valid_asm:
    xor eax, eax
    mov ecx, [esp+4]
    test ecx, ecx
    jz .done
    cmp dword [ecx+SIZE], 14
    jl .done
    cmp dword [ecx+SIZE], 22
    jg .done
    cmp dword [ecx+CONTRAST], 1
    ja .done                          ; Unsigned compare also rejects negatives.
    inc eax
.done:
    ret

; Commit(saved, draft): reject invalid values before either saved field changes.
tle_display_commit_asm:
    push ebp
    mov ebp, esp
    xor eax, eax
    cmp dword [ebp+8], 0
    je .done
    push dword [ebp+12]
    call tle_display_valid_asm
    add esp, 4
    test eax, eax
    jz .done
    push dword [ebp+12]
    push dword [ebp+8]
    call tle_display_copy_asm
    add esp, 8
.done:
    pop ebp
    ret

; Size(draft, size): an exact pixel choice preserves contrast.
tle_display_size_asm:
    xor eax, eax
    mov ecx, [esp+4]
    mov edx, [esp+8]
    test ecx, ecx
    jz .done
    cmp edx, 14
    jl .done
    cmp edx, 22
    jg .done
    mov [ecx+SIZE], edx
    inc eax
.done:
    ret

; Preset(draft, index): Small, Default and Large affect size only.
tle_display_preset_asm:
    xor eax, eax
    mov ecx, [esp+4]
    mov edx, [esp+8]
    test ecx, ecx
    jz .done
    cmp edx, 2
    ja .done
    lea edx, [edx*4+14]
    mov [ecx+SIZE], edx
    inc eax
.done:
    ret

; Toggle(draft): reject malformed flags instead of normalizing arbitrary values.
tle_display_toggle_contrast_asm:
    xor eax, eax
    mov ecx, [esp+4]
    test ecx, ecx
    jz .done
    cmp dword [ecx+CONTRAST], 1
    ja .done
    xor dword [ecx+CONTRAST], 1
    inc eax
.done:
    ret

; Cycle(draft, step): keyboard arrows wrap at the supported size boundaries.
tle_display_cycle_asm:
    xor eax, eax
    mov ecx, [esp+4]
    mov edx, [esp+8]
    test ecx, ecx
    jz .done
    cmp dword [ecx+SIZE], 14
    jl .done
    cmp dword [ecx+SIZE], 22
    jg .done
    cmp edx, 1
    je .forward
    cmp edx, -1
    jne .done
    mov edx, [ecx+SIZE]
    dec edx
    cmp edx, 14
    jge .store
    mov edx, 22
    jmp .store
.forward:
    mov edx, [ecx+SIZE]
    inc edx
    cmp edx, 22
    jle .store
    mov edx, 14
.store:
    mov [ecx+SIZE], edx
    inc eax
.done:
    ret

; PresetIndex(draft) -> 0, 1, 2, or -1 when the exact size is custom.
tle_display_preset_index_asm:
    mov eax, -1
    mov ecx, [esp+4]
    test ecx, ecx
    jz .done
    mov edx, [ecx+SIZE]
    cmp edx, 14
    je .small
    cmp edx, 18
    je .normal
    cmp edx, 22
    jne .done
    mov eax, 2
    ret
.small:
    xor eax, eax
    ret
.normal:
    mov eax, 1
.done:
    ret

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
