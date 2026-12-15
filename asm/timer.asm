; Investigation timer state transitions.
; C owns state storage and clock access; NASM owns calculations and state transitions.
; Win32 cdecl: the caller removes arguments; EBX, ESI, EDI and EBP are preserved.
; State pointers must be valid. uint64_t results return in EDX:EAX (high:low).
; SUB/SBB propagate a borrow across both words; ADD/ADC propagate a carry.
BITS 32                                      ; Generate instructions for the 32-bit game.

; Export Win32-decorated names while retaining ELF names for host assembly checks.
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

; Fixed field offsets match the offsetof checks in src/features/timer.c.
; Each uint64_t occupies two 32-bit words; flags are signed 32-bit integers.
%define TIMER_SESSION_LO      0              ; session_id low 32 bits
%define TIMER_SESSION_HI      4              ; session_id high 32 bits
%define TIMER_STARTED_LO      8              ; started_ms low 32 bits
%define TIMER_STARTED_HI      12             ; started_ms high 32 bits
%define TIMER_PAUSED_AT_LO    16             ; paused_at_ms low 32 bits
%define TIMER_PAUSED_AT_HI    20             ; paused_at_ms high 32 bits
%define TIMER_TOTAL_PAUSED_LO 24             ; total_paused_ms low 32 bits
%define TIMER_TOTAL_PAUSED_HI 28             ; total_paused_ms high 32 bits
%define TIMER_STOPPED_LO      32             ; stopped_ms low 32 bits
%define TIMER_STOPPED_HI      36             ; stopped_ms high 32 bits
%define TIMER_FINISHED        40             ; completion captured flag
%define TIMER_INITIALIZED     44             ; session initialized flag
%define TIMER_PAUSED          48             ; active pause flag

section .text                                ; Executable timer routines.

; elapsed(state, now) -> active elapsed milliseconds in EDX:EAX.
; Frame arguments: [ebp+8] state, [ebp+12] now low, [ebp+16] now high.
; Reads state without changing it; zero start means the investigation has not begun.
ELAPSED:
    push ebp                                 ; Preserve the caller's frame pointer.
    mov ebp, esp                             ; Anchor arguments at ebp+8 and above.
    push esi                                 ; Preserve the callee-saved state pointer.

    mov esi, [ebp+8]                         ; Load the timer state pointer.
    mov eax, [esi+TIMER_STARTED_LO]          ; Check whether started_ms is zero.
    or eax, [esi+TIMER_STARTED_HI]           ; A zero 64-bit timestamp means briefing time.
    jz .zero                                 ; Return zero before investigation starts.

    cmp dword [esi+TIMER_FINISHED], 0        ; Check for a frozen completion time.
    jne .finished                            ; Use stopped_ms when the case is complete.
    cmp dword [esi+TIMER_PAUSED], 0          ; Check whether timing is paused.
    jne .paused                              ; Freeze elapsed time at paused_at_ms.
    mov eax, [ebp+12]                        ; Load the caller-provided now low word.
    mov edx, [ebp+16]                        ; Load the caller-provided now high word.
    jmp .subtract_start                      ; Calculate active elapsed time.

.finished:
    mov eax, [esi+TIMER_STOPPED_LO]          ; Use the captured finish low word.
    mov edx, [esi+TIMER_STOPPED_HI]          ; Use the captured finish high word.
    jmp .subtract_start                      ; Subtract start and accumulated pauses.

.paused:
    mov eax, [esi+TIMER_PAUSED_AT_LO]        ; Use the pause timestamp low word.
    mov edx, [esi+TIMER_PAUSED_AT_HI]        ; Use the pause timestamp high word.

.subtract_start:
    sub eax, [esi+TIMER_STARTED_LO]          ; Subtract start low word.
    sbb edx, [esi+TIMER_STARTED_HI]          ; Borrow into the start high word.
    jc .zero                                 ; A clock before start is invalid.

    sub eax, [esi+TIMER_TOTAL_PAUSED_LO]     ; Remove completed pauses low word.
    sbb edx, [esi+TIMER_TOTAL_PAUSED_HI]     ; Borrow through the high word.
    jc .zero                                 ; Saturate impossible negative results to zero.
    jmp .done                                ; Return the calculated 64-bit value.

.zero:
    xor eax, eax                             ; Clear elapsed low word.
    xor edx, edx                             ; Clear elapsed high word.

.done:
    pop esi                                  ; Restore the saved register.
    pop ebp                                  ; Restore the caller's frame pointer.
    ret                                      ; Return EDX:EAX to C.

