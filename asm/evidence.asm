; Claim this module in docs/TEAM_TASKS.md before starting your branch.
; int32_t __cdecl tle_evaluate_link_asm(const TleClaim*, const TleEvidence*);
; TODO: reproduce the documented rules in src/game/evidence_reference.c.
; Return TLE_PENDING until those rules have been implemented and verified.
BITS 32
%include "records.inc"

%ifidn __OUTPUT_FORMAT__, win32
    global _tle_interpretation_matches_asm
    %define MATCH_POINT _tle_interpretation_matches_asm
    global _tle_evaluate_link_asm
    %define ENTRY_POINT _tle_evaluate_link_asm
%else
    global tle_interpretation_matches_asm
    %define MATCH_POINT tle_interpretation_matches_asm
    global tle_evaluate_link_asm
    %define ENTRY_POINT tle_evaluate_link_asm
%endif

section .text
ENTRY_POINT:
    push ebp
    mov ebp, esp
    ; [ebp+8] = claim pointer, [ebp+12] = evidence pointer.
    ; Preserve ebx, esi, edi if used. The caller cleans arguments.
    mov eax, TLE_PENDING
    pop ebp
    ret

; int32_t __cdecl tle_interpretation_matches_asm(int32_t computed, int32_t chosen);
; TODO: return 1 only for equal classifications in [0,2], otherwise 0.
MATCH_POINT:
    mov eax, TLE_PENDING
    ret

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
