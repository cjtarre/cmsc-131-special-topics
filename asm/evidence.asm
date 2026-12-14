; Classify one claim/evidence pair, then check the player's interpretation.
; Typed records come from C. This routine does not parse the story text.
BITS 32
%include "records.inc"

; C linkage: Win32 cdecl names have a leading underscore.
%ifidn __OUTPUT_FORMAT__, win32
    global _tle_evaluate_link_asm
    global _tle_interpretation_matches_asm
    %define EVALUATE _tle_evaluate_link_asm
    %define MATCH _tle_interpretation_matches_asm
%else
    global tle_evaluate_link_asm
    global tle_interpretation_matches_asm
    %define EVALUATE tle_evaluate_link_asm
    %define MATCH tle_interpretation_matches_asm
%endif

section .text

; Evaluate(claim, evidence) -> Supports=0, Contradicts=1, Insufficient=2.
; cdecl caller pushes evidence first, then claim. EAX holds the return value.
; ESI = claim, EDI = evidence, EBX = denial flag, EDX = scratch value.
EVALUATE:
    push ebp                            ; Save the caller's frame pointer
    mov ebp, esp                        ; Anchor this function's stack frame
    push ebx                            ; Preserve callee-saved registers
    push esi
    push edi

    mov esi, [ebp+8]                    ; First argument: claim pointer
    mov edi, [ebp+12]                   ; Second argument: evidence pointer

    ; Reject missing pointers before reading either record.
    test esi, esi                       ; Check the claim pointer
    jz .insufficient                    ; NULL claim cannot be evaluated
    test edi, edi                       ; Check the evidence pointer
    jz .insufficient                    ; NULL evidence cannot be evaluated

    ; Accept only a valid denial flag and matching record kinds.
    mov ebx, [esi+CLAIM_NEGATED]         ; 0 = positive claim, 1 = denial
    cmp ebx, 1
    ja .insufficient                    ; Unsigned check also rejects negatives

    mov eax, [esi+REC_KIND]             ; Keep the kind for later rule selection
    cmp eax, TLE_PRESENCE
    jl .insufficient                    ; Kind is below the supported range
    cmp eax, TLE_IDENTITY
    jg .insufficient                    ; Kind is above the supported range
    cmp eax, [edi+REC_KIND]
    jne .insufficient                   ; Different kinds cannot be compared

    ; Both records must concern the same valid person or subject.
    mov edx, [esi+REC_PERSON]
    test edx, edx
    jle .insufficient                   ; Subject IDs must be positive
    cmp edx, [edi+REC_PERSON]
    jne .insufficient                   ; Evidence concerns another subject

    cmp eax, TLE_IDENTITY
    je .identity                        ; Identity uses values, not place/time

    ; Presence and Entry also require the same valid location.
    mov edx, [esi+REC_LOCATION]
    test edx, edx
    jle .insufficient                   ; Location IDs must be positive
    cmp edx, [edi+REC_LOCATION]
    jne .insufficient                   ; Evidence concerns another location

    ; Validate the claim interval: 0 <= start <= end < 1440.
    mov edx, [esi+REC_START]
    test edx, edx
    jl .insufficient                    ; Negative start time
    cmp [esi+REC_END], edx
    jl .insufficient                    ; End is earlier than start
    cmp dword [esi+REC_END], 1440
    jge .insufficient                   ; End falls outside the case day

    ; Validate the evidence interval using the same bounds.
    mov edx, [edi+REC_START]
    test edx, edx
    jl .insufficient                    ; Negative evidence start
    cmp [edi+REC_END], edx
    jl .insufficient                    ; Reversed evidence interval
    cmp dword [edi+REC_END], 1440
    jge .insufficient                   ; Evidence extends beyond the day

    ; Require overlap. An outside observation does not prove absence.
    cmp edx, [esi+REC_END]
    jg .insufficient                    ; Evidence starts after the claim ends
    mov edx, [edi+REC_END]
    cmp edx, [esi+REC_START]
    jl .insufficient                    ; Evidence ends before the claim starts

    cmp eax, TLE_ENTRY
    je .entry                           ; Entry must be a point event

    ; Presence: any overlap disproves a denial of presence.
    test ebx, ebx
    jnz .agrees                         ; Presence is established; apply denial later

    ; A positive alibi needs evidence covering the entire claimed interval.
    mov edx, [edi+REC_START]
    cmp edx, [esi+REC_START]
    jg .insufficient                    ; Evidence misses the claim's beginning
    mov edx, [edi+REC_END]
    cmp edx, [esi+REC_END]
    jl .insufficient                    ; Evidence misses the claim's ending
    jmp .agrees                         ; Full-window presence is established

.entry:
    ; Overlap was checked above. An entry must have start == end.
    mov edx, [edi+REC_START]
    cmp edx, [edi+REC_END]
    jne .insufficient                   ; An interval is not a point-entry record

.agrees:
    mov eax, 1                          ; Internal TRUE, not yet Supports=0
    jmp .classify

.identity:
    ; Compare positive expected/observed values for the same subject.
    mov eax, [esi+REC_IDENTITY]          ; Expected identity/value
    test eax, eax
    jle .insufficient                   ; Missing or invalid expected value
    mov edx, [edi+REC_IDENTITY]          ; Observed identity/value
    test edx, edx
    jle .insufficient                   ; Missing or invalid observed value
    cmp eax, edx
    sete al                             ; AL = 1 if equal, otherwise 0
    movzx eax, al                       ; Clear the remaining bits of EAX

.classify:
    xor eax, ebx                        ; Reverse the fact when the claim is a denial
    xor eax, 1                          ; TRUE -> Supports=0; FALSE -> Contradicts=1
    jmp .done

.insufficient:
    mov eax, TLE_INSUFFICIENT            ; Invalid, unrelated, or incomplete evidence

.done:
    pop edi                             ; Restore registers in reverse save order
    pop esi
    pop ebx
    pop ebp                             ; Restore the caller's stack frame
    ret                                 ; Return EAX; caller removes the arguments

; Match(computed, chosen) -> 1 if the valid classification matches, else 0.
; This leaf function has no EBP frame, so arguments use ESP directly.
MATCH:
    mov eax, [esp+4]                    ; First argument: computed classification
    cmp eax, TLE_INSUFFICIENT
    ja .no                              ; Reject values outside 0..2, including Pending
    cmp eax, [esp+8]                    ; Compare with the player's chosen result
    sete al                             ; AL = 1 if equal, otherwise 0
    movzx eax, al                       ; Return a clean 32-bit Boolean
    ret

.no:
    xor eax, eax                        ; Invalid classification returns false
    ret

; ELF-only metadata: the object does not require an executable stack.
%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
