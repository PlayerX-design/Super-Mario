; ======================================================================
; sprites.inc  -  Module 4: sprites
; ======================================================================

;--------------------------------------------------------------
; DrawSprite
; Purpose : draw a sprite (16 wide, 16 or 32 rows) into the frame
;           buffer. Colour 0 is transparent. Every pixel is tested
;           against the four screen edges, so a sprite that is
;           partly outside is cut and memory is never corrupted.
; Inputs  : [bp+10] = x (word, screen left, signed),
;           [bp+8] = y (word, screen top, signed),
;           [bp+6] = addr (word, sprite data),
;           [bp+4] = flags (word): SPR_MIRROR flip left-right,
;                    SPR_TALL 32 rows, SPR_HALF every 2nd pixel
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawSprite:
        push    bp
        mov     bp,sp
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    di
        push    es
        mov     es,[seg_buffer]
        mov     si,[bp+6]               ; si = current sprite row
        mov     dx,[bp+8]               ; dx = screen y of the row
        ; cx = number of rows (16, or 32 for SPR_TALL)
        mov     cx,HERO_H_SMALL
        test    word [bp+4],SPR_TALL
        jz      .row_loop
        mov     cx,HERO_H_SUPER

.row_loop:
        ; skip rows above or below the screen
        cmp     dx,0
        jl      .next_row
        cmp     dx,SCREEN_H
        jge     .next_row
        mov     bx,0                    ; bx = column 0..15
.col_loop:
        ; di = column to read (15 - column when mirrored)
        mov     di,bx
        test    word [bp+4],SPR_MIRROR
        jz      .read
        mov     di,15
        sub     di,bx
.read:
        add     di,si
        mov     al,[di]                 ; al = pixel colour
        cmp     al,C_TRANSPARENT
        je      .next_col
        ; skip pixels left or right of the screen
        mov     di,[bp+10]
        add     di,bx                   ; di = screen x
        cmp     di,0
        jl      .next_col
        cmp     di,SCREEN_W
        jge     .next_col
        ; SPR_HALF: draw only where x + y is even (blink pattern)
        test    word [bp+4],SPR_HALF
        jz      .draw
        push    ax
        mov     ax,di
        add     ax,dx
        test    al,1
        pop     ax                      ; pop keeps the flags
        jnz     .next_col
.draw:
        ; di = y*320 + x
        push    ax
        push    bx
        mov     ax,dx
        shl     ax,8
        mov     bx,dx
        shl     bx,6
        add     ax,bx
        add     di,ax
        pop     bx
        pop     ax
        mov     [es:di],al
.next_col:
        inc     bx
        cmp     bx,HERO_W
        jl      .col_loop
.next_row:
        add     si,HERO_W               ; next row of the data
        inc     dx                      ; next screen row
        dec     cx
        jnz     .row_loop

        pop     es
        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        pop     bp
        ret     8

;--------------------------------------------------------------
; spr x, y, addr, flags   (macro, only for SpriteTest)
; Purpose : push the 4 parameters and call DrawSprite
;--------------------------------------------------------------
%macro spr 4
        push    word %1
        push    word %2
        push    word %3
        push    word %4
        call    DrawSprite
%endmacro

;--------------------------------------------------------------
; SpriteTest
; Purpose : sprite page for the test program: every sprite, the
;           mirrored ones, SPR_HALF, and sprites partly outside
;           the screen on all four sides and in the corners
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
SpriteTest:
        ; row 1: every sprite, facing right
        spr     16,20,spr_mario_stand,0
        spr     40,20,spr_mario_run,0
        spr     64,20,spr_mario_jump,0
        spr     88,20,spr_goomba,0
        spr     112,20,spr_goomba_flat,0
        spr     136,20,spr_koopa,0
        spr     160,20,spr_shell,0
        spr     184,20,spr_mushroom,0
        spr     208,20,spr_coin,0
        spr     232,20,spr_super_stand,SPR_TALL
        spr     256,20,spr_super_run,SPR_TALL
        spr     280,20,spr_super_jump,SPR_TALL

        ; row 2: mirrored (facing left)
        spr     16,70,spr_mario_stand,SPR_MIRROR
        spr     40,70,spr_mario_run,SPR_MIRROR
        spr     64,70,spr_mario_jump,SPR_MIRROR
        spr     88,70,spr_goomba,SPR_MIRROR
        spr     136,70,spr_koopa,SPR_MIRROR
        spr     232,70,spr_super_stand,SPR_TALL+SPR_MIRROR
        spr     256,70,spr_super_run,SPR_TALL+SPR_MIRROR
        spr     280,70,spr_super_jump,SPR_TALL+SPR_MIRROR

        ; row 3: half drawn, the blink of invulnerability
        spr     16,120,spr_mario_stand,SPR_HALF
        spr     40,120,spr_mario_jump,SPR_HALF+SPR_MIRROR
        spr     232,120,spr_super_stand,SPR_TALL+SPR_HALF

        ; partly outside on all four sides and in the four corners
        spr     -8,100,spr_mario_stand,0
        spr     312,100,spr_mario_stand,SPR_MIRROR
        spr     150,-8,spr_mario_run,0
        spr     150,194,spr_mario_run,0
        spr     -8,-8,spr_goomba,0
        spr     312,-8,spr_koopa,0
        spr     -8,194,spr_mushroom,0
        spr     312,194,spr_coin,0
        spr     100,170,spr_super_stand,SPR_TALL
        ret

;--------------------------------------------------------------
; DrawHero
; Purpose : draw Mario into the frame buffer: Small or Super
;           picture for his pose, mirrored when facing left.
;           While invulnerable he is drawn on every second frame
;           only (blink). Not drawn at the end of the win.
; Inputs  : none (reads the hero variables and camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawHero:
        push    ax
        push    bx
        push    cx
        ; hidden at the end of the win sequence
        cmp     byte [gf_hero_hidden],1
        je      .done
        ; blinking: skip every second frame while invulnerable
        cmp     byte [hero_invuln],0
        je      .visible
        test    word [tick_count],1
        jnz     .done
.visible:
        ; x = screen left, y = screen top = feet - height
        mov     ax,[hero_x]
        sub     ax,[camera_x]
        push    ax
        call    HeroHeight
        mov     bx,[hero_y]
        sub     bx,ax
        push    bx
        ; ax = picture: 0 stand, 1 run (every second 8 px), 2 jump
        mov     ax,0
        cmp     byte [hero_pose],POSE_JUMP
        jne     .not_jump
        mov     ax,2
        jmp     .number
.not_jump:
        cmp     byte [hero_pose],POSE_RUN
        jne     .number
        test    word [hero_x],8
        jz      .number
        mov     ax,1
.number:
        ; stand, run and jump follow each other: 256 bytes each (Small)
        shl     ax,8
        mov     bx,spr_mario_stand
        mov     cx,0                    ; cx = sprite flags
        cmp     byte [hero_form],2
        jne     .address
        ; Super: 512 bytes each, drawn with SPR_TALL
        shl     ax,1
        mov     bx,spr_super_stand
        mov     cx,SPR_TALL
.address:
        add     bx,ax
        push    bx                      ; addr
        ; sprites face right: mirror when Mario faces left
        cmp     byte [hero_facing],DIR_LEFT
        jne     .flags
        or      cx,SPR_MIRROR
.flags:
        push    cx                      ; flags
        call    DrawSprite
.done:
        pop     cx
        pop     bx
        pop     ax
        ret
