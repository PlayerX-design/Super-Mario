; ======================================================================
; video.inc  -  Module 2 (video and colours), Module 5 (frame buffer)
;
; Every drawing routine writes into the frame buffer [seg_buffer].
; ShowBuffer copies the finished frame to video memory (VGA_SEG).
; ======================================================================

;--------------------------------------------------------------
; SetVideoMode13
; Purpose : switch to VGA mode 13h (320 x 200, 256 colours)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
SetVideoMode13:
        push    ax
        mov     ax,0013h
        int     10h
        pop     ax
        ret

;--------------------------------------------------------------
; RestoreTextMode
; Purpose : switch back to 80 x 25 text mode (mode 3)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
RestoreTextMode:
        push    ax
        mov     ax,0003h
        int     10h
        pop     ax
        ret

;--------------------------------------------------------------
; PutPixel
; Purpose : draw one pixel into the frame buffer. A pixel outside
;           the screen is not drawn.
; Inputs  : [bp+8] = x (word), [bp+6] = y (word),
;           [bp+4] = colour (word, 0..255)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
PutPixel:
        push    bp
        mov     bp,sp
        push    ax
        push    bx
        push    di
        push    es
        ; skip pixels outside the screen (signed tests)
        mov     ax,[bp+8]               ; ax = x
        mov     bx,[bp+6]               ; bx = y
        cmp     ax,0
        jl      .done
        cmp     ax,SCREEN_W
        jge     .done
        cmp     bx,0
        jl      .done
        cmp     bx,SCREEN_H
        jge     .done
        ; di = y*320 + x = y*256 + y*64 + x
        mov     di,bx
        shl     di,8
        shl     bx,6
        add     di,bx
        add     di,ax
        ; write the colour into the frame buffer
        mov     es,[seg_buffer]
        mov     al,[bp+4]
        mov     [es:di],al
.done:
        pop     es
        pop     di
        pop     bx
        pop     ax
        pop     bp
        ret     6

;--------------------------------------------------------------
; FillRect
; Purpose : fill a rectangle in the frame buffer. The part outside
;           the screen is cut off first, so nothing is written
;           outside the 64000 bytes.
; Inputs  : [bp+12] = x (word), [bp+10] = y (word),
;           [bp+8] = width (word), [bp+6] = height (word),
;           [bp+4] = colour (word). x and y may be negative.
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
FillRect:
        push    bp
        mov     bp,sp
        push    ax
        push    bx
        push    cx
        push    dx
        push    di
        push    es
        mov     ax,[bp+12]              ; ax = x
        mov     bx,[bp+10]              ; bx = y
        mov     cx,[bp+8]               ; cx = width
        mov     dx,[bp+6]               ; dx = height

        ; cut the left side: the width shrinks by the hidden part
        cmp     ax,0
        jge     .left_ok
        add     cx,ax
        mov     ax,0
.left_ok:
        cmp     ax,SCREEN_W
        jge     .done
        ; cut the right side
        mov     di,ax
        add     di,cx                   ; di = right edge
        cmp     di,SCREEN_W
        jle     .right_ok
        mov     cx,SCREEN_W
        sub     cx,ax
.right_ok:
        cmp     cx,0
        jle     .done

        ; cut the top
        cmp     bx,0
        jge     .top_ok
        add     dx,bx
        mov     bx,0
.top_ok:
        cmp     bx,SCREEN_H
        jge     .done
        ; cut the bottom
        mov     di,bx
        add     di,dx                   ; di = bottom edge
        cmp     di,SCREEN_H
        jle     .bottom_ok
        mov     dx,SCREEN_H
        sub     dx,bx
.bottom_ok:
        cmp     dx,0
        jle     .done

        ; di = y*320 + x of the top-left corner
        mov     di,bx
        shl     di,8
        shl     bx,6
        add     di,bx
        add     di,ax
        ; fill row by row with REP STOSB
        mov     es,[seg_buffer]
        mov     al,[bp+4]               ; al = colour
.row:
        push    di
        push    cx
        rep     stosb
        pop     cx
        pop     di
        add     di,SCREEN_W             ; next row
        dec     dx
        jnz     .row
.done:
        pop     es
        pop     di
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        pop     bp
        ret     10

