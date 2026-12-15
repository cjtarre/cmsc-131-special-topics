; Case-insensitive keyword engine for the Search investigator tool.
; The C shell owns the window and the result list; these routines only
; decide which clues match the current keyword and record-kind filters.
BITS 32                                      ; Generate 32-bit instructions for the C/NASM build.

; C linkage: Win32 cdecl names have a leading underscore.
%ifidn __OUTPUT_FORMAT__, win32
    global _tle_search_find_asm
    global _tle_search_record_match_asm
    %define FIND  _tle_search_find_asm
    %define MATCH _tle_search_record_match_asm
%else
    global tle_search_find_asm
    global tle_search_record_match_asm
    %define FIND  tle_search_find_asm
    %define MATCH tle_search_record_match_asm
%endif

section .text                                ; Executable routines; no UI or saved search state lives here.

; Both string pointers must reference valid zero-terminated byte strings.
; C checks record visibility before it calls the record matcher.
; EBX, ESI, EDI and EBP are preserved; EAX, ECX and EDX are scratch registers.

; Find(haystack, needle) -> first match position or NULL.
; Case-insensitive ASCII substring search. An empty needle matches the start.
; cdecl caller pushes needle first, then haystack. EAX holds the return value.
; ESI = haystack cursor, EDI = needle, ECX = needle length, EBX = compare index.
; Frame arguments: [ebp+8] = haystack, [ebp+12] = needle.
FIND:
    push ebp                                 ; Save the caller's frame pointer
    mov ebp, esp                             ; Anchor this function's stack frame
    push ebx                                 ; Preserve callee-saved registers
    push esi                                 ; Preserve the caller's ESI value.
    push edi                                 ; Preserve the caller's EDI value.

    mov esi, [ebp+8]                         ; First argument: haystack pointer
    mov edi, [ebp+12]                        ; Second argument: needle pointer

    cmp byte [edi], 0                        ; An empty needle matches everything
    je .match                                ; Empty query: return the current string start.

    xor ecx, ecx                             ; Measure the needle length once
.length:
    cmp byte [edi+ecx], 0                    ; Look for the query terminator.
    je .scan                                 ; Length now lives in ECX
    inc ecx                                  ; Count one more query byte.
    jmp .length                              ; Continue measuring the query.

.scan:
    cmp byte [esi], 0                        ; Haystack ended without a match
    je .miss                                 ; No remaining start position can contain the query.
    xor ebx, ebx                             ; Restart the comparison at needle index 0

.compare:
    cmp ebx, ecx                             ; Whole needle matched
    jae .match                               ; All query bytes matched this start position.
    mov al, [esi+ebx]                        ; Read the current haystack byte at this candidate position.
    test al, al                              ; Haystack ended before the needle
    jz .miss                                 ; No complete match can start at or after this exhausted suffix.
    mov dl, [edi+ebx]                        ; Read the corresponding query byte.
    cmp al, 'A'                              ; Fold the haystack byte to lowercase
    jb .hay_lower                            ; Bytes below uppercase A need no ASCII folding.
    cmp al, 'Z'                              ; Check the upper end of the uppercase ASCII range.
    ja .hay_lower                            ; Bytes above uppercase Z need no ASCII folding.
    add al, 32                               ; Convert the uppercase haystack byte to lowercase.
.hay_lower:
    cmp dl, 'A'                              ; Fold the needle byte to lowercase
    jb .bytes_ready                          ; This query byte is already outside the uppercase range.
    cmp dl, 'Z'                              ; Check whether the query byte is at most uppercase Z.
    ja .bytes_ready                          ; Keep non-uppercase query bytes unchanged.
    add dl, 32                               ; Convert the uppercase query byte to lowercase.
.bytes_ready:
    cmp al, dl                               ; Compare the two case-folded bytes.
    jne .advance                             ; Mismatch: try the next start position
    inc ebx                                  ; Advance to the next byte within this candidate match.
    jmp .compare                             ; Continue until all query bytes match or one differs.

.advance:
    inc esi                                  ; Slide the start position by one byte
    jmp .scan                                ; Try the query at the next haystack position.

.match:
    mov eax, esi                             ; Return the matching start position
    jmp .done                                ; Use the common register-restoration path.

.miss:
    xor eax, eax                             ; No position matched the needle

.done:
    pop edi                                  ; Restore registers in reverse save order
    pop esi                                  ; Restore the caller's ESI value.
    pop ebx                                  ; Restore the caller's EBX value.
    pop ebp                                  ; Restore the caller's stack frame
    ret                                      ; Return EAX; caller removes the arguments

; Match(title, text, kind, query, kind_filter) -> 1 if shown, else 0.
; Apply the record-kind filter first, then the case-insensitive keyword against
; the title and clue text. An empty query passes every kind-matched record.
; cdecl caller pushes kind_filter first, then query, kind, text and title.
; Frame arguments: +8 title, +12 text, +16 kind, +20 query, +24 kind_filter.
MATCH:
    push ebp                                 ; Save the caller's frame pointer
    mov ebp, esp                             ; Anchor this function's stack frame
    push ebx                                 ; Preserve callee-saved registers
    push esi                                 ; Preserve the caller's ESI value.
    push edi                                 ; Preserve the caller's EDI value.

    mov esi, [ebp+8]                         ; First argument: title pointer
    mov edi, [ebp+12]                        ; Second argument: clue text pointer
    mov eax, [ebp+16]                        ; Third argument: record kind
    mov ebx, [ebp+24]                        ; Fifth argument: kind filter, 0 = all

    test ebx, ebx                            ; A zero filter shows every kind
    jz .kind_ok                              ; Filter zero accepts every record kind.
    cmp eax, ebx                             ; Compare this record kind with the selected filter.
    jne .no                                  ; Filtered-out kinds never match

.kind_ok:
    mov eax, [ebp+20]                        ; Fourth argument: query pointer
    cmp byte [eax], 0                        ; An empty query shows every record
    je .yes                                  ; The kind already matched, so an empty query accepts the clue.

    push eax                                 ; Search the title first
    push esi                                 ; Pass the title pointer to the keyword routine.
    call FIND                                ; Run the NASM case-insensitive substring search.
    add esp, 8                               ; Caller cleans the two pushed arguments
    test eax, eax                            ; Check whether the substring routine returned a match pointer.
    jnz .yes                                 ; A title or clue-text match accepts this record.

    push dword [ebp+20]                      ; Then search the clue text
    push edi                                 ; Pass the clue text pointer to the keyword routine.
    call FIND                                ; Run the NASM case-insensitive substring search.
    add esp, 8                               ; Caller cleans the two pushed arguments
    test eax, eax                            ; Check whether the substring routine returned a match pointer.
    jnz .yes                                 ; A title or clue-text match accepts this record.

.no:
    xor eax, eax                             ; The clue does not pass both filters
    jmp .done                                ; Use the common register-restoration path.

.yes:
    mov eax, 1                               ; The clue passes the kind and keyword filters

.done:
    pop edi                                  ; Restore registers in reverse save order
    pop esi                                  ; Restore the caller's ESI value.
    pop ebx                                  ; Restore the caller's EBX value.
    pop ebp                                  ; Restore the caller's stack frame
    ret                                      ; Return EAX; caller removes the arguments

; ELF-only metadata: the object does not require an executable stack.
%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
