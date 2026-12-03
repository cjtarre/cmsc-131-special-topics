; int32_t __cdecl tle_evaluate_link_asm(const TleClaim*, const TleEvidence*);
; Full rule contract is documented in docs/INTERFACES.md.
BITS 32
%include "records.inc"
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
EVALUATE:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov esi, [ebp+8]
    mov edi, [ebp+12]
    test esi, esi
    jz .insufficient
    test edi, edi
    jz .insufficient
    mov ebx, [esi+CLAIM_NEGATED]
    cmp ebx, 1
    ja .insufficient
    mov eax, [esi+REC_KIND]
    cmp eax, TLE_PRESENCE
    jl .insufficient
    cmp eax, TLE_IDENTITY
    jg .insufficient
    cmp eax, [edi+REC_KIND]
    jne .insufficient
    mov edx, [esi+REC_PERSON]
    test edx, edx
    jle .insufficient
    cmp edx, [edi+REC_PERSON]
    jne .insufficient
    cmp eax, TLE_IDENTITY
    je .identity
    mov edx, [esi+REC_LOCATION]
    test edx, edx
    jle .insufficient
    cmp edx, [edi+REC_LOCATION]
    jne .insufficient
    mov edx, [esi+REC_START]
    test edx, edx
    jl .insufficient
    cmp [esi+REC_END], edx
    jl .insufficient
    cmp dword [esi+REC_END], 1440
    jge .insufficient
    mov edx, [edi+REC_START]
    test edx, edx
    jl .insufficient
    cmp [edi+REC_END], edx
    jl .insufficient
    cmp dword [edi+REC_END], 1440
    jge .insufficient
    cmp edx, [esi+REC_END]
    jg .insufficient
    mov edx, [edi+REC_END]
    cmp edx, [esi+REC_START]
    jl .insufficient
    cmp eax, TLE_ENTRY
    je .entry
    test ebx, ebx
    jnz .agrees
    mov edx, [edi+REC_START]
    cmp edx, [esi+REC_START]
    jg .insufficient
    mov edx, [edi+REC_END]
    cmp edx, [esi+REC_END]
    jl .insufficient
    jmp .agrees
.entry:
    mov edx, [edi+REC_START]
    cmp edx, [edi+REC_END]
    jne .insufficient
.agrees:
    mov eax, 1
    jmp .classify
.identity:
    mov eax, [esi+REC_IDENTITY]
    test eax, eax
    jle .insufficient
    mov edx, [edi+REC_IDENTITY]
    test edx, edx
    jle .insufficient
    cmp eax, edx
    sete al
    movzx eax, al
.classify:
    xor eax, ebx                  ; apply the claim's negation
    xor eax, 1                    ; true -> Supports (0), false -> Contradicts (1)
    jmp .done
.insufficient:
    mov eax, TLE_INSUFFICIENT
.done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

MATCH:
    mov eax, [esp+4]
    cmp eax, TLE_INSUFFICIENT
    ja .no
    cmp eax, [esp+8]
    sete al
    movzx eax, al
    ret
.no:
    xor eax, eax
    ret
%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
