
; ==========================================
; MODULE 10 - COLLISION DETECTION
; PERSON 2 - FAST COAL PROJECT
; ==========================================

HERO_WIDTH  equ 16
PIT_LIMIT   equ PIT_Y

collision_hit_wall db 0
collision_hit_head db 0
collision_landed db 0
collision_in_pit db 0
collision_at_flag db 0

collision_temp_x dw 0
collision_temp_y dw 0

hero_prev_feet_y dw 0

collision_enemy_stomp db 0
collision_enemy_hurt db 0
collision_enemy_defeated db 0


; ==========================================
; IsSolidAt
; Purpose : is the tile at a world pixel solid?
; Inputs  : [bp+6] = pixel x (word), [bp+4] = pixel y (word)
; Outputs : AX = 1 solid, 0 not solid
; Changes : AX, flags (all other registers preserved)
; ==========================================

IsSolidAt:

    push bp
    mov bp,sp

    push word [bp+6]
    push word [bp+4]
    call GetTile

    cmp al,0
    je .not_solid

    cmp al,11
    je .not_solid

    cmp al,12
    je .not_solid

    mov ax,1
    pop bp
    ret 4

.not_solid:

    mov ax,0
    pop bp
    ret 4


; ==========================================
; SideSolid
; Purpose : is any tile solid on one side of Mario at pixel x?
;           Tests his upper and lower corner rows, and the middle
;           too when he is Super (32 pixels tall).
; Inputs  : [bp+4] = pixel x (word)
; Outputs : AX = 1 solid, 0 free
; Changes : AX, flags (all other registers preserved)
; ==========================================

SideSolid:

    push bp
    mov bp,sp
    push bx

    ; Upper corner: top of Mario + 1

    call HeroHeight
    mov bx,[cs:hero_y]
    sub bx,ax
    inc bx

    push word [bp+4]
    push bx
    call IsSolidAt
    cmp ax,1
    je .side_done

    ; Middle (Super Mario only)

    call HeroHeight
    cmp ax,HERO_H_SUPER
    jne .lower

    mov bx,[cs:hero_y]
    sub bx,HERO_H_SMALL

    push word [bp+4]
    push bx
    call IsSolidAt
    cmp ax,1
    je .side_done

.lower:

    ; Lower corner: feet - 1

    mov bx,[cs:hero_y]
    dec bx

    push word [bp+4]
    push bx
    call IsSolidAt

.side_done:

    pop bx
    pop bp
    ret 2


; ==========================================
; MoveHeroX
; Purpose : move Mario by hero_vx (8.8), stop him at walls
; Inputs  : none
; Outputs : collision_hit_wall = 1 when a wall stopped him
; Changes : flags only (all other registers preserved)
; ==========================================

MoveHeroX:

    push ax
    push bx

    mov byte [cs:collision_hit_wall],0

    ; New x = x + vx: fraction byte first, carry into the word

    mov ax,[cs:hero_vx]
    add [cs:hero_xf],al
    mov al,ah
    cbw
    adc ax,[cs:hero_x]
    mov [cs:collision_temp_x],ax

    cmp ax,0
    jge .check_left

    mov word [cs:hero_x],0
    mov byte [cs:hero_xf],0
    mov word [cs:hero_vx],0
    mov byte [cs:collision_hit_wall],1
    jmp .done

.check_left:

    ; Left side

    push word [cs:collision_temp_x]
    call SideSolid
    cmp ax,1
    je .left_wall

    ; Right side

    mov ax,[cs:collision_temp_x]
    add ax,HERO_WIDTH-1

    push ax
    call SideSolid
    cmp ax,1
    je .right_wall

    mov ax,[cs:collision_temp_x]
    mov [cs:hero_x],ax

    jmp .done

.left_wall:

    mov ax,[cs:collision_temp_x]
    sar ax,4
    inc ax
    shl ax,4

    mov [cs:hero_x],ax
    mov byte [cs:hero_xf],0
    mov word [cs:hero_vx],0
    mov byte [cs:collision_hit_wall],1

    jmp .done

.right_wall:

    mov ax,[cs:collision_temp_x]
    add ax,HERO_WIDTH-1
    sar ax,4
    shl ax,4
    sub ax,HERO_WIDTH

    mov [cs:hero_x],ax
    mov byte [cs:hero_xf],0
    mov word [cs:hero_vx],0
    mov byte [cs:collision_hit_wall],1

.done:

    pop bx
    pop ax
    ret


; ==========================================
; MoveHeroY
; Purpose : move Mario by hero_vy (8.8). Falling: land on solid
;           tiles. Rising: stop under solid tiles and report the
;           tile in head_hit / head_hit_x / head_hit_y. Then the
;           pit test (top of Mario at or below PIT_LIMIT).
; Inputs  : none
; Outputs : collision_hit_head, collision_landed, collision_in_pit
; Changes : flags only (all other registers preserved)
; ==========================================

