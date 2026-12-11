; ======================================================================
; tiles.inc  -  Module 3: tiles and the level map
;
; map_original (level.inc) is never written. map_work (data.inc) is
; the copy that changes in play. A tile is at index row*60 + column.
; ======================================================================

;--------------------------------------------------------------
; trect dx, dy, w, h, colour   (macro, only for DrawTile)
; Purpose : FillRect at (tile x + dx, tile y + dy). It reads the
;           tile x and y from the stack frame of DrawTile.
; Changes : AX (DrawTile saves it)
;--------------------------------------------------------------
%macro trect 5
        mov     ax,[bp+8]
        add     ax,%1
        push    ax                      ; x = tile x + dx
        mov     ax,[bp+6]
        add     ax,%2
        push    ax                      ; y = tile y + dy
        push    word %3
        push    word %4
        push    word %5
        call    FillRect
%endmacro

;--------------------------------------------------------------
; DrawTile
; Purpose : draw one 16 x 16 tile into the frame buffer. Sky
;           (T_SKY) is not drawn, ClearBuffer has painted it.
;           A pole tile on row FLAG_ROW_FIRST also gets the ball
;           and the flag.
; Inputs  : [bp+8] = x (word, screen, may be off-screen),
;           [bp+6] = y (word, screen), [bp+4] = code (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawTile:
        push    bp
        mov     bp,sp
        push    ax
        push    bx
        ; jump to the drawing code of this tile (unknown codes: nothing)
        mov     bx,[bp+4]
        cmp     bx,0
        jl      .done
        cmp     bx,T_FLAG
        jg      .done
        shl     bx,1                    ; table of words
        jmp     [.table+bx]

.ground:
        ; brown earth, green grass on top, dark edge right and bottom
        trect   0,0,16,16,C_BROWN
        trect   0,0,16,2,C_GREEN
        trect   15,0,1,16,C_BLACK
        trect   0,15,16,1,C_BLACK
        jmp     .done

.brick:
        ; red brick with four mortar lines
        trect   0,0,16,16,C_RED
        trect   0,3,16,1,C_DKGRAY
        trect   0,7,16,1,C_DKGRAY
        trect   0,11,16,1,C_DKGRAY
        trect   0,15,16,1,C_DKGRAY
        ; joints, shifted in every second course
        trect   7,0,1,3,C_DKGRAY
        trect   3,4,1,3,C_DKGRAY
        trect   11,4,1,3,C_DKGRAY
        trect   7,8,1,3,C_DKGRAY
        trect   3,12,1,3,C_DKGRAY
        trect   11,12,1,3,C_DKGRAY
        jmp     .done

.question:
        ; yellow block with a brown edge and a question mark
        trect   0,0,16,16,C_BROWN
        trect   1,1,14,14,C_YELLOW
        trect   5,3,6,2,C_BROWN
        trect   5,5,2,2,C_BROWN
        trect   9,5,2,2,C_BROWN
        trect   8,7,2,2,C_BROWN
        trect   7,9,2,2,C_BROWN
        trect   7,12,2,2,C_BROWN
        jmp     .done

.empty:
        ; used block: grey with a dark edge
        trect   0,0,16,16,C_BLACK
        trect   1,1,14,14,C_DKGRAY
        trect   1,1,14,1,C_GRAY
        jmp     .done

.pipe_tl:
        ; pipe top, left half: wide rim with a light stripe
        trect   0,0,16,16,C_GREEN
        trect   0,0,16,1,C_BLACK
        trect   0,15,16,1,C_BLACK
        trect   0,0,1,16,C_BLACK
        trect   3,2,3,12,C_LGREEN
        jmp     .done

.pipe_tr:
        ; pipe top, right half
        trect   0,0,16,16,C_GREEN
        trect   0,0,16,1,C_BLACK
        trect   0,15,16,1,C_BLACK
        trect   15,0,1,16,C_BLACK
        jmp     .done

.pipe_bl:
        ; pipe body, left half (2 pixels narrower than the rim)
        trect   2,0,14,16,C_GREEN
        trect   2,0,1,16,C_BLACK
        trect   5,0,3,16,C_LGREEN
        jmp     .done

.pipe_br:
        ; pipe body, right half
        trect   0,0,14,16,C_GREEN
        trect   13,0,1,16,C_BLACK
        jmp     .done

.stair:
        ; grey block, light top-left edge, dark bottom-right edge
        trect   0,0,16,16,C_GRAY
        trect   0,0,16,2,C_WHITE
        trect   0,0,2,16,C_WHITE
        trect   0,14,16,2,C_DKGRAY
        trect   14,0,2,16,C_DKGRAY
        jmp     .done

.coin:
        ; yellow coin with a brown rim
        trect   6,1,4,14,C_BROWN
        trect   5,2,6,12,C_BROWN
        trect   6,3,4,10,C_YELLOW
        trect   7,4,2,8,C_BROWN
        jmp     .done

.flag:
        ; pole in every flag tile
        trect   7,0,2,16,C_GRAY
        trect   7,0,1,16,C_WHITE
        ; the top tile of the pole also gets the ball and the flag
        cmp     word [bp+6],FLAG_ROW_FIRST*TILE
        jne     .done
        trect   5,0,6,5,C_YELLOW
        trect   5,6,2,8,C_LGREEN
        trect   3,7,2,6,C_LGREEN
        trect   1,8,2,4,C_LGREEN

.done:
        pop     bx
        pop     ax
        pop     bp
        ret     6

; jump table, one entry per tile code 0..T_FLAG
.table:
        dw      .done,.ground,.brick,.question,.question,.empty
        dw      .pipe_tl,.pipe_tr,.pipe_bl,.pipe_br
        dw      .stair,.coin,.flag

;--------------------------------------------------------------
; DrawMap
; Purpose : draw the visible part of map_work into the frame
;           buffer. The first column is camera_x / 16 and it starts
;           at screen x = -(camera_x mod 16), so the level scrolls
;           one pixel at a time. 21 columns are drawn (20 + 1
;           partial column).
; Inputs  : none (the camera is the shared variable camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawMap:
        push    bp
        mov     bp,sp
        sub     sp,4                    ; two local words
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    di
        ; [bp-2] = first column, [bp-4] = pixel offset
        mov     ax,[camera_x]
        mov     bx,ax
        shr     ax,TILE_SHIFT           ; camera_x / 16
        and     bx,TILE-1               ; camera_x mod 16
        mov     [bp-2],ax
        mov     [bp-4],bx

        ; si = map row 0..11, di = visible column 0..20
        mov     si,0
.row_loop:
        mov     di,0
.col_loop:
        ; skip columns behind the end of the level
        mov     ax,[bp-2]
        add     ax,di                   ; ax = map column
        cmp     ax,MAP_COLS
        jge     .next_col
        ; dx = map_work[row*60 + column]
        mov     bx,si
        shl     bx,6                    ; row*64
        mov     cx,si
        shl     cx,2                    ; row*4
        sub     bx,cx                   ; row*60
        add     bx,ax
        mov     dl,[map_work+bx]
        mov     dh,0
        ; DrawTile(column*16 - offset, row*16, code)
        mov     ax,di
        shl     ax,TILE_SHIFT
        sub     ax,[bp-4]
        push    ax                      ; x
        mov     ax,si
        shl     ax,TILE_SHIFT
        push    ax                      ; y
        push    dx                      ; code
        call    DrawTile
.next_col:
        inc     di
        cmp     di,VIEW_COLS+1
        jl      .col_loop
        inc     si
        cmp     si,MAP_ROWS
        jl      .row_loop

        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        mov     sp,bp
        pop     bp
        ret

;--------------------------------------------------------------
; GetTile
; Purpose : tile code at a world pixel position. Above or below
;           the map it is T_SKY (a pit stays open), left or right
;           of the level it is T_GROUND (walls at both ends).
; Inputs  : [bp+6] = px (word, world), [bp+4] = py (word, world)
; Outputs : AL = tile code (AH = 0)
; Changes : AX, flags (all other registers preserved)
;--------------------------------------------------------------
GetTile:
        push    bp
        mov     bp,sp
        push    bx
        push    cx
        push    si
        mov     ax,[bp+6]               ; ax = px
        mov     bx,[bp+4]               ; bx = py
        ; above or below the map: sky
        cmp     bx,0
        jl      .sky
        cmp     bx,MAP_ROWS*TILE
        jge     .sky
        ; left or right of the level: wall
        cmp     ax,0
        jl      .wall
        cmp     ax,LEVEL_W_PX
        jge     .wall
        ; bx = row*60 + column
        shr     ax,TILE_SHIFT           ; column
        shr     bx,TILE_SHIFT           ; row
        mov     cx,bx
        shl     bx,6
        shl     cx,2
        sub     bx,cx
        add     bx,ax
        ; based-indexed read from the working map
        mov     si,map_work
        mov     al,[si+bx]
        mov     ah,0
        jmp     .done
.sky:
        mov     ax,T_SKY
        jmp     .done
.wall:
        mov     ax,T_GROUND
.done:
        pop     si
        pop     cx
        pop     bx
        pop     bp
        ret     4

;--------------------------------------------------------------
; SetTile
; Purpose : change the tile at a world pixel position in map_work.
;           A position outside the map is ignored.
; Inputs  : [bp+8] = px (word, world), [bp+6] = py (word, world),
;           [bp+4] = code (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
SetTile:
        push    bp
        mov     bp,sp
        push    ax
        push    bx
        push    cx
        mov     ax,[bp+8]               ; ax = px
        mov     bx,[bp+6]               ; bx = py
        ; ignore positions outside the map
        cmp     bx,0
        jl      .done
        cmp     bx,MAP_ROWS*TILE
        jge     .done
        cmp     ax,0
        jl      .done
        cmp     ax,LEVEL_W_PX
        jge     .done
        ; bx = row*60 + column
        shr     ax,TILE_SHIFT
        shr     bx,TILE_SHIFT
        mov     cx,bx
        shl     bx,6
        shl     cx,2
        sub     bx,cx
        add     bx,ax
        ; write the new code into the working map only
        mov     al,[bp+4]
        mov     [map_work+bx],al
.done:
        pop     cx
        pop     bx
        pop     ax
        pop     bp
        ret     6

;--------------------------------------------------------------
; ResetMap
; Purpose : copy map_original over map_work with one REP MOVSB
;           (new life, new game)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ResetMap:
        push    cx
        push    si
        push    di
        mov     si,map_original
        mov     di,map_work
        mov     cx,MAP_SIZE
        rep     movsb                   ; ds = es = cs
        pop     di
        pop     si
        pop     cx
        ret
