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

