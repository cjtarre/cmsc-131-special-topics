; Notebook storage for three cases. C reads/writes the Win32 editor; NASM owns the saved buffers.
; Win32 cdecl: arguments arrive on the stack, EAX returns a value, and the caller removes arguments.
; EBX, ESI, EDI and EBP must survive each call. Scratch registers EAX, ECX and EDX may change.
; Saved text is UTF-16: each wchar_t is two bytes in this 32-bit Windows build.

struc NotebookEntry
    .case_id: resd 1                         ; +0: reserved case-ID slot; lookup uses the array index.
    .text: resd 1                            ; +4: pointer to saved text, or NULL when no buffer exists.
    .capacity: resd 1                        ; +8: allocated UTF-16 units, including the terminator.
endstruc

%define TLE_MAX_CASES 3                      ; Accepted case IDs are 1 through 3.

section .bss                                 ; Zero-initialized storage; no saved notes at startup.
align 16
_s_notes: resb NotebookEntry_size * TLE_MAX_CASES ; Reserve three 12-byte entries.

; Exported names include the underscore expected by 32-bit Windows C.
global _nb_fetch
global _nb_load_text
global _nb_save_text
global _nb_clear
global _s_notes                             ; Tests inspect the same storage used by production.

%define FETCH _nb_fetch
%define LOAD _nb_load_text
%define SAVE _nb_save_text
%define CLEAR _nb_clear

extern _realloc                              ; Resize a heap buffer; NULL means allocation failed.
extern _free                                 ; Release a heap buffer.
extern _memcpy                               ; Copy the requested number of bytes.

section .data
global _realloc_hook
_realloc_hook: dd _realloc                   ; Production uses realloc; tests can inject failure.

section .text

; nb_fetch(case_id) -> NotebookEntry* in EAX, or NULL for an invalid ID.
; Entry stack: [esp+4] = case_id. Returning an entry does not allocate its text.
FETCH:
    mov ecx, [esp + 4]                       ; Read the requested case ID.
    cmp ecx, 1                               ; Check the lowest valid ID.
    jl .invalid                              ; Reject zero and negative IDs.
    cmp ecx, TLE_MAX_CASES                   ; Check the highest valid ID.
    jg .invalid                              ; Reject an ID beyond the three entries.

    dec ecx                                  ; Convert case IDs 1-3 into array indices 0-2.
    imul eax, ecx, NotebookEntry_size        ; Multiply the index by the 12-byte entry size.
    add eax, _s_notes                        ; Convert the byte offset into an entry pointer.
    ret                                      ; Return that pointer; the caller removes case_id.

.invalid:
    xor eax, eax                             ; NULL indicates that no entry matched the ID.
    ret                                      ; Return without accessing an invalid array entry.

; nb_load_text(case_id) -> saved UTF-16 pointer in EAX, or NULL when absent/invalid.
; Entry stack: [esp+4] = case_id. C converts NULL to an empty editor string.
LOAD:
    push dword [esp + 4]                     ; Forward case_id to the lookup helper.
    call FETCH                               ; EAX receives the entry pointer or NULL.
    add esp, 4                               ; Remove the helper's one stack argument.

    test eax, eax                            ; Check whether lookup found a valid entry.
    jz .done                                 ; Keep EAX as NULL when the case ID was invalid.
    mov eax, [eax + NotebookEntry.text]      ; Return the entry's text pointer, possibly NULL.
.done:
    ret                                      ; The buffer remains owned by the Notebook module.

