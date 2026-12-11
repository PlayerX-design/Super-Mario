; ==========================================
; MODULE 15 - GAME FLOW
; PERSON 2
; ==========================================

STATE_TITLE          equ 0
STATE_PLAYING        equ 1
STATE_PAUSED         equ 2
STATE_DYING          equ 3
STATE_LIFE_LOST      equ 4
STATE_WIN_SEQUENCE   equ 5
STATE_LEVEL_COMPLETE equ 6
STATE_GAME_OVER      equ 7
STATE_EXIT           equ 8

DEATH_NONE  equ 0
DEATH_PIT   equ 1
DEATH_ENEMY equ 2
DEATH_TIME  equ 3

; Timers are measured in game ticks (30 ticks/second).
; DEATH_TICKS (1.5 s) is in constants.inc
LIFE_LOST_TICKS equ LIFELOST_TICKS
WIN_TICKS equ TICKS_PER_SEC

; game_state, lives and state_timer are shared, in data.inc
gf_death_reason db DEATH_NONE
gf_win_phase db 0
gf_hero_hidden db 0

; Flag points by the map row of Mario's feet (rows 0 to 9)
gf_flag_points dw 5000,5000,5000,5000,2000,800,400,400,100,100

; ==========================================
; BeginDeath
; Purpose : start the death sequence (Section 5.8). The caller
;           sets gf_death_reason first. Only while PLAYING.
; Inputs  : none (reads gf_death_reason)
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

BeginDeath:
    cmp byte [cs:game_state],STATE_PLAYING
    jne .done

    mov byte [cs:game_state],STATE_DYING
    mov word [cs:state_timer],DEATH_TICKS
    mov byte [cs:hero_pose],POSE_JUMP
    mov byte [cs:hero_invuln],0
    mov word [cs:hero_vx],0

    ; Enemy or time deaths get a short upward hop (about 48 px).
    ; Pit deaths continue falling instead of hopping.
    cmp byte [cs:gf_death_reason],DEATH_PIT
    je .done
    mov word [cs:hero_vy],0FB00h
    mov byte [cs:hero_on_ground],0
.done:
    ret

; ==========================================
; FinishDeath
; Purpose : lives - 1, then LIFE LOST or GAME OVER
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

FinishDeath:
    cmp byte [cs:lives],0
    je .game_over

    dec byte [cs:lives]
    cmp byte [cs:lives],0
    je .game_over

    mov byte [cs:game_state],STATE_LIFE_LOST
    mov word [cs:state_timer],LIFE_LOST_TICKS
    ret

.game_over:
    mov byte [cs:game_state],STATE_GAME_OVER
    mov word [cs:state_timer],0
    ret

; ==========================================
; BeginWin
; Purpose : flag pole touched (Section 5.11): flag points for
;           the row of Mario's feet, Mario snaps to the pole, the
;           clock and the controls are frozen
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

BeginWin:
    cmp byte [cs:game_state],STATE_PLAYING
    jne .done
    push bx
    mov byte [cs:game_state],STATE_WIN_SEQUENCE
    mov byte [cs:gf_win_phase],0

    ; Flag points: bx = row of Mario's feet, limited to 0..9
    mov bx,[cs:hero_y]
    dec bx
    sar bx,4
    cmp bx,0
    jge .row_low_ok
    mov bx,0
.row_low_ok:
    cmp bx,9
    jle .row_ok
    mov bx,9
.row_ok:
    shl bx,1
    push word [cs:gf_flag_points+bx]
    call AddScore

    ; Snap to the left side of the pole
    mov word [cs:hero_x],FLAG_COL*16-6
    mov byte [cs:hero_xf],0
    mov word [cs:hero_vx],0
    mov word [cs:hero_vy],0
    mov byte [cs:hero_facing],1
    mov byte [cs:hero_pose],POSE_JUMP
    pop bx
.done:
    ret

; ==========================================
; FinishWin
; Purpose : end of the win sequence: Mario disappears, then
;           LEVEL COMPLETE (its screen adds the time bonus)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

FinishWin:
    mov byte [cs:gf_hero_hidden],1
    mov byte [cs:game_state],STATE_LEVEL_COMPLETE
    mov word [cs:state_timer],0
    ret

; ==========================================
; StateDying / StateWinSeq
; Purpose : the DYING and WIN SEQUENCE entries of Person 3's state
;           table: one frame of UpdateGameFlow, then draw the level
;           (it keeps moving Mario, everything else is frozen) and
;           wait for the next tick
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

StateDying:
StateWinSeq:
    push ax
    call UpdateGameFlow
    call ClearBuffer
    call DrawMap
    call DrawBlockFX
    call DrawEnemies
    call DrawHero
    call DrawHUD
    call ShowBuffer
    call WaitTick
    pop ax
    ret

; ==========================================
; ResetLevel
; Purpose : start the level again: map, enemies and mushrooms,
;           clock, camera and Mario (Small, at the start)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

