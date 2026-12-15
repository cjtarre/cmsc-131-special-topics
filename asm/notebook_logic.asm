; notebook_logic.asm — Notebook data/logic layer (x64 NASM, Microsoft ABI)
; Provides: nb_fetch, nb_load_text, nb_save_text, nb_clear
; Called from notebook.c (UI layer, MSVC)

; NotebookEntry struct: 24 bytes
struc NotebookEntry
	.case_id:	resd 1		; +0	: case ID (1-3)
	.pad:		resd 1		; +4	: alignment
	.text:		resq 1		; +8	: wchar_t* (heap, NULL = empty)
	.capacity:	resq 1		; +16	: size_t (allocated wchar_t count, incl. null)
endstruc

; read-only constants
%define TLE_MAX_CASES 3

; static storage for the 3 notebooks
section .bss
align 16
s_notes: resb NotebookEntry_size * TLE_MAX_CASES

; exports
global nb_fetch
global nb_load_text
%define FETCH	nb_fetch
%define LOAD	nb_load_text
section .text

FETCH:
; NotebookEntry nb_fetch(int case_id)
; 	ECX = case_id (only valid for [1, 3])		; first arg in x64 convention
; 	Returns: RAX = NotebookEntry*, 0 (null) on fail
	cmp		ecx, 1
	jl		.invalid
	cmp		ecx, TLE_MAX_CASES
	jg		.invalid

	dec		ecx			; case_id - 1 (zero-extends to RCX)
	imul	rax, rcx, NotebookEntry_size ; RAX = (case_id - 1) * 24
	lea		rdx, [rel s_notes]
	add		rax, rdx	; RAX = &s_notes[case_id - 1]
	ret

.invalid:
	xor     rax, rax
	ret


LOAD:
; const wchar_t* nb_load_text(int case_id)
; 	ECX = case_id (int)
;	Returns: RAX = entry->text (or NULL if empty/invalid)
	call	FETCH		; RAX = nb_fetch(case_id)
	test	rax, rax	; Is entry == NULL?
	jz		.done		; If NULL, keep L"" in RDX
	mov     rax, [rax + NotebookEntry.text] ;  Return entry->text (or NULL)
.done:
	ret


