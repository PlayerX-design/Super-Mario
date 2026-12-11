
; ==========================================
; MODULE 9 - PLAYER MOVEMENT AND PHYSICS
; PERSON 2
; 8.8 FIXED-POINT SYSTEM
; ==========================================

; The hero variables are shared, in data.inc:
; hero_x + hero_xf (whole pixel + fraction), hero_y + hero_yf
; (y of the FEET), hero_vx, hero_vy (8.8), hero_on_ground,
; hero_facing, hero_pose, hero_hp, hero_form, hero_invuln,
; stomp_chain, hero_jump_held (Space held last frame)


; ==========================================
; PHYSICS CONSTANTS
; ==========================================

HERO_ACCEL       equ 0020h
HERO_FRICTION    equ 0010h

HERO_WALK_SPEED  equ 0180h
HERO_RUN_SPEED   equ 0280h

HERO_GRAVITY     equ 0040h
HERO_JUMP_SPEED  equ 0FA80h
HERO_JUMP_CUTOFF equ 0FE00h

HERO_MAX_FALL    equ 00400h
HERO_BRAKE       equ BRAKE_ACC


; ==========================================
; UpdateHero
; Purpose : speeds of Mario for this frame: walk, run, brake,
;           friction, jump, variable jump height, gravity, facing
;           and pose. MoveHeroX and MoveHeroY then move him.
; Inputs  : none (reads key_state and the hero variables)
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

UpdateHero:

    push ax
    push bx

    ; Feet before this frame, for the stomp test

    mov ax,[cs:hero_y]
    mov [cs:hero_prev_feet_y],ax

    ; Select maximum speed

    mov bx,HERO_WALK_SPEED

    cmp byte [cs:key_state+KB_SHIFT],1
    je .run_speed

    cmp byte [cs:key_state+KB_RSHIFT],1
    je .run_speed

    jmp .direction

.run_speed:

    mov bx,HERO_RUN_SPEED


; ==========================================
; HORIZONTAL MOVEMENT
; ==========================================

.direction:

    ; Right key

    cmp byte [cs:key_state+KB_RIGHT],1
    jne .left_check

    mov byte [cs:hero_facing],1

    ; Still moving left: brake faster than friction

    cmp word [cs:hero_vx],0
    jge .accel_right

    add word [cs:hero_vx],HERO_BRAKE
    jmp .jump_check

.accel_right:

    add word [cs:hero_vx],HERO_ACCEL

    cmp word [cs:hero_vx],bx
    jle .jump_check

    mov word [cs:hero_vx],bx

    jmp .jump_check


.left_check:

    ; Left key

    cmp byte [cs:key_state+KB_LEFT],1
    jne .friction

    mov byte [cs:hero_facing],0

    ; Still moving right: brake faster than friction

    cmp word [cs:hero_vx],0
    jle .accel_left

    sub word [cs:hero_vx],HERO_BRAKE
    jmp .jump_check

.accel_left:

    sub word [cs:hero_vx],HERO_ACCEL

    mov ax,bx
    neg ax

    cmp word [cs:hero_vx],ax
    jge .jump_check

    mov word [cs:hero_vx],ax

    jmp .jump_check


; ==========================================
; FRICTION
; ==========================================

.friction:

    cmp word [cs:hero_vx],0
    je .jump_check

    jg .slow_right

    ; Slow left movement

    add word [cs:hero_vx],HERO_FRICTION

    cmp word [cs:hero_vx],0
    jl .jump_check

    mov word [cs:hero_vx],0

    jmp .jump_check


.slow_right:

    ; Slow right movement

    sub word [cs:hero_vx],HERO_FRICTION

    cmp word [cs:hero_vx],0
    jg .jump_check

    mov word [cs:hero_vx],0


; ==========================================
; JUMP CONTROL
; ==========================================

.jump_check:

    cmp byte [cs:key_state+KB_SPACE],0
    je .space_released

    ; Prevent repeated jumping while holding Space

    cmp byte [cs:hero_jump_held],1
    je .gravity

    ; Jump only while grounded

    cmp byte [cs:hero_on_ground],1
    jne .gravity

    mov word [cs:hero_vy],HERO_JUMP_SPEED

    mov byte [cs:hero_on_ground],0

    jmp .gravity


.space_released:

    ; Variable jump height

    cmp byte [cs:hero_on_ground],1
    je .gravity

    cmp word [cs:hero_vy],0
    jge .gravity

    cmp word [cs:hero_vy],HERO_JUMP_CUTOFF
    jge .gravity

    mov word [cs:hero_vy],HERO_JUMP_CUTOFF


; ==========================================
; SPACE KEY MEMORY
; ==========================================

.gravity:

    cmp byte [cs:key_state+KB_SPACE],0
    jne .space_held

    mov byte [cs:hero_jump_held],0

    jmp .apply_gravity


.space_held:

    mov byte [cs:hero_jump_held],1


; ==========================================
; GRAVITY
; ==========================================

.apply_gravity:

    cmp byte [cs:hero_on_ground],1
    jne .airborne

    mov word [cs:hero_vy],0

    jmp .pose


.airborne:

    add word [cs:hero_vy],HERO_GRAVITY

    cmp word [cs:hero_vy],HERO_MAX_FALL
    jle .pose

    mov word [cs:hero_vy],HERO_MAX_FALL


; ==========================================
; PLAYER POSE
; ==========================================

.pose:

    cmp byte [cs:hero_on_ground],1
    jne .jump_pose

    cmp word [cs:hero_vx],0
    je .idle_pose

    mov byte [cs:hero_pose],1

    jmp .finish


.idle_pose:

    mov byte [cs:hero_pose],0

    jmp .finish


.jump_pose:

    mov byte [cs:hero_pose],2


; ==========================================
; FINISH
; ==========================================

.finish:

    pop bx
    pop ax

    ret


; ==========================================
; SetHealth
; Purpose : set hero_hp and hero_form together (hp 2 = Super,
;           1 or 0 = Small). The feet stay, so Mario grows upward.
; Inputs  : [bp+4] = hp (word, 0..2)
; Outputs : none
; Changes : flags only (all other registers preserved)
; ==========================================

SetHealth:

    push bp
    mov bp,sp
    push ax

    mov ax,[bp+4]
    mov [cs:hero_hp],al

    mov byte [cs:hero_form],1

    cmp al,2
    jne .health_done

    mov byte [cs:hero_form],2

.health_done:

    pop ax
    pop bp

    ret 2


; ==========================================
; HeroHeight
; Purpose : height of Mario for his form
; Inputs  : none
; Outputs : AX = 16 (Small) or 32 (Super)
; Changes : AX, flags (all other registers preserved)
; ==========================================

HeroHeight:

    mov ax,HERO_H_SMALL

    cmp byte [cs:hero_form],2
    jne .height_done

    mov ax,HERO_H_SUPER

.height_done:

    ret