; pause(state, now): pause or resume, saturating accumulated pause time.
; Frame arguments: [ebp+8] state, [ebp+12] now low, [ebp+16] now high.
; No return value. A finished case or zero start prevents changes.
PAUSE:
    push ebp                                 ; Preserve the caller's frame pointer.
    mov ebp, esp                             ; Anchor arguments at ebp+8 and above.
    push ebx                                 ; Preserve the callee-saved overflow limit.
    push esi                                 ; Preserve the callee-saved state pointer.

    mov esi, [ebp+8]                         ; Load the timer state pointer.
    mov eax, [esi+TIMER_STARTED_LO]          ; Check started_ms low word.
    or eax, [esi+TIMER_STARTED_HI]           ; Check started_ms high word.
    jz .done                                 ; Briefing has no pause state.
    cmp dword [esi+TIMER_FINISHED], 0        ; Ignore pause changes after completion.
    jne .done                                ; Preserve the frozen completion time.

    cmp dword [esi+TIMER_PAUSED], 0          ; Determine whether this is pause or resume.
    je .pause                                ; Start a new pause interval.

    mov eax, [ebp+12]                        ; Load resume now low word.
    mov edx, [ebp+16]                        ; Load resume now high word.
    sub eax, [esi+TIMER_PAUSED_AT_LO]        ; Subtract pause start low word.
    sbb edx, [esi+TIMER_PAUSED_AT_HI]        ; Borrow through the high word.
    jc .zero_duration                        ; Never add a negative interval.

    mov ecx, [esi+TIMER_TOTAL_PAUSED_LO]     ; Load accumulated pauses low word.
    mov ebx, [esi+TIMER_TOTAL_PAUSED_HI]     ; Load accumulated pauses high word.
    not ecx                                  ; Compute UINT64_MAX - total low word.
    not ebx                                  ; Compute UINT64_MAX - total high word.
    cmp edx, ebx                             ; Compare duration high word to room.
    ja .saturate                             ; Overflow if duration is larger.
    jb .add_duration                         ; Room exists when duration is smaller.
    cmp eax, ecx                             ; Compare duration low word to room.
    ja .saturate                             ; Saturate when the addition would overflow.

.add_duration:
    add [esi+TIMER_TOTAL_PAUSED_LO], eax     ; Add duration low word.
    adc [esi+TIMER_TOTAL_PAUSED_HI], edx     ; Carry into duration high word.
    jmp .resume                              ; Clear pause metadata and resume.

.saturate:
    mov dword [esi+TIMER_TOTAL_PAUSED_LO], -1 ; Saturate low word.
    mov dword [esi+TIMER_TOTAL_PAUSED_HI], -1 ; Saturate high word.
    jmp .resume                              ; Clear pause metadata and resume.

.zero_duration:
    xor eax, eax                             ; Treat a backward clock as zero duration.
    xor edx, edx                             ; Clear the high duration word.
    jmp .add_duration                        ; Continue through the normal resume path.

.pause:
    mov eax, [ebp+12]                        ; Load pause now low word.
    mov edx, [ebp+16]                        ; Load pause now high word.
    mov [esi+TIMER_PAUSED_AT_LO], eax        ; Save pause start low word.
    mov [esi+TIMER_PAUSED_AT_HI], edx        ; Save pause start high word.
    mov dword [esi+TIMER_PAUSED], 1          ; Mark elapsed time as paused.
    jmp .done                                ; Leave accumulated pauses unchanged.

.resume:
    mov dword [esi+TIMER_PAUSED_AT_LO], 0    ; Clear pause start low word.
    mov dword [esi+TIMER_PAUSED_AT_HI], 0    ; Clear pause start high word.
    mov dword [esi+TIMER_PAUSED], 0          ; Mark elapsed time as active.

.done:
    pop esi                                  ; Restore the saved state pointer.
    pop ebx                                  ; Restore the saved overflow limit.
    pop ebp                                  ; Restore the caller's frame pointer.
    ret                                      ; Return to C.