;--------------------------------------------------------------
; ColourTest
; Purpose : colour test screen in the frame buffer: every game
;           colour, the 16 basic colours, all 256 colours with
;           PutPixel, and 4 rectangles over the screen edges that
;           must be cut cleanly
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ColourTest:
        push    ax
        push    bx
        push    cx
        push    dx
        push    si

        ; black background
        push    word 0
        push    word 0
        push    word SCREEN_W
        push    word SCREEN_H
        push    word C_BLACK
        call    FillRect

        ; row 1: every game colour inside a white frame
        mov     si,game_colours
        mov     bx,4                    ; bx = x of the box
.game_box:
        mov     ax,bx
        dec     ax
        push    ax                      ; frame x
        push    word 19
        push    word 24
        push    word 42
        push    word C_WHITE
        call    FillRect
        push    bx                      ; box x
        push    word 20
        push    word 22
        push    word 40
        mov     al,[si]
        mov     ah,0
        push    ax                      ; colour from the table
        call    FillRect
        ; next box
        add     bx,26
        inc     si
        cmp     si,game_colours_end
        jb      .game_box               ; addresses are unsigned

        ; row 2: the 16 basic colours
        mov     bx,8                    ; bx = x
        mov     cx,0                    ; cx = colour
.basic_box:
        push    bx
        push    word 80
        push    word 18
        push    word 24
        push    cx
        call    FillRect
        add     bx,19
        inc     cx
        cmp     cx,16
        jl      .basic_box

        ; row 3: all 256 colours, one pixel each, 8 rows high
        mov     dx,0                    ; dx = pixel row
.pixel_row:
        mov     cx,0                    ; cx = colour = column
.pixel_col:
        mov     ax,cx
        add     ax,32
        push    ax                      ; x
        mov     ax,dx
        add     ax,120
        push    ax                      ; y
        push    cx                      ; colour
        call    PutPixel
        inc     cx
        cmp     cx,256
        jl      .pixel_col
        inc     dx
        cmp     dx,8
        jl      .pixel_row

        ; row 4: rectangles over the left, right, top and bottom edges
        push    word -10
        push    word 150
        push    word 30
        push    word 14
        push    word C_RED
        call    FillRect
        push    word 300
        push    word 150
        push    word 40
        push    word 14
        push    word C_GREEN
        call    FillRect
        push    word 140
        push    word -6
        push    word 40
        push    word 14
        push    word C_YELLOW
        call    FillRect
        push    word 140
        push    word 190
        push    word 40
        push    word 14
        push    word C_LRED
        call    FillRect

        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        ret

;--------------------------------------------------------------
; ClearBuffer
; Purpose : clear the frame buffer with REP STOSW: sky colour for
;           the 192 map rows, black for the bottom 8 rows
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ClearBuffer:
        push    ax
        push    cx
        push    di
        push    es
        mov     es,[seg_buffer]
        mov     di,0
        ; sky: two pixels per word
        mov     ax,C_SKY*257
        mov     cx,VIEW_H*SCREEN_W/2
        rep     stosw
        ; black strip under the map
        mov     ax,0
        mov     cx,(SCREEN_H-VIEW_H)*SCREEN_W/2
        rep     stosw
        pop     es
        pop     di
        pop     cx
        pop     ax
        ret

;--------------------------------------------------------------
; ShowBuffer
; Purpose : copy the whole frame buffer to video memory with one
;           REP MOVSW (32000 words)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ShowBuffer:
        push    ax
        push    cx
        push    si
        push    di
        push    ds
        push    es
        ; source ds:si = frame buffer, destination es:di = video memory
        mov     ax,VGA_SEG
        mov     es,ax
        mov     ax,[seg_buffer]
        mov     ds,ax
        mov     si,0
        mov     di,0
        mov     cx,FRAME_WORDS
        rep     movsw
        pop     es
        pop     ds
        pop     di
        pop     si
        pop     cx
        pop     ax
        ret

; ---------- private data of video.inc ----------
; the colours used by the game, shown by ColourTest
game_colours:
        db      C_SKY,C_BROWN,C_RED,C_GREEN,C_YELLOW,C_BLUE
        db      C_LRED,C_GRAY,C_DKGRAY,C_LGREEN,C_WHITE,C_BLACK
game_colours_end:
