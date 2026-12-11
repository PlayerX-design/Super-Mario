;======================================================================
; blocks.inc  -  MODULE 12: BLOCKS AND ITEMS  (Muhammad Soban, 25F-0099)
;======================================================================
; Syntax in this file: NAME equ 5 = a constant (no memory used);
; .name: = a LOCAL label (belongs to the procedure above it);
; pusha / popa = (186) save / restore all registers at once;
; times N db 0 = repeat the data N times (N zero bytes).
; ---- numbers private to this module (equ = constant, no memory) ----
BLK_BUMP_TICKS  equ 8                   ; how long a block bump lasts
BLK_COIN_TICKS  equ 16                  ; how long the coin pop lasts
BLK_RISE_TICKS  equ 16                  ; mushroom rises 1 px per tick
BLK_COIN_RISE   equ 3                   ; coin pop speed, pixels per tick
DEB_COUNT       equ 4                   ; brick pieces
DEB_SIZE        equ 8                   ; bytes per brick piece record
DEB_ON          equ 0                   ; byte, 1 = piece is flying
DEB_VX          equ 1                   ; byte, signed pixels per tick
DEB_VY          equ 2                   ; byte, signed pixels per tick
DEB_X           equ 4                   ; word, world x
DEB_Y           equ 6                   ; word, world y

;--------------------------------------------------------------
; TriggerBlock
; Purpose : The hero's head hit a tile. Brick: breaks when Super,
;           bumps when Small. "?" coin: gives a coin. "?" mushroom:
;           lets a mushroom out. Empty block: only a bump.
; Inputs  : [bp+6] = px (word), [bp+4] = py (word), any world
;           pixel inside the tile that was hit
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
TriggerBlock:
        push    bp
        mov     bp, sp
        pusha
        ; round the pixel down to the corner of its tile
        mov     ax, [bp+6]
        and     ax, 0FFF0h              ; round down to the tile grid
        mov     [blk_x], ax
        mov     ax, [bp+4]
        and     ax, 0FFF0h
        mov     [blk_y], ax
        ; which kind of block is it?
        push    word [blk_x]
        push    word [blk_y]
        call    GetTile                 ; AL = tile code
        cmp     al, T_BRICK
        je      .brick
        cmp     al, T_QCOIN
        je      .qcoin
        cmp     al, T_QMUSH
        je      .qmush
        cmp     al, T_EMPTY
        je      .bump
        jmp     .done                   ; any other tile: nothing happens
        ; brick: Super Mario breaks it, Small Mario only bumps it
.brick:
        cmp     byte [hero_hp], 2
        jb      .bump
        push    word [blk_x]
        push    word [blk_y]
        push    T_SKY
        call    SetTile
        call    SpawnDebris
        push    SCORE_BRICK
        call    AddScore
        jmp     .done
.qcoin:
        push    word [blk_x]
        push    word [blk_y]
        push    T_EMPTY
        call    SetTile                 ; the "?" becomes an empty block
        call    StartBump
        call    StartCoinPop
        call    AddCoin
        push    SCORE_COIN
        call    AddScore
        jmp     .done
.qmush:
        push    word [blk_x]
        push    word [blk_y]
        push    T_EMPTY
        call    SetTile
        call    StartBump
        call    SpawnMushroom
        jmp     .done
.bump:
        call    StartBump
.done:
        popa
        pop     bp
        ret     4

;--------------------------------------------------------------
; StartBump
; Purpose : Start the little jump of the block at (blk_x, blk_y).
; Inputs  : none (reads blk_x, blk_y)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StartBump:
        push    ax
        mov     ax, [blk_x]
        mov     [bump_x], ax
        mov     ax, [blk_y]
        mov     [bump_y], ax
        mov     byte [bump_timer], BLK_BUMP_TICKS
        pop     ax
        ret