ResetLevel:
    push cx
    push si
    push di

    ; Map and entities back to their start copies
    call ResetMap
    mov si,ent_start
    mov di,ent_table
    mov cx,ENT_MAX*ENT_SIZE
    rep movsb

    ; Clock and camera
    mov word [cs:time_left],START_TIME
    mov byte [cs:sec_ticks],0
    call ResetCamera

    mov word [cs:hero_x],HERO_START_X
    mov byte [cs:hero_xf],0
    mov word [cs:hero_y],HERO_START_Y
    mov byte [cs:hero_yf],0
    mov word [cs:hero_vx],0
    mov word [cs:hero_vy],0

    mov byte [cs:hero_on_ground],1
    mov byte [cs:hero_facing],1
    mov byte [cs:hero_pose],0
    push word 1
    call SetHealth
    mov byte [cs:hero_invuln],0
    mov byte [cs:stomp_chain],0
    mov byte [cs:hero_jump_held],1
    mov byte [cs:gf_hero_hidden],0
    mov byte [cs:head_hit],0

    mov byte [cs:collision_hit_wall],0
    mov byte [cs:collision_hit_head],0
    mov byte [cs:collision_landed],0
    mov byte [cs:collision_in_pit],0
    mov byte [cs:collision_at_flag],0
    mov byte [cs:collision_enemy_stomp],0
    mov byte [cs:collision_enemy_hurt],0
    mov byte [cs:collision_enemy_defeated],0

    mov byte [cs:gf_death_reason],DEATH_NONE
    mov byte [cs:game_state],STATE_PLAYING
    mov word [cs:state_timer],0

    pop di
    pop si
    pop cx
    ret

; ==========================================
; NewGame
; Purpose : new game: score and coins 0, 3 lives, ResetLevel
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

NewGame:
    mov word [cs:score_lo],0
    mov word [cs:score_hi],0
    mov byte [cs:coins],0
    mov byte [cs:lives],START_LIVES
    mov byte [cs:gf_death_reason],DEATH_NONE
    call ResetLevel
    ret

; ==========================================
; UpdateGameFlow
; Purpose : one frame of the timed states: DYING (hop and fall),
;           LIFE LOST (wait, then reset), WIN SEQUENCE (slide
;           down the pole, walk right, then LEVEL COMPLETE)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

UpdateGameFlow:
    cmp byte [cs:game_state],STATE_DYING
    je .dying

    cmp byte [cs:game_state],STATE_LIFE_LOST
    je .life_lost

    cmp byte [cs:game_state],STATE_WIN_SEQUENCE
    je .winning

    ret

.dying:
    ; Animate the hop and the fall with gravity, no collisions.
    ; Pit deaths are already below the playable floor.
    cmp byte [cs:gf_death_reason],DEATH_PIT
    je .death_timer

    push ax
    mov ax,[cs:hero_vy]
    add [cs:hero_yf],al
    mov al,ah
    cbw
    adc [cs:hero_y],ax
    pop ax

.death_gravity:
    add word [cs:hero_vy],HERO_GRAVITY
    cmp word [cs:hero_vy],HERO_MAX_FALL
    jle .death_timer
    mov word [cs:hero_vy],HERO_MAX_FALL

.death_timer:
    cmp word [cs:state_timer],0
    je .finish_death
    dec word [cs:state_timer]
    ret

.finish_death:
    call FinishDeath
    ret

.life_lost:
    cmp word [cs:state_timer],0
    je .restart_level
    dec word [cs:state_timer]
    ret

.restart_level:
    call ResetLevel
    ret

.winning:
    ; Phase 0: slide down the pole to the base block
    cmp byte [cs:gf_win_phase],0
    jne .win_walk
    add word [cs:hero_y],4
    cmp word [cs:hero_y],(FLAG_ROW_LAST+1)*16
    jl .win_done
    mov word [cs:hero_y],(FLAG_ROW_LAST+1)*16
    mov byte [cs:gf_win_phase],1
    mov word [cs:state_timer],WIN_TICKS
    ret

.win_walk:
    ; Phase 1: walk right for about 1 second
    mov byte [cs:hero_pose],POSE_RUN
    add word [cs:hero_x],2
    cmp word [cs:hero_x],LEVEL_W_PX-16
    jle .off_base
    mov word [cs:hero_x],LEVEL_W_PX-16
.off_base:
    cmp word [cs:hero_x],FLAG_COL*16+8
    jl .win_timer
    mov word [cs:hero_y],GROUND_Y
.win_timer:
    cmp word [cs:state_timer],0
    je .finish_win
    dec word [cs:state_timer]
.win_done:
    ret

.finish_win:
    call FinishWin
    ret

; ==========================================
; DebugKeys
; Purpose : debug keys while playing: F1 = time 5, F2 = coins 99,
;           F3 = become Super
; Inputs  : none (reads key_state)
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

DebugKeys:
    cmp byte [cs:key_state+SC_F1],1
    jne .f2
    mov word [cs:time_left],5
.f2:
    cmp byte [cs:key_state+SC_F2],1
    jne .f3
    mov byte [cs:coins],99
.f3:
    cmp byte [cs:key_state+SC_F3],1
    jne .keys_done
    push word 2
    call SetHealth
.keys_done:
    ret

; ==========================================
; Cleanup
; Purpose : restore the keyboard and timer vectors (and timer
;           rate) and text mode, on every exit path
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

Cleanup:
    push ax
    call RemoveKeyboard
    call RemoveTimer
    mov ax,0003h
    int 10h
    mov byte [cs:game_state],STATE_EXIT
    pop ax
    ret
