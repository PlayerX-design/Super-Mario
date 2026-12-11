;======================================================================
; PERSON 3 : ENEMIES, ITEMS AND UI              (Modules 11, 12, 13, 14)
;
;   >>>>>>>>>>   MY PART STARTS HERE   <<<<<<<<<<
;   Name    : Muhammad Soban
;   Roll No : 25F-0099
;
; Written to follow constants.inc and data.inc (the team contract):
; stack parameters pushed left to right, BP frame, RET 2*N, every
; register preserved except the AX result, direction flag clear.
; In the project this part is four files, in this order:
;    enemies.inc  blocks.inc  hud.inc  states.inc
; Person 3 hooks no interrupt (the keyboard and timer ISRs are Person
; 2's), so this part contains no ISR.
;----------------------------------------------------------------------
; NASM SYNTAX USED IN THIS FILE THAT IS NOT EVERYDAY ASSEMBLY
;   NAME equ 5     gives NAME a constant value while assembling. It uses
;                  no memory: NASM pastes the number in (like #define).
;   times N db 0   repeats the data N times (reserves N zero bytes).
;   db -2          a negative number is stored in two's complement.
;   .name:         a LOCAL label. It belongs to the nearest procedure
;                  label above it, so .loop can be used in every
;                  procedure without clashing.
;   word / byte    written before [memory] to give the size, because
;                  NASM cannot guess it when there is no register.
;   pusha / popa   (186) push / pop AX,CX,DX,BX,SP,BP,SI,DI at once.
;   shl ax, 4      (186) shift by a number. The 8086 only allows 1 or CL.
;   push 5         (186) push a number directly.
;   cbw            sign-extend AL into AX (AH becomes 00h or FFh).
;   shr / sar      shift right: shr fills with 0, sar keeps the sign.
;   adc            add with carry: also adds the carry flag.
;   jl jg jle jge  SIGNED jumps.   jb ja jbe jae  are UNSIGNED jumps.
;   0FFF0h         a hexadecimal number (h at the end; a leading 0 is
;                  needed when the first digit is a letter).
;   -(EN_W + 48)   NASM calculates such expressions while assembling,
;                  so the program only sees the final number.
;----------------------------------------------------------------------
;======================================================================

;======================================================================
; enemies.inc  -  MODULE 11: ENEMIES        (Muhammad Soban, 25F-0099)
;======================================================================
; Syntax in this file: NAME equ 5 = a constant (no memory used);
; .name: = a LOCAL label (belongs to the procedure above it);
; pusha / popa = (186) save / restore all registers at once;
; times N db 0 = repeat the data N times (N zero bytes).
; ---- numbers private to this module ----
EN_W            equ 16                  ; enemy sprite width in pixels
EN_H            equ 16                  ; enemy sprite height in pixels
EN_INSET        equ 2                   ; hitbox is smaller than the sprite
EN_FOOT_L       equ 3                   ; left foot probe, pixels from x
EN_FOOT_R       equ 12                  ; right foot probe, pixels from x
EN_ACT_MARGIN   equ 32                  ; wake up this far right of screen
EN_REMOVE_MARGIN equ 48                 ; remove this far left of screen
EN_STOMP_ZONE   equ 8                   ; hero feet this far above enemy feet

;--------------------------------------------------------------
; UpdateEnemies
; Purpose : One game tick for every enemy: wake up waiting ones
;           near the screen, walk, turn, fall, run the flat timer
;           and the shell, remove the dead, then shell kills.
; Inputs  : none (reads ent_table, camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
UpdateEnemies:
        pusha                           ; (186) save all registers
        call    ActivateEnemies
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: visit every record of the entity table once
.each:
        mov     al, [si+ENT_TYPE]
        cmp     al, ET_GOOMBA
        je      .enemy
        cmp     al, ET_KOOPA
        jne     .next
.enemy:
        cmp     byte [si+ENT_STATE], ES_WAIT
        je      .next                   ; not awake yet
        push    si
        call    UpdateOneEnemy
.next:
        add     si, ENT_SIZE
        loop    .each
        call    ShellKills
        popa
        ret

;--------------------------------------------------------------
; ActivateEnemies
; Purpose : Wake up enemies that wait just right of the screen,
;           but never more than MAX_ENEMIES_ON awake at once.
; Inputs  : none (reads ent_table, camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ActivateEnemies:
        pusha
        xor     dx, dx                  ; dx = enemies awake right now
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop 1: count the enemies that are awake (not mushrooms)
.count:
        mov     al, [si+ENT_TYPE]
        cmp     al, ET_GOOMBA
        je      .is_enemy
        cmp     al, ET_KOOPA
        jne     .count_next
.is_enemy:
        cmp     byte [si+ENT_STATE], ES_WAIT
        je      .count_next
        inc     dx
.count_next:
        add     si, ENT_SIZE
        loop    .count
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop 2: wake up waiting enemies that are close enough
.wake:
        cmp     byte [si+ENT_STATE], ES_WAIT
        jne     .wake_next
        mov     al, [si+ENT_TYPE]
        cmp     al, ET_GOOMBA
        je      .candidate
        cmp     al, ET_KOOPA
        jne     .wake_next
.candidate:
        cmp     dx, MAX_ENEMIES_ON
        jae     .done                   ; the 8-enemy limit is reached
        mov     ax, [si+ENT_X]
        sub     ax, [camera_x]          ; ax = screen x of the enemy
        cmp     ax, SCREEN_W + EN_ACT_MARGIN
        jge     .wake_next              ; still too far to the right
        mov     byte [si+ENT_STATE], ES_WALK
        mov     ax, GOOMBA_V
        cmp     byte [si+ENT_TYPE], ET_GOOMBA
        je      .speed_chosen
        mov     ax, KOOPA_V
.speed_chosen:
        cmp     byte [si+ENT_DIR], DIR_LEFT
        jne     .sign_ok
        neg     ax                      ; walking left = negative velocity
.sign_ok:
        mov     [si+ENT_VX], ax
        inc     dx
.wake_next:
        add     si, ENT_SIZE
        loop    .wake
.done:
        popa
        ret

;--------------------------------------------------------------
; UpdateOneEnemy
; Purpose : One tick for one awake Goomba or Koopa: removal tests,
;           then the behaviour of its state (walk, flat, shell).
; Inputs  : [bp+4] = address of the enemy record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
UpdateOneEnemy:
        push    bp
        mov     bp, sp
        pusha
        mov     si, [bp+4]
        ; remove it when it is far left of the camera (NASM works out
        ; -(EN_W + EN_REMOVE_MARGIN) = -64 while assembling)
        mov     ax, [si+ENT_X]
        sub     ax, [camera_x]
        cmp     ax, -(EN_W + EN_REMOVE_MARGIN)
        jl      .remove
        ; remove it when it has fallen into a pit
        cmp     word [si+ENT_Y], PIT_Y + EN_H
        jg      .remove
        mov     al, [si+ENT_STATE]
        cmp     al, ES_FLAT
        je      .flat
        cmp     al, ES_SHELL_IDLE
        je      .idle
        cmp     al, ES_SHELL_SLIDE
        je      .slide
        ; walking Goomba or Koopa
        push    si
        call    EntMoveX
        push    si
        call    EntFall
        jmp     .done
        ; squashed Goomba: stays flat until its timer ends
.flat:
        dec     byte [si+ENT_TIMER]
        jnz     .done
        jmp     .remove
        ; Koopa shell standing still: only gravity
.idle:
        push    si
        call    EntFall
        jmp     .done
        ; sliding shell: count down the kick grace, then slide and fall
.slide:
        cmp     byte [si+ENT_TIMER], 0
        je      .slide_move
        dec     byte [si+ENT_TIMER]
.slide_move:
        push    si
        call    EntMoveX
        push    si
        call    EntFall
        jmp     .done
.remove:
        mov     byte [si+ENT_TYPE], ET_NONE
.done:
        popa
        pop     bp
        ret     2

;--------------------------------------------------------------
; EntMoveX
; Purpose : Move one entity sideways by its 8.8 velocity. If a wall
;           is in the way it turns around instead of moving.
; Inputs  : [bp+4] = address of the entity record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
EntMoveX:
        push    bp
        mov     bp, sp
        push    ax
        push    cx
        ; probe 1: is the low part of the body in a wall?
        push    dx
        push    si
        mov     si, [bp+4]
        ; step rule of constants.inc: frac += low byte (carry c),
        ; whole step = (V sar 8) + c
        mov     ax, [si+ENT_VX]
        add     [si+ENT_XF], al         ; carry flag = carry out of frac
        mov     al, ah
        cbw                             ; sign-extend: ax = V sar 8
        adc     ax, 0                   ; add the carry
        mov     cx, ax                  ; cx = whole pixels to move
        or      cx, cx
        jz      .done                   ; sub-pixel speed: nothing this tick
        ; the leading edge is the right side when moving right
        ; where would the leading edge be after the step?
        mov     dx, [si+ENT_X]
        add     dx, cx
        cmp     cx, 0
        jl      .probe
        add     dx, EN_W - 1
.probe:
        ; probe 2: the same for the upper part of the body
        push    dx
        mov     ax, [si+ENT_Y]
        sub     ax, 3                   ; low part of the body
        push    ax
        call    EntSolid
        or      ax, ax
        jnz     .blocked
        push    dx
        mov     ax, [si+ENT_Y]
        sub     ax, 12                  ; upper part of the body
        push    ax
        call    EntSolid
        or      ax, ax
        jnz     .blocked
        ; both probes are free: really move
        add     [si+ENT_X], cx          ; free: move
        jmp     .done
.blocked:
        neg     word [si+ENT_VX]        ; wall: walk the other way
        xor     byte [si+ENT_DIR], 1    ; DIR_LEFT (0) <-> DIR_RIGHT (1)
.done:
        pop     si
        pop     dx
        pop     cx
        pop     ax
        pop     bp
        ret     2

;--------------------------------------------------------------
; EntFall
; Purpose : Gravity for one entity: stay put on solid ground,
;           otherwise speed up downwards and land on the tile.
; Inputs  : [bp+4] = address of the entity record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
EntFall:
        push    bp
        mov     bp, sp
        push    ax
        push    si
        mov     si, [bp+4]
        ; is there solid ground right under the feet?
        mov     ax, [si+ENT_X]
        add     ax, EN_FOOT_L
        push    ax
        push    word [si+ENT_Y]
        call    EntSolid
        or      ax, ax
        jnz     .ground
        ; right foot: the same test
        mov     ax, [si+ENT_X]
        add     ax, EN_FOOT_R
        push    ax
        push    word [si+ENT_Y]
        call    EntSolid
        or      ax, ax
        jnz     .ground
        ; in the air: vy = vy + GRAVITY, never more than MAX_FALL
        ; in the air: speed up downwards
        mov     ax, [si+ENT_VY]
        add     ax, GRAVITY
        cmp     ax, MAX_FALL
        jle     .speed_ok               ; signed compare
        mov     ax, MAX_FALL
.speed_ok:
        mov     [si+ENT_VY], ax
        add     [si+ENT_YF], al         ; carry flag = carry out of frac
        mov     al, ah
        cbw                             ; ax = vy sar 8
        adc     ax, 0
        add     [si+ENT_Y], ax          ; fall by whole pixels
        ; did a foot sink into a solid tile? then land on its top
        ; left foot again, at the new y
        mov     ax, [si+ENT_X]
        add     ax, EN_FOOT_L
        push    ax
        push    word [si+ENT_Y]
        call    EntSolid
        or      ax, ax
        jnz     .land
        ; right foot again
        mov     ax, [si+ENT_X]
        add     ax, EN_FOOT_R
        push    ax
        push    word [si+ENT_Y]
        call    EntSolid
        or      ax, ax
        jnz     .land
        jmp     .done
.land:
        and     word [si+ENT_Y], 0FFF0h  ; round feet y down to a tile top
        mov     word [si+ENT_VY], 0
        mov     byte [si+ENT_YF], 0
        jmp     .done
.ground:
        mov     word [si+ENT_VY], 0
.done:
        pop     si
        pop     ax
        pop     bp
        ret     2

;--------------------------------------------------------------
; EntSolid
; Purpose : Is the world pixel (px, py) inside a solid tile? The
;           left and right edges of the world count as walls; above
;           the map and below it (pits) count as open air.
; Inputs  : [bp+6] = px (word), [bp+4] = py (word)
; Outputs : AX = 1 solid, 0 open
; Changes : AX and flags (all other registers preserved)
;--------------------------------------------------------------
EntSolid:
        push    bp
        mov     bp, sp
        ; left and right of the level are walls
        mov     ax, [bp+6]
        cmp     ax, 0
        jl      .solid                  ; left of the level: wall
        cmp     ax, LEVEL_W_PX
        jge     .solid                  ; right of the level: wall
        ; above and below the map is open air
        mov     ax, [bp+4]
        cmp     ax, 0
        jl      .open
        cmp     ax, VIEW_H
        jge     .open
        ; inside the map: ask GetTile what is there
        push    word [bp+6]
        push    word [bp+4]
        call    GetTile                 ; AL = tile code
        or      al, al
        jz      .open                   ; T_SKY
        cmp     al, T_SOLID_MAX
        ja      .open                   ; coin, flag: not solid
.solid:
        mov     ax, 1
        jmp     .out
.open:
        xor     ax, ax
.out:
        pop     bp
        ret     4

;--------------------------------------------------------------
; EntTouchesHero
; Purpose : Do the hero hitbox and one entity hitbox overlap?
;           Uses Person 2's Overlap with top-left corners.
; Inputs  : [bp+4] = address of the entity record (word)
; Outputs : AX = 1 if they overlap, else 0
; Changes : AX and flags (all other registers preserved)
;--------------------------------------------------------------
EntTouchesHero:
        push    bp
        mov     bp, sp
        push    bx
        push    si
        mov     si, [bp+4]
        call    HeroHeight
        mov     bx, ax                  ; bx = hero height
        ; (sizes such as EN_W - 2*EN_INSET are calculated by NASM)
        ; first box: the hero hitbox (x, top y, width, height)
        mov     ax, [hero_x]
        add     ax, HIT_X_OFF
        push    ax                      ; x1
        mov     ax, [hero_y]
        sub     ax, bx
        push    ax                      ; y1 = top of the hero
        push    HIT_W                   ; (186) push a number: w1
        push    bx                      ; h1
        ; second box: the enemy hitbox (x, top y, width, height)
        mov     ax, [si+ENT_X]
        add     ax, EN_INSET
        push    ax                      ; x2
        mov     ax, [si+ENT_Y]
        sub     ax, EN_H - EN_INSET
        push    ax                      ; y2 = top of the enemy box
        push    EN_W - 2*EN_INSET       ; w2
        push    EN_H - EN_INSET         ; h2
        call    Overlap
        pop     si
        pop     bx
        pop     bp
        ret     2

;--------------------------------------------------------------
; EntTouchesEnt
; Purpose : Do the hitboxes of two entities overlap?
; Inputs  : [bp+6] = record A (word), [bp+4] = record B (word)
; Outputs : AX = 1 if they overlap, else 0
; Changes : AX and flags (all other registers preserved)
;--------------------------------------------------------------
EntTouchesEnt:
        push    bp
        mov     bp, sp
        push    si
        ; first box: the hitbox of record A
        mov     si, [bp+6]
        mov     ax, [si+ENT_X]
        add     ax, EN_INSET
        push    ax
        mov     ax, [si+ENT_Y]
        sub     ax, EN_H - EN_INSET
        push    ax
        push    EN_W - 2*EN_INSET
        push    EN_H - EN_INSET
        ; second box: the hitbox of record B
        mov     si, [bp+4]
        mov     ax, [si+ENT_X]
        add     ax, EN_INSET
        push    ax
        mov     ax, [si+ENT_Y]
        sub     ax, EN_H - EN_INSET
        push    ax
        push    EN_W - 2*EN_INSET
        push    EN_H - EN_INSET
        ; AX = 1 when the two boxes overlap
        call    Overlap
        pop     si
        pop     bp
        ret     4

;--------------------------------------------------------------
; ShellKills
; Purpose : A sliding Koopa shell kills every enemy it touches
;           (the victim is removed) and gives SCORE_SHELL_KILL.
; Inputs  : none (reads ent_table)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ShellKills:
        pusha
        mov     si, ent_table           ; si = the shell being tested
        mov     cx, ENT_MAX
        ; loop 1: look for sliding shells
.shells:
        cmp     byte [si+ENT_TYPE], ET_KOOPA
        jne     .next_shell
        cmp     byte [si+ENT_STATE], ES_SHELL_SLIDE
        jne     .next_shell
        mov     di, ent_table           ; di = possible victim
        mov     dx, ENT_MAX
        ; loop 2: test the shell against every other enemy
.victims:
        cmp     di, si
        je      .next_victim            ; a shell cannot hit itself
        mov     al, [di+ENT_TYPE]
        cmp     al, ET_GOOMBA
        je      .victim_type
        cmp     al, ET_KOOPA
        jne     .next_victim
.victim_type:
        cmp     byte [di+ENT_STATE], ES_WAIT
        je      .next_victim
        cmp     byte [di+ENT_STATE], ES_FLAT
        je      .next_victim
        push    si
        push    di
        call    EntTouchesEnt
        or      ax, ax
        jz      .next_victim
        mov     byte [di+ENT_TYPE], ET_NONE  ; the victim is gone
        push    SCORE_SHELL_KILL
        call    AddScore
.next_victim:
        add     di, ENT_SIZE
        dec     dx
        jnz     .victims
.next_shell:
        add     si, ENT_SIZE
        loop    .shells
        popa
        ret

;--------------------------------------------------------------
; ResolveHeroEnemies
; Purpose : Hero against enemies: stomp, kick, hurt.
;           (Person 2's CountClock counts down the invulnerability.)
; Inputs  : none (reads hero variables and ent_table)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ResolveHeroEnemies:
        pusha
        cmp     byte [game_state], ST_PLAYING
        jne     .done                   ; dying or winning: nothing to do
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: test the hero against every awake enemy
.each:
        mov     al, [si+ENT_TYPE]
        cmp     al, ET_GOOMBA
        je      .check
        cmp     al, ET_KOOPA
        jne     .next
.check:
        cmp     byte [si+ENT_STATE], ES_WAIT
        je      .next
        cmp     byte [si+ENT_STATE], ES_FLAT
        je      .next                   ; flat Goombas are harmless
        push    si
        call    EntTouchesHero
        or      ax, ax
        jz      .next
        push    si
        call    HeroMeetsEnemy
        cmp     byte [game_state], ST_PLAYING
        jne     .done                   ; the hero just died
.next:
        add     si, ENT_SIZE
        loop    .each
.done:
        popa
        ret

;--------------------------------------------------------------
; HeroMeetsEnemy
; Purpose : The hero touches this enemy: kick an idle shell, stomp
;           from above, otherwise get hurt.
; Inputs  : [bp+4] = address of the enemy record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
HeroMeetsEnemy:
        push    bp
        mov     bp, sp
        pusha
        mov     si, [bp+4]
        cmp     byte [si+ENT_STATE], ES_SHELL_IDLE
        je      .kick                   ; any touch kicks a still shell
        ; a stomp: hero moving down, feet in the upper half of the enemy
        cmp     word [hero_vy], 0
        jle     .not_stomp              ; signed: moving up or standing
        mov     ax, [si+ENT_Y]
        sub     ax, EN_STOMP_ZONE
        cmp     [hero_y], ax
        jg      .not_stomp              ; feet too low: a side hit
        push    si
        call    StompEnemy
        jmp     .done
.not_stomp:
        ; a shell that was just kicked cannot hurt yet (kick grace)
        cmp     byte [si+ENT_STATE], ES_SHELL_SLIDE
        jne     .hurt
        cmp     byte [si+ENT_TIMER], 0
        jne     .done
.hurt:
        call    HurtHero
        jmp     .done
.kick:
        push    si
        call    KickShell
.done:
        popa
        pop     bp
        ret     2

;--------------------------------------------------------------
; StompEnemy
; Purpose : The hero lands on an enemy: score from the stomp chain,
;           bounce, and flatten a Goomba or shell a Koopa.
; Inputs  : [bp+4] = address of the enemy record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StompEnemy:
        push    bp
        mov     bp, sp
        pusha
        mov     si, [bp+4]
        ; points from the stomp chain, then the bounce
        call    AwardStomp
        mov     word [hero_vy], STOMP_BOUNCE
        cmp     byte [key_state+SC_SPACE], 1
        jne     .bounce_ok
        mov     word [hero_vy], JUMP_V  ; Space held: bounce higher
.bounce_ok:
        mov     ax, [si+ENT_Y]
        sub     ax, EN_H
        mov     [hero_y], ax            ; stand the feet on the enemy's top
        ; a Goomba is flattened, a Koopa becomes a still shell
        cmp     byte [si+ENT_TYPE], ET_GOOMBA
        jne     .koopa
        mov     byte [si+ENT_STATE], ES_FLAT
        mov     byte [si+ENT_TIMER], FLAT_TICKS
        mov     word [si+ENT_VX], 0
        jmp     .done
.koopa:
        mov     byte [si+ENT_STATE], ES_SHELL_IDLE
        mov     byte [si+ENT_TIMER], 0
        mov     word [si+ENT_VX], 0
.done:
        popa
        pop     bp
        ret     2

;--------------------------------------------------------------
; KickShell
; Purpose : The hero kicks a still shell: +SCORE_KICK, the shell
;           slides away from the hero with a short kick grace.
; Inputs  : [bp+4] = address of the shell record (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
KickShell:
        push    bp
        mov     bp, sp
        pusha
        mov     si, [bp+4]
        push    SCORE_KICK
        call    AddScore
        mov     ax, SHELL_V
        mov     byte [si+ENT_DIR], DIR_RIGHT
        mov     dx, [hero_x]
        cmp     dx, [si+ENT_X]
        jl      .set                    ; hero on the left: slide right
        mov     byte [si+ENT_DIR], DIR_LEFT
        neg     ax                      ; hero on the right: slide left
.set:
        mov     [si+ENT_VX], ax
        mov     byte [si+ENT_STATE], ES_SHELL_SLIDE
        mov     byte [si+ENT_TIMER], KICK_GRACE
        popa
        pop     bp
        ret     2

;--------------------------------------------------------------
; HurtHero
; Purpose : An enemy hurts the hero. Ignored while invulnerable.
;           Super becomes Small with invulnerability; Small dies.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
HurtHero:
        pusha
        cmp     byte [hero_invuln], 0
        jne     .done
        cmp     byte [hero_hp], 2
        jb      .die
        push    1                       ; (186) push a number
        call    SetHealth               ; Super -> Small
        mov     byte [hero_invuln], INVULN_TICKS
        jmp     .done
.die:
        push    0
        call    SetHealth               ; HP 1 -> 0
        mov     byte [gf_death_reason], DEATH_ENEMY
        call    BeginDeath              ; Person 2: DYING, hop and fall
.done:
        popa
        ret

;--------------------------------------------------------------
; AwardStomp
; Purpose : Points for one stomp from the stomp-chain table (more
;           points for every stomp without landing). The 11th
;           stomp (STOMP_ONEUP) gives an extra life instead.
; Inputs  : none (reads and increases stomp_chain)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
AwardStomp:
        pusha
        xor     bx, bx
        mov     bl, [stomp_chain]
        cmp     bl, STOMP_ONEUP
        jae     .oneup
        shl     bx, 1                   ; words are 2 bytes each
        push    word [stomp_points+bx]
        call    AddScore
        jmp     .count
.oneup:
        call    AddLife
.count:
        cmp     byte [stomp_chain], 250
        jae     .done                   ; do not wrap around
        inc     byte [stomp_chain]
.done:
        popa
        ret

;--------------------------------------------------------------
; EntSprite
; Purpose : Choose the sprite of one entity: walk frames switch
;           every 8 ticks (from tick_count), flat Goomba, shell.
; Inputs  : [bp+4] = address of the entity record (word)
; Outputs : AX = address of the sprite data
; Changes : AX and flags (all other registers preserved)
;--------------------------------------------------------------
EntSprite:
        push    bp
        mov     bp, sp
        push    bx
        push    si
        mov     si, [bp+4]
        ; a mushroom has its own sprite
        mov     ax, spr_mushroom
        cmp     byte [si+ENT_TYPE], ET_MUSHROOM
        je      .out
        ; a flat Goomba and the shells have fixed sprites
        mov     bl, [si+ENT_STATE]
        mov     ax, spr_goomba_flat
        cmp     bl, ES_FLAT
        je      .out
        mov     ax, spr_shell
        cmp     bl, ES_SHELL_IDLE
        je      .out
        cmp     bl, ES_SHELL_SLIDE
        je      .out
        ; walking: two frames, switched by bit 3 of tick_count
        mov     bx, [tick_count]
        cmp     byte [si+ENT_TYPE], ET_KOOPA
        je      .koopa
        mov     ax, spr_goomba1
        test    bl, 8                   ; bit 3 flips every 8 ticks
        jz      .out
        mov     ax, spr_goomba2
        jmp     .out
.koopa:
        ; the Koopa uses the same rule with its own frames
        mov     ax, spr_koopa1
        test    bl, 8
        jz      .out
        mov     ax, spr_koopa2
.out:
        pop     si
        pop     bx
        pop     bp
        ret     2

;--------------------------------------------------------------
; DrawEnemies
; Purpose : Draw every awake entity (Goombas, Koopas, shells and
;           mushrooms) with DrawSprite. Sprites face RIGHT, so
;           they are mirrored when the entity looks left.
; Inputs  : none (reads ent_table, camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawEnemies:
        pusha
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: draw each record that is on the screen
.each:
        cmp     byte [si+ENT_TYPE], ET_NONE
        je      .next
        cmp     byte [si+ENT_STATE], ES_WAIT
        je      .next
        ; skip entities that are outside the screen
        mov     ax, [si+ENT_X]
        sub     ax, [camera_x]          ; ax = screen x
        cmp     ax, -EN_W
        jle     .next                   ; completely left of the screen
        cmp     ax, SCREEN_W
        jge     .next                   ; completely right of the screen
        ; DrawSprite(x, y, sprite, flags): x first
        push    ax                      ; x
        mov     ax, [si+ENT_Y]
        sub     ax, EN_H                ; feet y -> top-left y
        push    ax                      ; y
        push    si
        call    EntSprite
        push    ax                      ; sprite address
        ; sprites face right: mirror them when the enemy looks left
        xor     ax, ax
        cmp     byte [si+ENT_DIR], DIR_LEFT
        jne     .flags_ready
        mov     ax, SPR_MIRROR
.flags_ready:
        push    ax                      ; flags
        call    DrawSprite
.next:
        add     si, ENT_SIZE
        loop    .each
        popa
        ret
