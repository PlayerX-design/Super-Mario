;======================================================================
; states.inc  -  MODULE 14: GAME STATES     (Muhammad Soban, 25F-0099)
;======================================================================
; Syntax in this file: NAME equ 5 = a constant (no memory used);
; .name: = a LOCAL label (belongs to the procedure above it);
; pusha / popa = (186) save / restore all registers at once;
; times N db 0 = repeat the data N times (N zero bytes).
; ---- numbers private to this module ----
LD_TIME_STEP    equ 5                   ; seconds of time bonus counted/tick

;--------------------------------------------------------------
; RunState
; Purpose : One frame of the game. Jumps through the state table
;           to the handler of game_state. An unknown state is
;           reset to the title screen. The main loop calls this
;           again and again.
; Inputs  : none (reads game_state)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
RunState:
        push    bx
        mov     bl, [game_state]
        xor     bh, bh
        cmp     bl, ST_COUNT
        jb      .known
        xor     bl, bl                  ; bad value: back to the title
        mov     byte [game_state], ST_TITLE
.known:
        shl     bx, 1                   ; table entries are words
        ; call [table+bx] = indirect call: the address is read from memory
        call    [state_table+bx]        ; jump-table call
        pop     bx
        ret

;--------------------------------------------------------------
; StateTitle
; Purpose : Title screen with a START / EXIT menu. UP and DOWN
;           choose (menu_sel), ENTER confirms, ESC exits.
; Inputs  : none (reads key_last, menu_sel)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StateTitle:
        pusha
        mov     al, [key_last]
        mov     byte [key_last], 0      ; consume the key event
        cmp     al, SC_UP
        jne     .not_up
        mov     byte [menu_sel], 0
        jmp     .draw
.not_up:
        cmp     al, SC_DOWN
        jne     .not_down
        mov     byte [menu_sel], 1
        jmp     .draw
.not_down:
        cmp     al, SC_ESC
        je      .exit
        cmp     al, SC_ENTER
        jne     .draw
        cmp     byte [menu_sel], 0
        jne     .exit
        call    ResetItems              ; clean slate for the first level
        call    NewGame                 ; Person 2: score, lives, hero, level
        mov     byte [game_state], ST_PLAYING
        jmp     .done
.exit:
        mov     byte [game_state], ST_EXIT
        jmp     .done
.draw:
        call    ClearBuffer
        push    40
        push    s_title
        push    C_YELLOW
        call    DrawCentered
        mov     ax, C_WHITE             ; colour of "START"
        mov     bx, C_WHITE             ; colour of "EXIT"
        cmp     byte [menu_sel], 0
        jne     .exit_chosen
        mov     ax, C_YELLOW            ; the chosen entry is yellow
        jmp     .colours_ready
.exit_chosen:
        mov     bx, C_YELLOW
.colours_ready:
        ; START and EXIT lines; the chosen one is yellow
        push    96
        push    s_start
        push    ax
        call    DrawCentered
        push    112
        push    s_exit
        push    bx
        call    DrawCentered
        push    152
        push    s_keys
        push    C_GRAY
        call    DrawCentered
        call    ShowBuffer
        call    WaitTick
.done:
        popa
        ret

;--------------------------------------------------------------
; StatePlaying
; Purpose : One frame of the game itself. The order of one frame:
;           keys, hero input and movement, camera, enemies, items,
;           clock, then draw everything and wait for the tick.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StatePlaying:
        pusha
        mov     al, [key_last]
        cmp     al, SC_P
        jne     .not_pause
        mov     byte [key_last], 0
        mov     byte [game_state], ST_PAUSED
        jmp     .done
.not_pause:
        cmp     al, SC_ESC
        jne     .update
        mov     byte [key_last], 0
        mov     byte [game_state], ST_TITLE  ; Esc: back to the title
        jmp     .done
.update:
        call    DebugKeys               ; Person 2: F1, F2, F3
        call    UpdateHero              ; Person 2: keys -> velocity, pose
        call    MoveHeroX
        call    MoveHeroY
        ; head hit: the block reacts
        cmp     byte [head_hit], 1
        jne     .no_head
        push    word [head_hit_x]
        push    word [head_hit_y]
        call    TriggerBlock