MoveHeroY:

    push ax
    push bx

    mov byte [cs:collision_hit_head],0
    mov byte [cs:collision_landed],0
    mov byte [cs:collision_in_pit],0
    mov byte [cs:head_hit],0

    ; New feet y = y + vy: fraction byte first, carry into the word

    mov ax,[cs:hero_vy]
    add [cs:hero_yf],al
    mov al,ah
    cbw
    adc ax,[cs:hero_y]
    mov [cs:collision_temp_y],ax

    cmp word [cs:hero_vy],0
    jl .check_ceiling

    ; Bottom-left

    mov ax,[cs:hero_x]
    inc ax

    push ax
    push word [cs:collision_temp_y]
    call IsSolidAt
    cmp ax,1
    je .land

    ; Bottom-right

    mov ax,[cs:hero_x]
    add ax,HERO_WIDTH-1

    push ax
    push word [cs:collision_temp_y]
    call IsSolidAt
    cmp ax,1
    je .land

    jmp .save_y

.check_ceiling:

    ; bx = top of Mario at the new position

    call HeroHeight
    mov bx,[cs:collision_temp_y]
    sub bx,ax

    ; Top-left

    mov ax,[cs:hero_x]
    inc ax

    push ax
    push bx
    call IsSolidAt
    cmp ax,1
    je .head_left

    ; Top-right

    mov ax,[cs:hero_x]
    add ax,HERO_WIDTH-1

    push ax
    push bx
    call IsSolidAt
    cmp ax,1
    je .head_right

    jmp .save_y

.land:

    mov ax,[cs:collision_temp_y]
    sar ax,4
    shl ax,4

    mov [cs:hero_y],ax
    mov byte [cs:hero_yf],0
    mov word [cs:hero_vy],0

    mov byte [cs:hero_on_ground],1
    mov byte [cs:stomp_chain],0
    mov byte [cs:collision_landed],1

    jmp .check_pit

.head_left:

    mov ax,[cs:hero_x]
    inc ax
    jmp .hit_ceiling

.head_right:

    mov ax,[cs:hero_x]
    add ax,HERO_WIDTH-1

.hit_ceiling:

    ; Tell the blocks module which tile was hit

    mov byte [cs:head_hit],1
    mov [cs:head_hit_x],ax
    mov [cs:head_hit_y],bx

    ; Top of Mario = bottom of that tile, feet = top + height

    mov ax,bx
    sar ax,4
    inc ax
    shl ax,4
    mov bx,ax

    call HeroHeight
    add ax,bx

    mov [cs:hero_y],ax
    mov byte [cs:hero_yf],0
    mov word [cs:hero_vy],0

    mov byte [cs:hero_on_ground],0
    mov byte [cs:collision_hit_head],1

    jmp .check_pit

.save_y:

    mov ax,[cs:collision_temp_y]
    mov [cs:hero_y],ax
    mov byte [cs:hero_on_ground],0

.check_pit:

    call HeroHeight
    mov bx,[cs:hero_y]
    sub bx,ax

    cmp bx,PIT_LIMIT
    jl .done

    mov byte [cs:collision_in_pit],1

.done:

    pop bx
    pop ax
    ret


; ==========================================
; Overlap
; Purpose : do two rectangles overlap? (x, y = top-left corner)
; Inputs  : [bp+18] = x1, [bp+16] = y1, [bp+14] = w1,
;           [bp+12] = h1, [bp+10] = x2, [bp+8] = y2,
;           [bp+6] = w2, [bp+4] = h2 (words)
; Outputs : AX = 1 overlap, 0 no overlap
; Changes : AX, flags (all other registers preserved)
; ==========================================

Overlap:

    push bp
    mov bp,sp
    push bx

    mov ax,0

    ; Rectangle 1 right

    mov bx,[bp+18]
    add bx,[bp+14]
    cmp bx,[bp+10]
    jle .no_overlap

    ; Rectangle 2 right

    mov bx,[bp+10]
    add bx,[bp+6]
    cmp bx,[bp+18]
    jle .no_overlap

    ; Rectangle 1 bottom

    mov bx,[bp+16]
    add bx,[bp+12]
    cmp bx,[bp+8]
    jle .no_overlap

    ; Rectangle 2 bottom

    mov bx,[bp+8]
    add bx,[bp+4]
    cmp bx,[bp+16]
    jle .no_overlap

    mov ax,1

.no_overlap:

    pop bx
    pop bp
    ret 16


