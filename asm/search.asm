; Case-insensitive keyword engine for the Search investigator tool.
; The C shell owns the window and the result list; these routines only
; decide which clues match the current keyword and record-kind filters.
BITS 32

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

section .text

; Find(haystack, needle) -> first match position or NULL.
; Case-insensitive ASCII substring search. An empty needle matches the start.
; cdecl caller pushes needle first, then haystack. EAX holds the return value.
; ESI = haystack cursor, EDI = needle, ECX = needle length, EBX = compare index.
FIND:
    push ebp                            ; Save the caller's frame pointer
    mov ebp, esp                        ; Anchor this function's stack frame
    push ebx                            ; Preserve callee-saved registers
    push esi
    push edi

    mov esi, [ebp+8]                    ; First argument: haystack pointer
    mov edi, [ebp+12]                   ; Second argument: needle pointer

    cmp byte [edi], 0                   ; An empty needle matches everything
    je .match

    xor ecx, ecx                        ; Measure the needle length once
.length:
    cmp byte [edi+ecx], 0
    je .scan                            ; Length now lives in ECX
    inc ecx
    jmp .length

.scan:
    cmp byte [esi], 0                   ; Haystack ended without a match
    je .miss
    xor ebx, ebx                        ; Restart the comparison at needle index 0

.compare:
    cmp ebx, ecx                        ; Whole needle matched
    jae .match
    mov al, [esi+ebx]
    test al, al                         ; Haystack ended before the needle
    jz .miss
    mov dl, [edi+ebx]
    cmp al, 'A'                         ; Fold the haystack byte to lowercase
    jb .hay_lower
    cmp al, 'Z'
    ja .hay_lower
    add al, 32
.hay_lower:
    cmp dl, 'A'                         ; Fold the needle byte to lowercase
    jb .bytes_ready
    cmp dl, 'Z'
    ja .bytes_ready
    add dl, 32
.bytes_ready:
    cmp al, dl
    jne .advance                        ; Mismatch: try the next start position
    inc ebx
    jmp .compare

.advance:
    inc esi                             ; Slide the start position by one byte
    jmp .scan

.match:
    mov eax, esi                        ; Return the matching start position
    jmp .done

.miss:
    xor eax, eax                        ; No position matched the needle

.done:
    pop edi                             ; Restore registers in reverse save order
    pop esi
    pop ebx
    pop ebp                             ; Restore the caller's stack frame
    ret                                 ; Return EAX; caller removes the arguments

; Match(title, text, kind, query, kind_filter) -> 1 if shown, else 0.
; Apply the record-kind filter first, then the case-insensitive keyword against
; the title and clue text. An empty query passes every kind-matched record.
; cdecl caller pushes kind_filter first, then query, kind, text and title.
MATCH:
    push ebp                            ; Save the caller's frame pointer
    mov ebp, esp                        ; Anchor this function's stack frame
    push ebx                            ; Preserve callee-saved registers
    push esi
    push edi

    mov esi, [ebp+8]                    ; First argument: title pointer
    mov edi, [ebp+12]                   ; Second argument: clue text pointer
    mov eax, [ebp+16]                   ; Third argument: record kind
    mov ebx, [ebp+24]                   ; Fifth argument: kind filter, 0 = all

    test ebx, ebx                       ; A zero filter shows every kind
    jz .kind_ok
    cmp eax, ebx
    jne .no                             ; Filtered-out kinds never match

.kind_ok:
    mov eax, [ebp+20]                   ; Fourth argument: query pointer
    cmp byte [eax], 0                   ; An empty query shows every record
    je .yes

    push eax                            ; Search the title first
    push esi
    call FIND
    add esp, 8                          ; Caller cleans the two pushed arguments
    test eax, eax
    jnz .yes

    push dword [ebp+20]                 ; Then search the clue text
    push edi
    call FIND
    add esp, 8                          ; Caller cleans the two pushed arguments
    test eax, eax
    jnz .yes

.no:
    xor eax, eax                        ; The clue does not pass both filters
    jmp .done

.yes:
    mov eax, 1                          ; The clue passes the kind and keyword filters

.done:
    pop edi                             ; Restore registers in reverse save order
    pop esi
    pop ebx
    pop ebp                             ; Restore the caller's stack frame
    ret                                 ; Return EAX; caller removes the arguments

; ELF-only metadata: the object does not require an executable stack.
%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