.no_head:
        ; fell into a pit
        cmp     byte [collision_in_pit], 1
        jne     .alive
        mov     byte [gf_death_reason], DEATH_PIT
        call    BeginDeath              ; Person 2
.alive:
        call    FollowHero              ; Person 1: camera and left wall
        call    UpdateEnemies
        call    ResolveHeroEnemies
        call    UpdateMushroom
        call    CollectCoins
        call    UpdateBlockFX
        cmp     byte [game_state], ST_PLAYING
        jne     .draw                   ; just died: clock stops
        call    CountClock              ; Person 2: one-second clock
        ; time over: Mario dies
        cmp     word [time_left], 0
        jne     .flag
        mov     byte [gf_death_reason], DEATH_TIME
        call    BeginDeath
        jmp     .draw
.flag:
        ; flag pole: the win sequence starts
        call    CheckFlag               ; Person 2
        cmp     ax, 1
        jne     .draw
        call    BeginWin                ; Person 2
.draw:
        ; draw: back to front
        call    ClearBuffer
        call    DrawMap
        call    DrawBlockFX
        call    DrawEnemies
        call    DrawHero
        call    DrawHUD
        call    ShowBuffer
        call    WaitTick
.done:
        popa
        ret

;--------------------------------------------------------------
; StatePaused
; Purpose : Freeze the game and show PAUSED over the last frame.
;           P continues, ESC goes back to the title.
; Inputs  : none (reads key_last)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StatePaused:
        pusha
        mov     al, [key_last]
        cmp     al, SC_P
        jne     .not_p
        mov     byte [key_last], 0
        mov     byte [game_state], ST_PLAYING
        jmp     .done
.not_p:
        cmp     al, SC_ESC
        jne     .draw
        mov     byte [key_last], 0
        mov     byte [game_state], ST_TITLE  ; Esc: back to the title
        jmp     .done
.draw:
        push    88
        push    s_paused
        push    C_WHITE
        call    DrawCentered            ; drawn on the frame still in buffer
        push    104
        push    s_resume
        push    C_YELLOW
        call    DrawCentered
        call    ShowBuffer
        call    WaitTick
.done:
        popa
        ret

;--------------------------------------------------------------
; StateLifeLost
; Purpose : Life-lost screen for LIFELOST_TICKS (state_timer),
;           then Small Mario starts the level again.
; Inputs  : none (reads state_timer, lives)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StateLifeLost:
        pusha
        call    ClearBuffer
        push    72
        push    s_lifelost
        push    C_WHITE
        call    DrawCentered
        push    96
        push    s_liveleft
        push    C_WHITE
        call    DrawCentered
        xor     ax, ax
        mov     al, [lives]
        ; NASM calculates (SCREEN_W - 8) / 2 = 156 while assembling
        push    (SCREEN_W - 8) / 2      ; (186) x of one centred digit
        ; back to Small Mario and a fresh level
        push    112
        push    ax
        push    0
        push    1
        push    C_YELLOW
        call    DrawNumber
        ; show it; when the time is over start the level again
        call    ShowBuffer
        call    WaitTick
        dec     word [state_timer]
        jnz     .done
        push    1
        call    SetHealth               ; back to Small
        call    ResetItems
        call    ResetLevel              ; Person 2: map, entities, hero, time
        mov     byte [game_state], ST_PLAYING
.done:
        popa
        ret

;--------------------------------------------------------------
; StateLevelDone
; Purpose : Level-complete screen. The seconds left turn into
;           score (SCORE_TIME_SEC each, a few per tick); when the
;           count is finished ENTER returns to the title.
; Inputs  : none (reads time_left, key_last)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StateLevelDone:
        pusha
        xor     bx, bx                  ; bx = 1 if the bonus was counted
        cmp     word [time_left], 0
        je      .counted
        mov     bx, 1
        mov     cx, LD_TIME_STEP        ; take up to 5 seconds this tick
        cmp     [time_left], cx
        jae     .step_ok
        mov     cx, [time_left]         ; fewer than 5 left: take them all
.step_ok:
        sub     [time_left], cx
        mov     ax, SCORE_TIME_SEC
        mul     cx                      ; ax = seconds * 50 (fits a word)
        push    ax
        call    AddScore
.counted:
        ; draw the screen: title, seconds left, score
        call    ClearBuffer
        push    48
        push    s_complete
        push    C_YELLOW
        call    DrawCentered
        ; TIME and the seconds still to count
        push    96
        push    104
        push    s_time
        push    C_WHITE
        call    DrawText
        push    136
        push    104
        push    word [time_left]
        push    0
        push    3
        push    C_YELLOW
        call    DrawNumber
        ; SCORE and its 6 digits
        push    96
        push    120
        push    s_score
        push    C_WHITE
        call    DrawText
        push    144
        push    120
        push    word [score_lo]
        push    word [score_hi]
        push    6
        push    C_YELLOW
        call    DrawNumber
        ; the prompt appears when the count is finished
        cmp     word [time_left], 0
        jne     .shown                  ; still counting: no prompt yet
        push    152
        push    s_press
        push    C_WHITE
        call    DrawCentered
.shown:
        call    ShowBuffer
        call    WaitTick
        or      bx, bx
        jz      .keys
        mov     byte [key_last], 0      ; keys pressed while counting are lost
        jmp     .done
.keys:
        mov     al, [key_last]
        cmp     al, SC_ESC
        je      .exit
        cmp     al, SC_ENTER
        jne     .done
        mov     byte [key_last], 0
        mov     byte [game_state], ST_TITLE
        jmp     .done
.exit:
        mov     byte [key_last], 0
        mov     byte [game_state], ST_EXIT
.done:
        popa
        ret

;--------------------------------------------------------------
; StateGameOver
; Purpose : Game-over screen with the final score. ENTER returns
;           to the title, ESC exits.
; Inputs  : none (reads key_last, score)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StateGameOver:
        pusha
        mov     al, [key_last]
        cmp     al, SC_ESC
        je      .exit
        cmp     al, SC_ENTER
        jne     .draw
        mov     byte [key_last], 0
        mov     byte [game_state], ST_TITLE
        jmp     .done
.exit:
        mov     byte [key_last], 0
        mov     byte [game_state], ST_EXIT
        jmp     .done
.draw:
        ; draw the game-over screen
        call    ClearBuffer
        push    72
        push    s_gameover
        push    C_LRED
        call    DrawCentered
        ; SCORE and its 6 digits
        push    104
        push    104
        push    s_score
        push    C_WHITE
        call    DrawText
        push    152
        push    104
        push    word [score_lo]
        push    word [score_hi]
        push    6
        push    C_YELLOW
        call    DrawNumber
        ; ask for ENTER
        push    144
        push    s_press
        push    C_WHITE
        call    DrawCentered
        call    ShowBuffer
        call    WaitTick
.done:
        popa
        ret

;--------------------------------------------------------------
; StateExit
; Purpose : Leave the game. Cleanup() restores keyboard, timer,
;           PIT rate and text mode, then DOS ends the program.
;           (If mario.asm's main loop already handles ST_EXIT,
;           this entry can be reduced to a plain RET.)
; Inputs  : none
; Outputs : none (does not return)
; Changes : not applicable
;--------------------------------------------------------------
StateExit:
        call    Cleanup
        mov     ax, 4C00h               ; DOS: end the program
        int     21h
        ret

; ---- private data of states.inc ----
; state jump table: one word per game state, in the order of the
; ST_ constants (ST_TITLE = 0 ... ST_EXIT = 8)
state_table     dw StateTitle
                dw StatePlaying
                dw StatePaused
                dw StateDying           ; Person 2
                dw StateLifeLost
                dw StateWinSeq          ; Person 2
                dw StateLevelDone
                dw StateGameOver
                dw StateExit
s_title         db 'SUPER MARIO', 0
s_start         db 'START', 0
s_exit          db 'EXIT', 0
s_keys          db 'UP DOWN ENTER', 0
s_paused        db 'PAUSED', 0
s_resume        db 'P TO RESUME', 0
s_lifelost      db 'LIFE LOST', 0
s_liveleft      db 'LIVES LEFT', 0
s_complete      db 'LEVEL COMPLETE', 0
s_press         db 'PRESS ENTER', 0
s_gameover      db 'GAME OVER', 0
