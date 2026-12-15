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
global nb_save_text
global nb_clear

%define FETCH	nb_fetch
%define LOAD	nb_load_text
%define SAVE	nb_save_text
%define CLEAR	nb_clear

; External CRT functions
extern realloc
extern free
extern memcpy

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


SAVE:
; int nb_save_text(int case_id, const wchar_t* src_text, size_t len)
; 	ECX = case_id
; 	RDX = src_text
; 	R8  = len (character count, excluding null terminator)
; 	Returns: EAX = 1 on success, 0 on failure

	push	rbx			; save 4 non-volatile registers (3 args, 1 reserve) (32 bytes)
	push	rsi			; and return address (8 bytes)
	push	rdi			; total = 40 bytes misaligned
	push	r12

	sub		rsp, 40		; align shadow space (40 bytes)

	mov		rsi, rdx	; RSI = src_text
	mov		rdi, r8		; RDI = len

	call	FETCH		; RAX = nb_fetch(case_id)
	test	rax, rax	; if (!entry) return 0;
	jz		.fail
	mov		rbx, rax	; RBX = entry (NotebookEntry*)

    ; needed = len + 1
	lea		r12, [rdi + 1]	; R12 (non-volatile!) = needed

	cmp		r12, [rbx + NotebookEntry.capacity]
	jbe		.copy

	; realloc(entry->text, needed * 2)
	mov		rcx, [rbx + NotebookEntry.text]
	lea		rdx, [r12 * 2]
	call	realloc
	test	rax, rax
	jz		.fail

	mov		[rbx + NotebookEntry.text], rax
	mov		[rbx + NotebookEntry.capacity], r12

.copy:
	mov		rcx, [rbx + NotebookEntry.text] ; dest = entry->text
	test	rcx, rcx
	jz		.success		; Guard against NULL buffer if len == 0

	test    rdi, rdi
	jz      .zero_len

    ; memcpy(entry->text, src_text, (len + 1) * 2) -> includes null terminator!
	mov     rdx, rsi		; src = src_text
	lea     r8, [r12 * 2]	; bytes = (len + 1) * sizeof(wchar_t)
	call    memcpy
	jmp     .success

.zero_len:
	mov		word [rcx], 0	; entry->text[0] = L'\0'

.success:	; return 1
	mov		eax, 1                      
	jmp		.cleanup

.fail:		; return 0
	xor		eax, eax                    

.cleanup:
	add		rsp, 40
	pop		r12
	pop		rdi
	pop		rsi
	pop		rbx
	ret

CLEAR:
; void nb_clear(int case_id)
; ECX = case_id (int)
	call	FETCH		; RAX = validated entry (or NULL)
	test	rax, rax	; Single check: is entry valid?
	jz		.done

	mov		rcx, [rax + NotebookEntry.text] ; 1st arg for free(): entry->text
	test	rcx, rcx	; Is entry->text != NULL?
	jz		.done

	push	rbx			; Only push/allocate stack if we actually call free()
	sub		rsp, 32
	mov		rbx, rax	; Save entry pointer across free()

    call	free		; free(entry->text)

	xor		eax, eax	; RAX = 0
	mov		[rbx + NotebookEntry.text], rax     ; entry->text = NULL
	mov		[rbx + NotebookEntry.capacity], rax ; entry->capacity = 0

	add		rsp, 32
	pop		rbx

.done:
	ret