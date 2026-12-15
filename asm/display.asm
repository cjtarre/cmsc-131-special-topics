; Display preference rules. C owns controls, preview drawing and the Apply callback.
; Win32 cdecl: the caller removes arguments and receives an integer result in EAX.
; Only EAX, ECX and EDX are scratch registers; EBX, ESI, EDI and EBP are preserved.
; Mutations return 1 on success or 0 without writes when an input is rejected.
BITS 32                                      ; Generate 32-bit instructions.

; Export the C name with a leading underscore for Win32, or unchanged for ELF tests.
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

%define SIZE 0                               ; text_size field in the shared eight-byte TleDisplayDraft.
%define CONTRAST 4                           ; high_contrast field; only 0 and 1 are valid.

section .text                                ; Executable preference rules; no drawing or Win32 calls.

; Copy(destination, source): begin a draft without changing saved preferences.
; Entry stack: [esp+4] destination, [esp+8] source. The copy also supports self-assignment.
tle_display_copy_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    mov edx, [esp+8]                         ; Load the source pointer.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    test edx, edx                            ; Check that the source pointer is present.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    mov eax, [edx+SIZE]                      ; Read the source text size.
    mov edx, [edx+CONTRAST]                  ; Load both fields before any writes.
    mov [ecx+SIZE], eax                      ; Copy the text size into the destination draft.
    mov [ecx+CONTRAST], edx                  ; Copy contrast into the destination draft.
    mov eax, 1                               ; Return success.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Defaults(draft): change only the draft; Apply remains a separate operation.
; Entry stack: [esp+4] draft. Null draft returns 0; this never commits saved preferences.
tle_display_defaults_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    mov dword [ecx+SIZE], 18                 ; Restore the default text size in the draft.
    mov dword [ecx+CONTRAST], 0              ; Restore normal contrast in the draft.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Valid(draft): text size must be 14-22 and contrast must be exactly 0 or 1.
; Entry stack: [esp+4] draft. Return 1 for valid values; validation never writes to the draft.
tle_display_valid_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    cmp dword [ecx+SIZE], 14                 ; Check the lowest supported text size.
    jl .done                                 ; Reject a size below the minimum.
    cmp dword [ecx+SIZE], 22                 ; Check the highest supported text size.
    jg .done                                 ; Reject a size above the maximum.
    cmp dword [ecx+CONTRAST], 1              ; Accept only the unsigned flag values 0 and 1.
    ja .done                                 ; Unsigned compare also rejects negatives.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Commit(saved, draft): reject invalid values before either saved field changes.
; Frame arguments: [ebp+8] saved, [ebp+12] draft. Both fields commit only after validation.
tle_display_commit_asm:
    push ebp                                 ; Preserve the caller's frame pointer.
    mov ebp, esp                             ; Keep argument addresses stable across nested calls.
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    cmp dword [ebp+8], 0                     ; Check the saved-preferences destination.
    je .done                                 ; Keep saved preferences unchanged when the destination is absent.
    push dword [ebp+12]                      ; Pass the draft pointer to the validation/copy helper.
    call tle_display_valid_asm               ; Check every draft value before committing either field.
    add esp, 4                               ; Remove the validation argument.
    test eax, eax                            ; Check the validation result before writing saved values.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    push dword [ebp+12]                      ; Pass the draft pointer to the validation/copy helper.
    push dword [ebp+8]                       ; Pass the saved-preferences destination to the copy helper.
    call tle_display_copy_asm                ; Copy both validated preferences into saved storage.
    add esp, 8                               ; Remove both copy arguments.
.done:
    pop ebp                                  ; Restore the caller's frame pointer.
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Size(draft, size): an exact pixel choice preserves contrast.
; Entry stack: [esp+4] draft, [esp+8] pixel size. Contrast remains unchanged.
tle_display_size_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    mov edx, [esp+8]                         ; Load the requested size, preset index or keyboard step.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    cmp edx, 14                              ; Check the lowest allowed exact size.
    jl .done                                 ; Reject a size below the minimum.
    cmp edx, 22                              ; Check the highest allowed exact size.
    jg .done                                 ; Reject a size above the maximum.
    mov [ecx+SIZE], edx                      ; Store only the new size; leave contrast unchanged.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Preset(draft, index): Small, Default and Large affect size only.
; Entry stack: [esp+4] draft, [esp+8] index: 0 Small, 1 Default, 2 Large.
tle_display_preset_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    mov edx, [esp+8]                         ; Load the requested size, preset index or keyboard step.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    cmp edx, 2                               ; Check the highest valid preset index.
    ja .done                                 ; Reject out-of-range unsigned values, including negative inputs.
    lea edx, [edx*4+14]                      ; Map preset indices 0/1/2 to 14/18/22 pixels.
    mov [ecx+SIZE], edx                      ; Store only the new size; leave contrast unchanged.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Toggle(draft): reject malformed flags instead of normalizing arbitrary values.
; Entry stack: [esp+4] draft. Only the contrast bit changes; size remains unchanged.
tle_display_toggle_contrast_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    cmp dword [ecx+CONTRAST], 1              ; Accept only the unsigned flag values 0 and 1.
    ja .done                                 ; Reject out-of-range unsigned values, including negative inputs.
    xor dword [ecx+CONTRAST], 1              ; Flip contrast between 0 and 1.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; Cycle(draft, step): keyboard arrows wrap at the supported size boundaries.
; Entry stack: [esp+4] draft, [esp+8] step (+1 or -1). Contrast remains unchanged.
tle_display_cycle_asm:
    xor eax, eax                             ; Default to failure until the requested operation succeeds.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    mov edx, [esp+8]                         ; Load the requested size, preset index or keyboard step.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    cmp dword [ecx+SIZE], 14                 ; Check the lowest supported text size.
    jl .done                                 ; Reject a size below the minimum.
    cmp dword [ecx+SIZE], 22                 ; Check the highest supported text size.
    jg .done                                 ; Reject a size above the maximum.
    cmp edx, 1                               ; Recognize a forward keyboard step.
    je .forward                              ; Increase size by one pixel.
    cmp edx, -1                              ; Recognize a backward keyboard step.
    jne .done                                ; Reject any step except +1 or -1.
    mov edx, [ecx+SIZE]                      ; Read the current text size.
    dec edx                                  ; Move down by one pixel.
    cmp edx, 14                              ; Check the lowest allowed exact size.
    jge .store                               ; The decremented size is still within range.
    mov edx, 22                              ; Wrap backward from 14 pixels to 22.
    jmp .store                               ; Save the wrapped or adjusted size.
.forward:
    mov edx, [ecx+SIZE]                      ; Read the current text size.
    inc edx                                  ; Move up by one pixel.
    cmp edx, 22                              ; Check the highest allowed exact size.
    jle .store                               ; The incremented size is still within range.
    mov edx, 14                              ; Wrap forward from 22 pixels to 14.
.store:
    mov [ecx+SIZE], edx                      ; Store only the new size; leave contrast unchanged.
    inc eax                                  ; Report success after the permitted operation.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

; PresetIndex(draft) -> 0, 1, 2, or -1 when the exact size is custom.
; Entry stack: [esp+4] draft. EAX returns 0/1/2, or -1 for a custom size/null draft.
tle_display_preset_index_asm:
    mov eax, -1                              ; Default to no matching preset.
    mov ecx, [esp+4]                         ; Load the destination or draft pointer.
    test ecx, ecx                            ; Check the draft/destination pointer before reading or writing it.
    jz .done                                 ; Return without writes when the required input or validation is missing.
    mov edx, [ecx+SIZE]                      ; Read the current text size.
    cmp edx, 14                              ; Compare against the Small preset size.
    je .small                                ; Return preset index 0 for 14 pixels.
    cmp edx, 18                              ; Compare against the Default preset size.
    je .normal                               ; Return preset index 1 for 18 pixels.
    cmp edx, 22                              ; Compare against the Large preset size.
    jne .done                                ; No preset matches this custom size.
    mov eax, 2                               ; Preset index 2 identifies Large.
    ret                                      ; Return the result in EAX; C removes the stack arguments.
.small:
    xor eax, eax                             ; Preset index 0 identifies Small.
    ret                                      ; Return the result in EAX; C removes the stack arguments.
.normal:
    mov eax, 1                               ; Preset index 1 identifies Default.
.done:
    ret                                      ; Return the result in EAX; C removes the stack arguments.

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
