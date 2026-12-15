; int32_t __cdecl tle_search_match_asm(const char *haystack, const char *needle);
; Case-insensitive ASCII substring search for the evidence search tool.
; Returns 1 when the needle appears in the haystack and 0 otherwise.
; An empty needle matches any haystack, so an empty query shows every clue.
BITS 32
%ifidn __OUTPUT_FORMAT__, win32
    global _tle_search_match_asm
    %define SEARCH_MATCH _tle_search_match_asm
%else
    global tle_search_match_asm
    %define SEARCH_MATCH tle_search_match_asm
%endif
section .text
SEARCH_MATCH:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov esi, [ebp+8]                ; haystack
    mov edi, [ebp+12]               ; needle
    test esi, esi
    jz .no                          ; a NULL haystack cannot match
    test edi, edi
    jz .yes                         ; a NULL needle means no keyword was typed
.next_start:
    mov edx, esi                    ; this attempt begins at the haystack cursor
    mov edi, [ebp+12]               ; restart the needle at every position
.compare:
    mov bl, [edi]
    test bl, bl
    jz .yes                         ; consumed the entire needle
    mov al, [edx]
    test al, al
    jz .no                          ; haystack ended before the needle did
    cmp al, 'A'                     ; fold ASCII A-Z into a-z
    jb .hay_folded
    cmp al, 'Z'
    ja .hay_folded
    add al, 32
.hay_folded:
    cmp bl, 'A'
    jb .needle_folded
    cmp bl, 'Z'
    ja .needle_folded
    add bl, 32
.needle_folded:
    cmp al, bl
    jne .next_char
    inc edx
    inc edi
    jmp .compare
.next_char:
    inc esi
    cmp byte [esi], 0
    jne .next_start
.no:
    xor eax, eax
    jmp .done
.yes:
    mov eax, 1
.done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