; start(state, session_id, started_ms): reset when the session changes.
; Frame arguments: +8 state, +12/+16 session_id, +20/+24 started_ms.
; No return value. Repeated calls preserve an unchanged session, including its pauses.
START:
    push ebp                                 ; Preserve the caller's frame pointer.
    mov ebp, esp                             ; Anchor arguments at ebp+8 and above.
    push esi                                 ; Preserve the callee-saved state pointer.

    mov esi, [ebp+8]                         ; Load the timer state pointer.
    cmp dword [esi+TIMER_INITIALIZED], 0     ; Check for first use.
    je .reset                                ; Initialize an untouched timer.
    mov eax, [ebp+12]                        ; Load incoming session low word.
    cmp eax, [esi+TIMER_SESSION_LO]          ; Compare session low word.
    jne .reset                               ; A changed session requires a reset.
    mov eax, [ebp+16]                        ; Load incoming session high word.
    cmp eax, [esi+TIMER_SESSION_HI]          ; Compare session high word.
    jne .reset                               ; A changed session requires a reset.
    mov eax, [ebp+20]                        ; Load incoming start low word.
    cmp eax, [esi+TIMER_STARTED_LO]          ; Compare start low word.
    jne .reset                               ; A changed start requires a reset.
    mov eax, [ebp+24]                        ; Load incoming start high word.
    cmp eax, [esi+TIMER_STARTED_HI]          ; Compare start high word.
    jne .reset                               ; A changed start requires a reset.
    jmp .done                                ; Keep the existing session state.

.reset:
    mov eax, [ebp+12]                        ; Load session low word.
    mov edx, [ebp+16]                        ; Load session high word.
    mov [esi+TIMER_SESSION_LO], eax          ; Store session low word.
    mov [esi+TIMER_SESSION_HI], edx          ; Store session high word.
    mov eax, [ebp+20]                        ; Load start low word.
    mov edx, [ebp+24]                        ; Load start high word.
    mov [esi+TIMER_STARTED_LO], eax          ; Store start low word.
    mov [esi+TIMER_STARTED_HI], edx          ; Store start high word.
    mov dword [esi+TIMER_PAUSED_AT_LO], 0    ; Clear pause start low word.
    mov dword [esi+TIMER_PAUSED_AT_HI], 0    ; Clear pause start high word.
    mov dword [esi+TIMER_TOTAL_PAUSED_LO], 0 ; Clear pause total low word.
    mov dword [esi+TIMER_TOTAL_PAUSED_HI], 0 ; Clear pause total high word.
    mov dword [esi+TIMER_STOPPED_LO], 0      ; Clear completion low word.
    mov dword [esi+TIMER_STOPPED_HI], 0      ; Clear completion high word.
    mov dword [esi+TIMER_FINISHED], 0        ; Clear the completion flag.
    mov dword [esi+TIMER_PAUSED], 0          ; Start in the running state.
    mov dword [esi+TIMER_INITIALIZED], 1     ; Mark the session initialized.

.done:
    pop esi                                  ; Restore the saved state pointer.
    pop ebp                                  ; Restore the caller's frame pointer.
    ret                                      ; Return to C.

; finish(state, now): capture completion time once.
; Frame arguments: [ebp+8] state, [ebp+12] now low, [ebp+16] now high.
; No return value. Repeated calls cannot replace the first completion timestamp.
FINISH:
    push ebp                                 ; Preserve the caller's frame pointer.
    mov ebp, esp                             ; Anchor arguments at ebp+8 and above.
    push esi                                 ; Preserve the callee-saved state pointer.

    mov esi, [ebp+8]                         ; Load the timer state pointer.
    mov eax, [esi+TIMER_STARTED_LO]          ; Check started_ms low word.
    or eax, [esi+TIMER_STARTED_HI]           ; Check started_ms high word.
    jz .done                                 ; Cannot finish before timing starts.
    cmp dword [esi+TIMER_FINISHED], 0        ; Check whether completion was captured.
    jne .done                                ; Keep the original completion timestamp.

    cmp dword [esi+TIMER_PAUSED], 0          ; Check whether the timer is paused.
    jne .paused                              ; Exclude the active pause interval.
    mov eax, [ebp+12]                        ; Load finish now low word.
    mov edx, [ebp+16]                        ; Load finish now high word.
    jmp .store                               ; Save the completion timestamp.

.paused:
    mov eax, [esi+TIMER_PAUSED_AT_LO]        ; Freeze at pause start low word.
    mov edx, [esi+TIMER_PAUSED_AT_HI]        ; Freeze at pause start high word.

.store:
    mov [esi+TIMER_STOPPED_LO], eax          ; Store completion low word.
    mov [esi+TIMER_STOPPED_HI], edx          ; Store completion high word.
    mov dword [esi+TIMER_FINISHED], 1        ; Mark completion as captured.
    mov dword [esi+TIMER_PAUSED], 0          ; Completion ends the pause state.

.done:
    pop esi                                  ; Restore the saved state pointer.
    pop ebp                                  ; Restore the caller's frame pointer.
    ret                                      ; Return to C.

%ifidn __OUTPUT_FORMAT__, elf32
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