; nb_save_text(case_id, src_text, len) -> 1 on success, 0 on invalid ID/size or allocation failure.
; Entry stack: [esp+4] = case_id, [esp+8] = source pointer, [esp+12] = UTF-16 length.
; The source must contain len text units followed by a terminator. C supplies this temporary buffer.
; Once EBX/ESI/EDI are pushed, those arguments move to esp+16, esp+20 and esp+24.
SAVE:
    push ebx                                 ; Preserve the register used for the entry pointer.
    push esi                                 ; Preserve the register used for the source pointer.
    push edi                                 ; Preserve the register used for the text length.

    mov esi, [esp + 20]                      ; Keep the source pointer across helper/CRT calls.
    mov edi, [esp + 24]                      ; Keep len across helper/CRT calls.

    push dword [esp + 16]                    ; Pass case_id to the lookup helper.
    call FETCH                               ; EAX receives the validated entry pointer.
    add esp, 4                               ; Remove the lookup argument.
    test eax, eax                            ; Check whether this case has a valid storage entry.
    jz .fail                                 ; Reject an invalid case without changing saved notes.
    mov ebx, eax                             ; Keep the entry pointer across allocation and copying.

    cmp edi, 0x7ffffffe                      ; Largest len whose (len+1)*2 fits in 32 bits.
    ja .fail                                 ; Reject overflow before allocation or copying.

    lea eax, [edi + 1]                       ; Include one UTF-16 unit for the terminating zero.
    cmp eax, [ebx + NotebookEntry.capacity]  ; Compare needed units with current capacity.
    jbe .copy                                ; Reuse the buffer when it already has enough room.

    push eax                                 ; Preserve needed units while realloc uses scratch registers.
    shl eax, 1                               ; Convert UTF-16 units to bytes: needed * 2.
    push eax                                 ; realloc argument 2: requested byte count.
    push dword [ebx + NotebookEntry.text]    ; realloc argument 1: current buffer, possibly NULL.
    call [_realloc_hook]                     ; Resize storage through the production/test allocator.
    add esp, 8                               ; Remove both realloc arguments.
    pop ecx                                  ; Recover needed units for the capacity field.

    test eax, eax                            ; realloc returns NULL when it cannot allocate.
    jz .fail                                 ; Keep the original pointer and capacity on failure.

    mov [ebx + NotebookEntry.text], eax      ; Remember the successfully resized buffer.
    mov [ebx + NotebookEntry.capacity], ecx  ; Store capacity in UTF-16 units, not bytes.

.copy:
    mov ecx, [ebx + NotebookEntry.text]      ; Load the destination buffer.
    test ecx, ecx                            ; Check the destination before writing through it.
    jz .success                              ; Defensive no-buffer exit; valid saves normally allocated above.

    test edi, edi                            ; Check whether the saved text is empty.
    jz .zero_len                             ; Empty text needs only its terminating zero.

    lea eax, [edi * 2 + 2]                   ; Copy len UTF-16 units plus the terminator, in bytes.
    push eax                                 ; memcpy argument 3: byte count.
    push esi                                 ; memcpy argument 2: temporary editor text.
    push ecx                                 ; memcpy argument 1: saved case buffer.
    call _memcpy                             ; Replace the previous note with the current draft.
    add esp, 12                              ; Remove all three memcpy arguments.
    jmp .success                             ; Return the successful-save result.

.zero_len:
    mov word [ecx], 0                        ; Write an empty UTF-16 string without freeing capacity.

.success:
    mov eax, 1                               ; Report that the note was saved.
    jmp .cleanup                             ; Restore the caller's preserved registers.

.fail:
    xor eax, eax                             ; Report failure so C can retain the editor draft.

.cleanup:
    pop edi                                  ; Restore registers in reverse push order.
    pop esi                                  ; Restore the caller's ESI value.
    pop ebx                                  ; Restore the caller's EBX value.
    ret                                      ; C removes the original three arguments.

; nb_clear(case_id): free only this case's saved buffer; return value is unused.
; Entry stack: [esp+4] = case_id. Invalid IDs and already-empty entries are ignored.
CLEAR:
    push dword [esp + 4]                     ; Pass the chosen case ID to the lookup helper.
    call FETCH                               ; EAX receives the entry pointer or NULL.
    add esp, 4                               ; Remove the lookup argument.
    test eax, eax                            ; Check whether the case ID was valid.
    jz .done                                 ; Invalid IDs have nothing to clear.

    mov ecx, [eax + NotebookEntry.text]      ; Load the case's existing text buffer.
    test ecx, ecx                            ; Check whether a buffer was allocated.
    jz .done                                 ; An already-empty entry needs no free call.

    push ebx                                 ; Preserve EBX only on the path that uses it.
    mov ebx, eax                             ; Keep the entry pointer across the CRT free call.

    push ecx                                 ; free argument 1: the saved text buffer.
    call _free                               ; Release this case's allocation.
    add esp, 4                               ; Remove free's one argument.

    xor eax, eax                             ; Use zero to reset the released buffer fields.
    mov [ebx + NotebookEntry.text], eax      ; Clear the old pointer so it cannot be reused.
    mov [ebx + NotebookEntry.capacity], eax  ; Record that no text storage remains allocated.

    pop ebx                                  ; Restore the caller's EBX value.
.done:
    ret                                      ; Other cases' saved notes remain untouched.
