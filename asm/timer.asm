; 64-bit timer arithmetic used by src/features/timer.c.
BITS 32                  ; Build a 32-bit object because the game is linked as Win32.

%ifidn __OUTPUT_FORMAT__, win32
    ; Win32 C symbols have a leading underscore.
    global _tle_timer_elapsed_ms_asm
    global _tle_timer_add_paused_ms_asm
    ; Use these names in the functions below for the Win32 build.
    %define TIMER_ELAPSED _tle_timer_elapsed_ms_asm
    %define TIMER_ADD_PAUSED _tle_timer_add_paused_ms_asm
%else
    ; Other 32-bit targets use the unmodified C symbol names.
    global tle_timer_elapsed_ms_asm
    global tle_timer_add_paused_ms_asm
    %define TIMER_ELAPSED tle_timer_elapsed_ms_asm
    %define TIMER_ADD_PAUSED tle_timer_add_paused_ms_asm
%endif

section .text            ; Executable code starts here.

; uint64_t __cdecl tle_timer_elapsed_ms_asm(uint64_t now,
;                                          uint64_t started_ms,
;                                          uint64_t total_paused_ms);
TIMER_ELAPSED:
    push ebp             ; Save the caller's base pointer.
    mov ebp, esp         ; Use ebp to address the arguments on the stack.

    mov eax, [ebp+8]     ; Load the low 32 bits of now.
    mov edx, [ebp+12]    ; Load the high 32 bits of now.
    sub eax, [ebp+16]    ; Subtract the low 32 bits of started_ms.
    sbb edx, [ebp+20]    ; Subtract the high bits and any borrow from the low subtraction.
    jc .zero             ; A borrow means now is earlier than started_ms.

    sub eax, [ebp+24]    ; Subtract the low 32 bits of total_paused_ms.
    sbb edx, [ebp+28]    ; Subtract the high bits and propagated borrow.
    jc .zero             ; Paused time cannot make elapsed time negative.

    pop ebp              ; Restore the caller's base pointer.
    ret                  ; Return elapsed time in EDX:EAX (high:low).

.zero:
    xor eax, eax         ; Return zero in the low 32 bits.
    xor edx, edx         ; Return zero in the high 32 bits.
    pop ebp              ; Restore the caller's base pointer.
    ret                  ; Return 0 to C.

; uint64_t __cdecl tle_timer_add_paused_ms_asm(uint64_t total_paused_ms,
;                                             uint64_t pause_duration_ms);
TIMER_ADD_PAUSED:
    push ebp             ; Save the caller's base pointer.
    mov ebp, esp         ; Use ebp to address the arguments on the stack.

    mov eax, [ebp+8]     ; Load the low 32 bits of total_paused_ms.
    mov edx, [ebp+12]    ; Load the high 32 bits of total_paused_ms.
    add eax, [ebp+16]    ; Add the low 32 bits of pause_duration_ms.
    adc edx, [ebp+20]    ; Add the high bits and carry from the low addition.
    jnc .done            ; No carry means the 64-bit sum fits.

    mov eax, -1          ; Saturate the low 32 bits at UINT64_MAX.
    mov edx, -1          ; Saturate the high 32 bits at UINT64_MAX.

.done:
    pop ebp              ; Restore the caller's base pointer.
    ret                  ; Return the sum or UINT64_MAX in EDX:EAX.

%ifidn __OUTPUT_FORMAT__, elf32
    ; Mark the stack as non-executable for ELF32 builds.
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
