; Investigation timer state transitions.
; C owns the state storage and Win32 clock access; NASM owns all arithmetic.
BITS 32

%ifidn __OUTPUT_FORMAT__, win32
    global _tle_timer_elapsed_asm
    global _tle_timer_pause_asm
    global _tle_timer_start_asm
    global _tle_timer_finish_asm
    %define ELAPSED _tle_timer_elapsed_asm
    %define PAUSE _tle_timer_pause_asm
    %define START _tle_timer_start_asm
    %define FINISH _tle_timer_finish_asm
%else
    global tle_timer_elapsed_asm
    global tle_timer_pause_asm
    global tle_timer_start_asm
    global tle_timer_finish_asm
    %define ELAPSED tle_timer_elapsed_asm
    %define PAUSE tle_timer_pause_asm
    %define START tle_timer_start_asm
    %define FINISH tle_timer_finish_asm
%endif

%define TIMER_SESSION_LO      0
%define TIMER_SESSION_HI      4
%define TIMER_STARTED_LO      8
%define TIMER_STARTED_HI      12
%define TIMER_PAUSED_AT_LO    16
%define TIMER_PAUSED_AT_HI    20
%define TIMER_TOTAL_PAUSED_LO 24
%define TIMER_TOTAL_PAUSED_HI 28
%define TIMER_STOPPED_LO      32
%define TIMER_STOPPED_HI      36
%define TIMER_FINISHED        40
%define TIMER_INITIALIZED     44
%define TIMER_PAUSED          48

section .text

; elapsed(state, now) -> active elapsed milliseconds in EDX:EAX.
ELAPSED:
    push ebp
    mov ebp, esp
    push esi

    mov esi, [ebp+8]
    mov eax, [esi+TIMER_STARTED_LO]
    or eax, [esi+TIMER_STARTED_HI]
    jz .zero

    cmp dword [esi+TIMER_FINISHED], 0
    jne .finished
    cmp dword [esi+TIMER_PAUSED], 0
    jne .paused
    mov eax, [ebp+12]
    mov edx, [ebp+16]
    jmp .subtract_start

.finished:
    mov eax, [esi+TIMER_STOPPED_LO]
    mov edx, [esi+TIMER_STOPPED_HI]
    jmp .subtract_start

.paused:
    mov eax, [esi+TIMER_PAUSED_AT_LO]
    mov edx, [esi+TIMER_PAUSED_AT_HI]

.subtract_start:
    sub eax, [esi+TIMER_STARTED_LO]
    sbb edx, [esi+TIMER_STARTED_HI]
    jc .zero

    sub eax, [esi+TIMER_TOTAL_PAUSED_LO]
    sbb edx, [esi+TIMER_TOTAL_PAUSED_HI]
    jc .zero
    jmp .done

.zero:
    xor eax, eax
    xor edx, edx

.done:
    pop esi
    pop ebp
    ret

; pause(state, now): pause or resume, saturating accumulated pause time.
PAUSE:
    push ebp
    mov ebp, esp
    push ebx
    push esi

    mov esi, [ebp+8]
    mov eax, [esi+TIMER_STARTED_LO]
    or eax, [esi+TIMER_STARTED_HI]
    jz .done
    cmp dword [esi+TIMER_FINISHED], 0
    jne .done

    cmp dword [esi+TIMER_PAUSED], 0
    je .pause

    mov eax, [ebp+12]
    mov edx, [ebp+16]
    sub eax, [esi+TIMER_PAUSED_AT_LO]
    sbb edx, [esi+TIMER_PAUSED_AT_HI]
    jc .zero_duration

    mov ecx, [esi+TIMER_TOTAL_PAUSED_LO]
    mov ebx, [esi+TIMER_TOTAL_PAUSED_HI]
    not ecx
    not ebx
    cmp edx, ebx
    ja .saturate
    jb .add_duration
    cmp eax, ecx
    ja .saturate

.add_duration:
    add [esi+TIMER_TOTAL_PAUSED_LO], eax
    adc [esi+TIMER_TOTAL_PAUSED_HI], edx
    jmp .resume

.saturate:
    mov dword [esi+TIMER_TOTAL_PAUSED_LO], -1
    mov dword [esi+TIMER_TOTAL_PAUSED_HI], -1
    jmp .resume

.zero_duration:
    xor eax, eax
    xor edx, edx
    jmp .add_duration

.pause:
    mov eax, [ebp+12]
    mov edx, [ebp+16]
    mov [esi+TIMER_PAUSED_AT_LO], eax
    mov [esi+TIMER_PAUSED_AT_HI], edx
    mov dword [esi+TIMER_PAUSED], 1
    jmp .done

.resume:
    mov dword [esi+TIMER_PAUSED_AT_LO], 0
    mov dword [esi+TIMER_PAUSED_AT_HI], 0
    mov dword [esi+TIMER_PAUSED], 0

.done:
    pop esi
    pop ebx
    pop ebp
    ret

; start(state, session_id, started_ms): reset when the session changes.
START:
    push ebp
    mov ebp, esp
    push esi

    mov esi, [ebp+8]
    cmp dword [esi+TIMER_INITIALIZED], 0
    je .reset
    mov eax, [ebp+12]
    cmp eax, [esi+TIMER_SESSION_LO]
    jne .reset
    mov eax, [ebp+16]
    cmp eax, [esi+TIMER_SESSION_HI]
    jne .reset
    mov eax, [ebp+20]
    cmp eax, [esi+TIMER_STARTED_LO]
    jne .reset
    mov eax, [ebp+24]
    cmp eax, [esi+TIMER_STARTED_HI]
    jne .reset
    jmp .done

.reset:
    mov eax, [ebp+12]
    mov edx, [ebp+16]
    mov [esi+TIMER_SESSION_LO], eax
    mov [esi+TIMER_SESSION_HI], edx
    mov eax, [ebp+20]
    mov edx, [ebp+24]
    mov [esi+TIMER_STARTED_LO], eax
    mov [esi+TIMER_STARTED_HI], edx
    mov dword [esi+TIMER_PAUSED_AT_LO], 0
    mov dword [esi+TIMER_PAUSED_AT_HI], 0
    mov dword [esi+TIMER_TOTAL_PAUSED_LO], 0
    mov dword [esi+TIMER_TOTAL_PAUSED_HI], 0
    mov dword [esi+TIMER_STOPPED_LO], 0
    mov dword [esi+TIMER_STOPPED_HI], 0
    mov dword [esi+TIMER_FINISHED], 0
    mov dword [esi+TIMER_PAUSED], 0
    mov dword [esi+TIMER_INITIALIZED], 1

.done:
    pop esi
    pop ebp
    ret

; finish(state, now): capture completion time once.
FINISH:
    push ebp
    mov ebp, esp
    push esi

    mov esi, [ebp+8]
    mov eax, [esi+TIMER_STARTED_LO]
    or eax, [esi+TIMER_STARTED_HI]
    jz .done
    cmp dword [esi+TIMER_FINISHED], 0
    jne .done

    cmp dword [esi+TIMER_PAUSED], 0
    jne .paused
    mov eax, [ebp+12]
    mov edx, [ebp+16]
    jmp .store

.paused:
    mov eax, [esi+TIMER_PAUSED_AT_LO]
    mov edx, [esi+TIMER_PAUSED_AT_HI]

.store:
    mov [esi+TIMER_STOPPED_LO], eax
    mov [esi+TIMER_STOPPED_HI], edx
    mov dword [esi+TIMER_FINISHED], 1
    mov dword [esi+TIMER_PAUSED], 0

.done:
    pop esi
    pop ebp
    ret

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
