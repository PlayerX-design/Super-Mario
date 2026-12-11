; ==========================================
; MODULE 8 - TIMER AND GAME CLOCK
; PERSON 2
; NASM 16-BIT COM PROGRAM
; USES INT 08h, PIT SET TO 30 TICKS A SECOND
; ==========================================

timer_old_offset  dw 0
timer_old_segment dw 0
timer_installed   db 0

; tick_count and tick_acc are shared, in data.inc
timer_last_tick   dw 0


; ==========================================
; InstallTimer
; Purpose : save the original INT 08h vector, install TimerISR
;           and set the PIT to 30 ticks a second (PIT_DIVISOR)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

InstallTimer:

    push ax
    push bx
    push dx
    push ds
    push es

    cmp byte [cs:timer_installed],1
    je .install_done

    ; Save original INT 08h vector

    mov ax,3508h
    int 21h

    mov [cs:timer_old_offset],bx
    mov [cs:timer_old_segment],es

    ; Reset timer variables

    mov byte [cs:tick_acc],0
    mov ax,[cs:tick_count]
    mov [cs:timer_last_tick],ax

    ; Install new interrupt

    push cs
    pop ds

    mov dx,TimerISR
    mov ax,2508h
    int 21h

    ; PIT channel 0, mode 3: 1193182 / PIT_DIVISOR = 30 Hz

    cli
    mov al,36h
    out 43h,al
    mov ax,PIT_DIVISOR
    out 40h,al
    mov al,ah
    out 40h,al
    sti

    mov byte [cs:timer_installed],1

.install_done:

    pop es
    pop ds
    pop dx
    pop bx
    pop ax

    ret


; ==========================================
; TimerISR
; Purpose : INT 08h handler, 30 times a second. Counts one game
;           tick, then chains to the original handler on 18 of
;           every 30 ticks so the BIOS clock keeps 18.2 Hz; on the
;           other ticks it sends the EOI itself.
; Inputs  : none (hardware interrupt)
; Outputs : tick_count
; Changes : nothing (every register is saved)
; ==========================================

TimerISR:

    push ax
    push ds

    push cs
    pop ds

    ; Count timer ticks

    inc word [tick_count]

    ; BIOS clock: 18 of every 30 ticks go to the old handler

    add byte [tick_acc],BIOS_ACC_ADD

    cmp byte [tick_acc],TICKS_PER_SEC
    jl .own_eoi

    sub byte [tick_acc],TICKS_PER_SEC

    pop ds
    pop ax

    ; Chain original BIOS handler (it sends the EOI and IRET)

    jmp far [cs:timer_old_offset]

.own_eoi:

    ; PIC end of interrupt

    mov al,20h
    out 20h,al

    pop ds
    pop ax

    iret


; ==========================================
; WaitTick
; Purpose : wait for the next timer tick (frame start)
; Inputs  : none
; Outputs : AX = number of ticks since the last WaitTick
; Changes : AX, flags (all other registers preserved)
; ==========================================

WaitTick:

.wait_loop:

    mov ax,[cs:tick_count]
    cmp ax,[cs:timer_last_tick]
    je .wait_loop

    sub ax,[cs:timer_last_tick]

    push bx
    mov bx,[cs:tick_count]
    mov [cs:timer_last_tick],bx
    pop bx

    ret


; ==========================================
; CountClock
; Purpose : the game clock and the invulnerability timer. Called
;           once per frame ONLY in the PLAYING state, so the clock
;           is frozen when paused, dying and after the flag.
;           30 ticks = 1 second = time_left - 1.
; Inputs  : none (one call = one tick)
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

CountClock:

    ; One second after TICKS_PER_SEC ticks

    inc byte [cs:sec_ticks]

    cmp byte [cs:sec_ticks],TICKS_PER_SEC
    jl .invuln

    mov byte [cs:sec_ticks],0

    cmp word [cs:time_left],0
    je .invuln

    dec word [cs:time_left]

.invuln:

    ; Invulnerability counts down to 0

    cmp byte [cs:hero_invuln],0
    je .next_tick

    dec byte [cs:hero_invuln]

.next_tick:

    ret


; ==========================================
; RemoveTimer
; Purpose : set the PIT back to 18.2 Hz and put the original
;           INT 08h vector back (does nothing when not installed)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

RemoveTimer:

    push ax
    push dx
    push ds

    cmp byte [cs:timer_installed],1
    jne .remove_done

    ; PIT back to the BIOS rate (divisor 0 = 65536)

    cli
    mov al,36h
    out 43h,al
    mov al,0
    out 40h,al
    out 40h,al
    sti

    ; Restore original INT 08h vector

    mov dx,[cs:timer_old_offset]
    mov ax,[cs:timer_old_segment]

    mov ds,ax

    mov ax,2508h
    int 21h

    mov byte [cs:timer_installed],0

.remove_done:

    pop ds
    pop dx
    pop ax

    ret