;--------------------------------------------------------------
; StartCoinPop
; Purpose : Start the coin that jumps out of a "?" block.
; Inputs  : none (reads blk_x, blk_y)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
StartCoinPop:
        push    ax
        mov     ax, [blk_x]
        mov     [coin_x], ax
        mov     ax, [blk_y]
        sub     ax, TILE                ; starts one tile above the block
        mov     [coin_y], ax
        mov     byte [coin_timer], BLK_COIN_TICKS
        pop     ax
        ret

;--------------------------------------------------------------
; SpawnDebris
; Purpose : Throw four brick pieces out of the broken block.
; Inputs  : none (reads blk_x, blk_y)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
SpawnDebris:
        pusha
        mov     si, debris
        mov     bx, debris_start
        mov     cx, DEB_COUNT
        ; loop: fill one piece per pass from the start table
        ; (x offset, y offset, vx, vy for each piece)
.piece:
        mov     byte [si+DEB_ON], 1
        ; position = corner of the block + offsets from the table
        mov     ax, [blk_x]
        mov     dl, [bx]
        xor     dh, dh
        add     ax, dx
        mov     [si+DEB_X], ax
        mov     ax, [blk_y]
        mov     dl, [bx+1]
        xor     dh, dh
        add     ax, dx
        mov     [si+DEB_Y], ax
        ; speed from the table
        mov     al, [bx+2]
        mov     [si+DEB_VX], al
        mov     al, [bx+3]
        mov     [si+DEB_VY], al
        add     si, DEB_SIZE
        add     bx, 4
        loop    .piece
        popa
        ret

;--------------------------------------------------------------
; SpawnMushroom
; Purpose : Put a mushroom in a free entity record, hidden at the
;           bottom of the block; it rises out, then walks right.
; Inputs  : none (reads blk_x, blk_y)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
SpawnMushroom:
        pusha
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: look for a free record (ET_NONE)
.search:
        cmp     byte [si+ENT_TYPE], ET_NONE
        je      .found
        add     si, ENT_SIZE
        loop    .search
        jmp     .done                   ; table full: no mushroom
.found:
        mov     byte [si+ENT_TYPE], ET_MUSHROOM
        mov     byte [si+ENT_STATE], ES_WALK
        mov     ax, [blk_x]
        mov     [si+ENT_X], ax
        mov     ax, [blk_y]
        add     ax, TILE                ; feet at the bottom of the block
        mov     [si+ENT_Y], ax
        mov     word [si+ENT_VX], MUSH_V
        mov     word [si+ENT_VY], 0
        mov     byte [si+ENT_XF], 0
        mov     byte [si+ENT_YF], 0
        mov     byte [si+ENT_DIR], DIR_RIGHT
        mov     byte [si+ENT_TIMER], BLK_RISE_TICKS
.done:
        popa
        ret

;--------------------------------------------------------------
; UpdateMushroom
; Purpose : One tick for every mushroom: rise out of the block,
;           then walk and fall like a Goomba. Touching the hero
;           makes him Super and gives SCORE_MUSHROOM.
; Inputs  : none (reads ent_table)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
UpdateMushroom:
        pusha
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: handle each mushroom record
.each:
        cmp     byte [si+ENT_TYPE], ET_MUSHROOM
        jne     .next
        cmp     byte [si+ENT_TIMER], 0
        je      .free
        dec     byte [si+ENT_TIMER]     ; still rising out of the block
        dec     word [si+ENT_Y]
        jmp     .touch
.free:
        push    si
        call    EntMoveX
        push    si
        call    EntFall
        mov     ax, [si+ENT_X]
        sub     ax, [camera_x]
        cmp     ax, -(EN_W + EN_REMOVE_MARGIN)
        jl      .remove                 ; left behind by the camera
        cmp     word [si+ENT_Y], PIT_Y + EN_H
        jg      .remove                 ; fell into a pit
.touch:
        push    si
        call    EntTouchesHero
        or      ax, ax
        jz      .next
        cmp     byte [hero_hp], 2
        jae     .score                  ; already Super: only the points
        push    2
        call    SetHealth
.score:
        push    SCORE_MUSHROOM
        call    AddScore
.remove:
        mov     byte [si+ENT_TYPE], ET_NONE
.next:
        add     si, ENT_SIZE
        loop    .each
        popa
        ret

;--------------------------------------------------------------
; CollectCoins
; Purpose : Pick up every coin tile (T_COIN) that the hero hitbox
;           touches: tile removed, +1 coin, +SCORE_COIN.
; Inputs  : none (reads the hero variables)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
CollectCoins:
        pusha
        ; find the tile rows and columns the hitbox covers
        call    HeroHeight
        mov     bx, [hero_y]
        sub     bx, ax
        and     bx, 0FFF0h              ; bx = first tile row (pixels)
        mov     dx, [hero_y]
        dec     dx
        and     dx, 0FFF0h              ; dx = last tile row (pixels)
        mov     si, [hero_x]
        add     si, HIT_X_OFF
        and     si, 0FFF0h              ; si = first tile column (pixels)
        mov     di, [hero_x]
        add     di, HIT_X_OFF + HIT_W - 1
        and     di, 0FFF0h              ; di = last tile column (pixels)
        ; loop 1: every tile row the hero covers
.rows:
        cmp     bx, 0
        jl      .next_row               ; above the map
        cmp     bx, VIEW_H
        jge     .done                   ; below the map
        mov     cx, si
        ; loop 2: every tile column in this row
.cols:
        cmp     cx, 0
        jl      .next_col
        cmp     cx, LEVEL_W_PX
        jge     .next_col
        ; is this tile a coin?
        push    cx
        push    bx
        call    GetTile                 ; AL = tile code
        cmp     al, T_COIN
        jne     .next_col
        ; take the coin: tile gone, +1 coin, +SCORE_COIN
        push    cx
        push    bx
        push    T_SKY
        call    SetTile                 ; the coin disappears
        call    AddCoin
        push    SCORE_COIN
        call    AddScore
.next_col:
        add     cx, TILE
        cmp     cx, di
        jle     .cols
.next_row:
        add     bx, TILE
        cmp     bx, dx
        jle     .rows
.done:
        popa
        ret

;--------------------------------------------------------------
; AddCoin
; Purpose : One more coin. At COINS_FOR_LIFE coins the counter
;           goes back to 0 and the hero gets an extra life.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
AddCoin:
        inc     byte [coins]
        cmp     byte [coins], COINS_FOR_LIFE
        jb      .done
        mov     byte [coins], 0
        call    AddLife
.done:
        ret

;--------------------------------------------------------------
; AddLife
; Purpose : One more life, never above MAX_LIVES.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
AddLife:
        cmp     byte [lives], MAX_LIVES
        jae     .done
        inc     byte [lives]
.done:
        ret

;--------------------------------------------------------------
; UpdateBlockFX
; Purpose : One tick of the block effects: bump timer, coin pop
;           rising, brick pieces flying with gravity.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
UpdateBlockFX:
        pusha
        cmp     byte [bump_timer], 0
        je      .coin
        dec     byte [bump_timer]
.coin:
        cmp     byte [coin_timer], 0
        je      .pieces
        dec     byte [coin_timer]
        sub     word [coin_y], BLK_COIN_RISE
.pieces:
        mov     si, debris
        mov     cx, DEB_COUNT
        ; loop: move every flying brick piece
.piece:
        cmp     byte [si+DEB_ON], 0
        je      .next
        mov     al, [si+DEB_VX]
        cbw                             ; signed byte -> word
        add     [si+DEB_X], ax
        mov     al, [si+DEB_VY]
        cbw
        add     [si+DEB_Y], ax
        inc     byte [si+DEB_VY]        ; gravity: 1 pixel per tick more
        cmp     word [si+DEB_Y], PIT_Y + TILE
        jle     .next
        mov     byte [si+DEB_ON], 0     ; fell off the bottom
.next:
        add     si, DEB_SIZE
        loop    .piece
        popa
        ret

;--------------------------------------------------------------
; DrawBlockFX
; Purpose : Draw the bump (a block-coloured box that jumps up),
;           the coin pop and the brick pieces with FillRect.
;           (Tile art is not in the contract, so plain boxes.)
; Inputs  : none (reads the effect variables, camera_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawBlockFX:
        pusha
        cmp     byte [bump_timer], 0
        je      .coin
        ; bump: a box raised by the height for this timer value
        mov     al, [bump_timer]
        xor     ah, ah
        mov     bx, ax
        mov     dl, [bump_height+bx]    ; how high the block is now
        xor     dh, dh
        mov     ax, [bump_x]
        sub     ax, [camera_x]
        cmp     ax, 0
        jl      .coin
        cmp     ax, SCREEN_W - TILE
        jg      .coin
        ; FillRect(x, y, width, height, colour)
        push    ax                      ; x
        mov     ax, [bump_y]
        sub     ax, dx
        push    ax                      ; y
        push    TILE                    ; width
        push    TILE                    ; height
        push    C_BROWN
        call    FillRect
.coin:
        cmp     byte [coin_timer], 0
        je      .pieces
        ; coin pop: a small yellow box in the middle of the tile
        mov     ax, [coin_x]
        sub     ax, [camera_x]
        add     ax, 4                   ; centre the coin in the tile
        cmp     ax, 0
        jl      .pieces
        cmp     ax, SCREEN_W - 8
        jg      .pieces
        push    ax
        push    word [coin_y]
        push    8
        push    12
        push    C_YELLOW
        call    FillRect
.pieces:
        mov     si, debris
        mov     cx, DEB_COUNT
        ; loop: draw each flying brick piece as a 6x6 box
.piece:
        cmp     byte [si+DEB_ON], 0
        je      .next
        ; draw only the pieces that are on the screen
        mov     ax, [si+DEB_X]
        sub     ax, [camera_x]
        cmp     ax, 0
        jl      .next
        cmp     ax, SCREEN_W - 6
        jg      .next
        mov     bx, [si+DEB_Y]
        cmp     bx, 0
        jl      .next
        push    ax
        push    bx
        push    6
        push    6
        push    C_BROWN
        call    FillRect
.next:
        add     si, DEB_SIZE
        loop    .piece
        popa
        ret

;--------------------------------------------------------------
; ResetItems
; Purpose : Clear this module's effects (bump, coin pop, brick
;           pieces) and any mushroom, for a new game or a retry.
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ResetItems:
        pusha
        mov     byte [bump_timer], 0
        mov     byte [coin_timer], 0
        mov     si, debris
        mov     cx, DEB_COUNT
        ; loop: switch every brick piece off
.piece:
        mov     byte [si+DEB_ON], 0
        add     si, DEB_SIZE
        loop    .piece
        mov     si, ent_table
        mov     cx, ENT_MAX
        ; loop: remove every mushroom from the entity table
.mush:
        cmp     byte [si+ENT_TYPE], ET_MUSHROOM
        jne     .next
        mov     byte [si+ENT_TYPE], ET_NONE
.next:
        add     si, ENT_SIZE
        loop    .mush
        popa
        ret

; ---- private variables of blocks.inc ----
blk_x           dw 0                    ; tile origin of the block just hit
blk_y           dw 0
bump_x          dw 0                    ; block that is bumping
bump_y          dw 0
bump_timer      db 0                    ; ticks left, 0 = no bump
coin_x          dw 0
coin_y          dw 0
coin_timer      db 0                    ; ticks left, 0 = no coin pop
; height of the bump for each timer value 0..8 (index = timer)
bump_height     db 0, 1, 2, 4, 6, 6, 5, 3, 1
; brick pieces: x offset, y offset, vx, vy (signed bytes)
debris_start    db 0, 0, -2, -8
                db 8, 0, 2, -8
                db 0, 8, -1, -5
                db 8, 8, 1, -5
; one record per brick piece (see DEB_ offsets); times repeats the
; db 0 for every byte of all the records, so they start at zero
debris          times DEB_COUNT*DEB_SIZE db 0