; ==========================================
; StompTest
; Purpose : stomp or hurt? Stomp = Mario is moving down and in the
;           previous frame his feet were above the upper half of
;           the enemy (Section 5.6)
; Inputs  : [bp+6] = enemy top y (word), [bp+4] = enemy height
; Outputs : AX = 1 stomp, 0 not a stomp
; Changes : AX, flags (all other registers preserved)
; ==========================================

StompTest:

    push bp
    mov bp,sp
    push dx

    mov ax,0

    cmp word [cs:hero_vy],0
    jle .not_stomp

    ; Upper half of the enemy ends at top + height / 2

    mov dx,[bp+4]
    sar dx,1
    add dx,[bp+6]
    cmp [cs:hero_prev_feet_y],dx
    jg .not_stomp

    ; Feet now at or below the enemy top

    mov dx,[cs:hero_y]
    cmp dx,[bp+6]
    jl .not_stomp

    mov ax,1

.not_stomp:

    pop dx
    pop bp
    ret 4


; ==========================================
; CheckEnemyCollision
; Purpose : Mario against one enemy (call it for every enemy).
;           Stomp: Mario bounces (higher with Space held) and the
;           stomp chain + 1. Side contact: nothing while
;           invulnerable; Super Mario becomes Small and blinks
;           2 s; Small Mario must die (caller calls BeginDeath).
;           Points and removing the enemy are the caller's job;
;           for a stomp the chain index is stomp_chain - 1.
; Inputs  : [bp+10] = enemy x, [bp+8] = enemy feet y,
;           [bp+6] = enemy width, [bp+4] = enemy height (words)
; Outputs : AX = 0 nothing, 1 stomp, 2 Mario dies
; Changes : AX, flags (all other registers preserved)
; ==========================================

CheckEnemyCollision:

    push bp
    mov bp,sp
    push bx
    push cx

    mov byte [cs:collision_enemy_stomp],0
    mov byte [cs:collision_enemy_hurt],0
    mov byte [cs:collision_enemy_defeated],0

    ; cx = enemy top

    mov cx,[bp+8]
    sub cx,[bp+4]

    ; Mario rectangle

    push word [cs:hero_x]
    call HeroHeight
    mov bx,[cs:hero_y]
    sub bx,ax
    push bx
    push word HERO_WIDTH
    push ax

    ; Enemy rectangle

    push word [bp+10]
    push cx
    push word [bp+6]
    push word [bp+4]

    call Overlap
    cmp ax,1
    je .overlapping

    mov ax,0
    jmp .exit_check

.overlapping:

    push cx
    push word [bp+4]
    call StompTest
    cmp ax,1
    je .successful_stomp

    jmp .enemy_hurt

.successful_stomp:

    mov byte [cs:collision_enemy_stomp],1
    mov byte [cs:collision_enemy_defeated],1

    ; Bounce, higher while Space is held

    mov word [cs:hero_vy],STOMP_BOUNCE

    cmp byte [cs:key_state+KB_SPACE],1
    jne .bounce_set

    mov word [cs:hero_vy],HERO_JUMP_SPEED

.bounce_set:

    mov byte [cs:hero_on_ground],0

    cmp byte [cs:stomp_chain],255
    je .stomp_done

    inc byte [cs:stomp_chain]

.stomp_done:

    mov ax,1
    jmp .exit_check

.enemy_hurt:

    mov ax,0

    cmp byte [cs:hero_invuln],0
    jne .exit_check

    ; Super Mario becomes Small and blinks for 2 seconds

    cmp byte [cs:hero_hp],2
    jne .small_dies

    push word 1
    call SetHealth
    mov byte [cs:hero_invuln],INVULN_TICKS

    jmp .exit_check

.small_dies:

    push word 0
    call SetHealth
    mov byte [cs:collision_enemy_hurt],1
    mov ax,2

.exit_check:

    pop cx
    pop bx
    pop bp

    ret 8


; ==========================================
; CheckFlag
; Purpose : is the middle of Mario on a flag pole tile?
; Inputs  : none (reads hero_x, hero_y)
; Outputs : AX = 1 at the flag, 0 not
;           (also collision_at_flag)
; Changes : AX, flags (all other registers preserved)
; ==========================================

CheckFlag:

    push bx

    mov byte [cs:collision_at_flag],0

    ; Middle of Mario: x + 8, feet - height / 2

    mov bx,[cs:hero_x]
    add bx,8
    push bx

    call HeroHeight
    shr ax,1
    mov bx,[cs:hero_y]
    sub bx,ax
    push bx

    call GetTile

    cmp al,12
    jne .no_flag

    mov byte [cs:collision_at_flag],1

    mov ax,1
    pop bx
    ret

.no_flag:

    mov ax,0
    pop bx
    ret
