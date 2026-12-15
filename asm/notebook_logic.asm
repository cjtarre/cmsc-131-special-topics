; notebook_logic.asm — Notebook data/logic layer (x86 32-bit NASM, Windows cdecl ABI)
; Assemble with: nasm -f win32 notebook_logic.asm -o notebook_logic.obj

; NotebookEntry struct: 12 bytes in 32-bit
struc NotebookEntry
	.case_id:	resd 1		; +0	: case ID (1-3)
	.text:		resd 1		; +4	: wchar_t* (4-byte pointer, NULL = empty)
	.capacity:	resd 1		; +8	: size_t (4-byte count, incl. null)
endstruc

; read-only constants
%define TLE_MAX_CASES 3

; static storage for the 3 notebooks
section .bss
align 16
_s_notes: resb NotebookEntry_size * TLE_MAX_CASES

; exports
global _nb_fetch
global _nb_load_text
global _nb_save_text
global _nb_clear
global _s_notes		; test-only exports (for test fixture access to internal state)

%define FETCH	_nb_fetch
%define LOAD	_nb_load_text
%define SAVE	_nb_save_text
%define CLEAR	_nb_clear

; External CRT functions
extern _realloc
extern _free
extern _memcpy

; Test hook for allocation failure simulation (test can override this pointer)
section .data
global _realloc_hook
_realloc_hook: dd _realloc

section .text

FETCH:
; NotebookEntry _nb_fetch(int case_id)
; 	[esp + 4] = case_id
; 	Returns: RAX = NotebookEntry*, 0 (null) on fail
	mov		ecx, [esp + 4]	; Load 1st arg from stack
	cmp		ecx, 1
	jl		.invalid
	cmp		ecx, TLE_MAX_CASES
	jg		.invalid

	dec		ecx				; case_id - 1 
	imul	eax, ecx, NotebookEntry_size ; EAX = (case_id - 1) * 12
	add		eax, _s_notes	; EAX = &s_notes[case_id - 1]
	ret

.invalid:
	xor     eax, eax
	ret


LOAD:
; const wchar_t* _nb_load_text(int case_id)
; 	[esp + 4] = case_id
;	Returns: RAX = entry->text (or NULL if empty/invalid)
	push	dword [esp + 4]	; Push case_id for FETCH
	call	FETCH			; RAX = _nb_fetch(case_id)
	add		esp, 4

	test	eax, eax		; Is entry == NULL?
	jz		.done			; If NULL, keep L"" in RDX
	mov     eax, [eax + NotebookEntry.text] ;  Return entry->text (or NULL)
.done:
	ret


SAVE:
; int _nb_save_text(int case_id, const wchar_t* src_text, size_t len)
; 	[esp + 4]  = case_id
; 	[esp + 8]  = src_text
; 	[esp + 12] = len
; 	Returns: EAX = 1 on success, 0 on failure

	push	ebx			; save 3 non-volatile registers
	push	esi			; args are now at [esp + 16], [esp + 20], [esp + 24]
	push	edi	

	mov		esi, [esp + 20] 	; ESI = src_text
	mov		edi, [esp + 24]		; EDI = len

	push	dword [esp + 16]	; Push case_id for FETCH
	call	FETCH				; EAX = _nb_fetch(case_id)
	add		esp, 4
	test	eax, eax			; if (!entry) return 0;
	jz		.fail
	mov		ebx, eax			; EVX = entry (NotebookEntry*)

    ; Reject lengths whose UTF-16 byte count would overflow.
    cmp edi, 0x7ffffffe
    ja .fail

    ; needed = len + 1
	lea		eax, [edi + 1]		; EAX = needed
	cmp		eax, [ebx + NotebookEntry.capacity]
	jbe		.copy

	; realloc(entry->text, needed * 2) - via hook for test injection
	push	eax					; Save 'needed' on stack across realloc
	shl		eax, 1				; EAX = needed * 2 (bytes)
	push	eax					; 2nd arg: byte size
	push	dword [ebx + NotebookEntry.text] ; 1st arg: entry->text
	call	[_realloc_hook]		; Call through test-overridable hook
	add		esp, 8
	pop		ecx

	test	eax, eax
	jz		.fail

	mov		[ebx + NotebookEntry.text], eax
	mov		[ebx + NotebookEntry.capacity], ecx

.copy:
	mov		ecx, [ebx + NotebookEntry.text] ; dest = entry->text
	test	ecx, ecx
	jz		.success		; Guard against NULL buffer if len == 0

	test    edi, edi
	jz      .zero_len

	; memcpy(entry->text, src_text, (len + 1) * 2)
	lea		eax, [edi * 2 + 2]		; bytes = (len + 1) * 2
	push	eax						; 3rd arg: byte count
	push	esi						; 2nd arg: src_text
	push	ecx						; 1st arg: entry->text
	call	_memcpy
	add		esp, 12					; Clean up 3 args (12 bytes)
	jmp		.success

.zero_len:
	mov		word [ecx], 0	; entry->text[0] = L'\0'

.success:	; return 1
	mov		eax, 1                      
	jmp		.cleanup

.fail:		; return 0
	xor		eax, eax                    

.cleanup:
	pop		edi
	pop		esi
	pop		ebx
	ret

CLEAR:
; void _nb_clear(int case_id)
; 	[esp + 4] = case_id
	push	dword [esp + 4]	; Push case_id for FETCH
	call	FETCH			; RAX = validated entry (or NULL)
	add		esp, 4
	test	eax, eax		; Single check: is entry valid?
	jz		.done

	mov		ecx, [eax + NotebookEntry.text] ; 1st arg for free(): entry->text
	test	ecx, ecx	; Is entry->text != NULL?
	jz		.done

	push	ebx			; Only push/allocate stack if we actually call _free()
	mov		ebx, eax	; Save entry pointer across free()

	push	ecx
    call	_free		; free(entry->text)
	add		esp, 4

	xor		eax, eax	; RAX = 0
	mov		[ebx + NotebookEntry.text], eax     ; entry->text = NULL
	mov		[ebx + NotebookEntry.capacity], eax ; entry->capacity = 0

	pop		ebx
.done:
	ret