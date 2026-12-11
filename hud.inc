;======================================================================
; hud.inc  -  MODULE 13: SCORE, HUD AND TEXT  (Muhammad Soban, 25F-0099)
;======================================================================
; Syntax in this file: NAME equ 5 = a constant (no memory used);
; .name: = a LOCAL label (belongs to the procedure above it);
; pusha / popa = (186) save / restore all registers at once;
; times N db 0 = repeat the data N times (N zero bytes).
; ---- numbers private to this module ----
FONT_FIRST      equ 32                  ; first character in the font (space)
FONT_COUNT      equ 59                  ; characters 32..90 (space to Z)
HUD_TEXT_Y      equ 4                   ; 8 px text centred in the 16 px HUD
FLAG_LAST       equ 4                   ; flag_points has entries 0..4

;--------------------------------------------------------------
; AddScore
; Purpose : Add points to the 32-bit score (ADD then ADC) and
;           clamp it to 999999.
; Inputs  : [bp+4] = points (word)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
AddScore:
        push    bp
        mov     bp, sp
        push    ax
        mov     ax, [bp+4]
        add     [score_lo], ax          ; low word, may produce a carry
        adc     word [score_hi], 0      ; add that carry into the high word
        cmp     word [score_hi], SCORE_MAX_HI
        jb      .done
        ja      .clamp
        cmp     word [score_lo], SCORE_MAX_LO
        jbe     .done
.clamp:
        mov     word [score_hi], SCORE_MAX_HI
        mov     word [score_lo], SCORE_MAX_LO
.done:
        pop     ax
        pop     bp
        ret     2

;--------------------------------------------------------------
; AddFlagPoints
; Purpose : Score for the flag pole from the flag-point table.
; Inputs  : [bp+4] = band (word), 0 = lowest hit .. 4 = top
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
AddFlagPoints:
        push    bp
        mov     bp, sp
        push    bx
        mov     bx, [bp+4]
        cmp     bx, FLAG_LAST
        jbe     .in_range
        mov     bx, FLAG_LAST           ; clamp to the top entry
.in_range:
        shl     bx, 1                   ; words are 2 bytes each
        push    word [flag_points+bx]
        call    AddScore
        pop     bx
        pop     bp
        ret     2

;--------------------------------------------------------------
; NumToDigits
; Purpose : Turn a 32-bit number into 'count' decimal digits
;           (ASCII, leading zeros kept) in digit_buf, ending
;           with a 0 byte so DrawText can print it.
; Inputs  : [bp+8] = low word, [bp+6] = high word, [bp+4] = count
;           (count is 1..8)
; Outputs : AX = address of digit_buf
; Changes : AX and flags (all other registers preserved)
;--------------------------------------------------------------
NumToDigits:
        push    bp
        mov     bp, sp
        push    bx
        push    cx
        push    dx
        push    si
        push    di
        ; load the number and point di past the last digit
        mov     ax, [bp+8]
        mov     dx, [bp+6]
        mov     cx, [bp+4]
        mov     bx, 10
        mov     di, digit_buf
        add     di, cx
        mov     byte [di], 0            ; end of the string
        ; loop: peel off one decimal digit per pass (32-bit / 10)
.peel:
        push    ax                      ; keep the low word
        ; step 1: divide the high word
        mov     ax, dx                  ; divide the HIGH word first
        xor     dx, dx
        div     bx                      ; ax = high / 10, dx = remainder
        mov     si, ax                  ; si = new high word
        ; step 2: divide (remainder : low word)
        pop     ax                      ; ax = low word
        div     bx                      ; (remainder:low) / 10 -> ax, dx = digit
        add     dl, '0'
        dec     di
        mov     [di], dl
        mov     dx, si                  ; dx = new high word
        loop    .peel
        ; return the address of the digit string
        mov     ax, digit_buf
        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     bp
        ret     6

;--------------------------------------------------------------
; DrawGlyph
; Purpose : Draw one 8x8 bitmap straight into the frame buffer
;           (bit 7 of each row byte = leftmost pixel; a 0 bit
;           is skipped). Skips it if it does not fit on screen.
; Inputs  : [bp+10] = x, [bp+8] = y, [bp+6] = bitmap address,
;           [bp+4] = colour (all words)
; Outputs : none
; Changes : flags only (ES is loaded and restored)
;--------------------------------------------------------------
DrawGlyph:
        push    bp
        mov     bp, sp
        pusha
        push    es
        ; skip glyphs that do not fit completely on the screen
        mov     ax, [bp+10]
        cmp     ax, 0
        jl      .done
        cmp     ax, SCREEN_W - 8
        jg      .done
        mov     bx, [bp+8]
        cmp     bx, 0
        jl      .done
        cmp     bx, SCREEN_H - 8
        jg      .done
        ; di = y * 320 + x: first byte of the glyph in the buffer
        mov     di, bx
        shl     di, 8                   ; (186) y * 256
        shl     bx, 6                   ; (186) y * 64
        add     di, bx                  ; y * 320
        add     di, ax                  ; + x = offset in the buffer
        ; es = frame buffer, si = bitmap, dl = colour
        mov     es, [seg_buffer]
        mov     si, [bp+6]
        mov     dl, [bp+4]              ; dl = colour
        mov     ch, 8                   ; 8 rows
        ; loop 1: one bitmap row per pass
.row:
        lodsb                           ; al = this row of the bitmap
        mov     cl, 8                   ; 8 pixels per row
        push    di
        ; loop 2: one pixel per pass, leftmost bit first
.pixel:
        shl     al, 1                   ; bit 7 goes into the carry flag
        jnc     .blank
        mov     [es:di], dl
.blank:
        inc     di
        dec     cl
        jnz     .pixel
        pop     di
        add     di, SCREEN_W            ; next screen row
        dec     ch
        jnz     .row
.done:
        pop     es
        popa
        pop     bp
        ret     8

;--------------------------------------------------------------
; DrawText
; Purpose : Draw a zero-terminated string with the 8x8 font, one
;           glyph every 8 pixels. Characters outside space..Z
;           are drawn as a space.
; Inputs  : [bp+10] = x, [bp+8] = y, [bp+6] = string address,
;           [bp+4] = colour (all words)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawText:
        push    bp
        mov     bp, sp
        pusha
        mov     si, [bp+6]
        mov     dx, [bp+10]             ; dx = x of the next glyph
        ; loop: one character per pass until the 0 byte
.char:
        lodsb
        or      al, al
        jz      .done
        sub     al, FONT_FIRST
        cmp     al, FONT_COUNT
        jb      .known
        xor     al, al                  ; unknown character: space glyph
.known:
        xor     ah, ah
        shl     ax, 3                   ; (186) 8 bytes per glyph
        add     ax, font8
        push    dx
        push    word [bp+8]
        push    ax
        push    word [bp+4]
        call    DrawGlyph
        add     dx, 8
        jmp     .char
.done:
        popa
        pop     bp
        ret     8

;--------------------------------------------------------------
; DrawNumber
; Purpose : Draw a 32-bit number as 'count' decimal digits.
; Inputs  : [bp+14] = x, [bp+12] = y, [bp+10] = low word,
;           [bp+8] = high word, [bp+6] = count, [bp+4] = colour
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawNumber:
        push    bp
        mov     bp, sp
        push    ax
        ; make the digit string ...
        push    word [bp+10]
        push    word [bp+8]
        push    word [bp+6]
        call    NumToDigits             ; AX = digit string
        ; ... and draw it as text
        push    word [bp+14]
        push    word [bp+12]
        push    ax
        push    word [bp+4]
        call    DrawText
        pop     ax
        pop     bp
        ret     12

;--------------------------------------------------------------
; DrawCentered
; Purpose : Draw a zero-terminated string centred on the screen.
; Inputs  : [bp+8] = y, [bp+6] = string address, [bp+4] = colour
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawCentered:
        push    bp
        mov     bp, sp
        push    ax
        push    bx
        mov     bx, [bp+6]
        xor     ax, ax
        ; loop: count the characters of the string
.length:
        cmp     byte [bx], 0
        je      .got_length
        inc     bx
        inc     ax
        jmp     .length
.got_length:
        shl     ax, 3                   ; (186) width = length * 8
        neg     ax
        add     ax, SCREEN_W            ; 320 - width
        shr     ax, 1                   ; half of the free space = left edge
        push    ax
        push    word [bp+8]
        push    word [bp+6]
        push    word [bp+4]
        call    DrawText
        pop     bx
        pop     ax
        pop     bp
        ret     6

;--------------------------------------------------------------
; DrawHUD
; Purpose : Draw the HUD in the top 16 pixels: hearts (hero_hp),
;           score, coins, time and lives.
; Inputs  : none (reads the shared score variables)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
DrawHUD:
        pusha
        push    0
        push    0
        push    SCREEN_W
        push    HUD_H
        push    C_BLACK
        call    FillRect                ; black bar behind the HUD
        xor     bx, bx                  ; bx = heart number 0, 1
        ; loop: two heart slots, full while the number is below hero_hp
.heart:
        mov     ax, heart_full
        mov     dx, C_LRED
        xor     cx, cx
        mov     cl, [hero_hp]
        cmp     bx, cx
        jb      .draw_heart
        mov     ax, heart_empty
        mov     dx, C_DKGRAY
.draw_heart:
        mov     cx, bx
        shl     cx, 3                   ; (186) x = heart number * 8
        push    cx
        push    HUD_TEXT_Y
        push    ax
        push    dx
        call    DrawGlyph
        inc     bx
        cmp     bx, 2
        jb      .heart
        ; SCORE label and 6 digits
        push    24
        push    HUD_TEXT_Y
        push    s_score
        push    C_WHITE
        call    DrawText
        push    64
        push    HUD_TEXT_Y
        push    word [score_lo]
        push    word [score_hi]
        push    6
        push    C_YELLOW
        call    DrawNumber
        ; COIN label and 2 digits
        push    120
        push    HUD_TEXT_Y
        push    s_coin
        push    C_WHITE
        call    DrawText
        ; the number of coins in yellow
        xor     ax, ax
        mov     al, [coins]
        push    152
        push    HUD_TEXT_Y
        push    ax
        push    0
        push    2
        push    C_YELLOW
        call    DrawNumber
        ; TIME label and 3 digits
        push    176
        push    HUD_TEXT_Y
        push    s_time
        push    C_WHITE
        call    DrawText
        ; the seconds left in yellow
        push    208
        push    HUD_TEXT_Y
        push    word [time_left]
        push    0
        push    3
        push    C_YELLOW
        call    DrawNumber
        ; LIVES label and 2 digits (up to 99 lives)
        push    240
        push    HUD_TEXT_Y
        push    s_lives
        push    C_WHITE
        call    DrawText
        ; the number of lives in yellow
        xor     ax, ax
        mov     al, [lives]
        push    288
        push    HUD_TEXT_Y
        push    ax
        push    0
        push    2
        push    C_YELLOW
        call    DrawNumber
        popa
        ret

; ---- private data of hud.inc ----
; times 10 db 0 = ten zero bytes (the digits NumToDigits writes)
digit_buf       times 10 db 0
s_score         db 'SCORE', 0
s_coin          db 'COIN', 0
s_time          db 'TIME', 0
s_lives         db 'LIVES', 0
; stomp-chain table: points for stomp number 0, 1, 2, ... 9
stomp_points    dw 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000
; flag-point table: points for pole band 0 (low) .. 4 (top)
flag_points     dw 100, 400, 800, 2000, 5000
; 8x8 hearts, one byte per row, bit 7 = leftmost pixel
heart_full      db 066h, 0FFh, 0FFh, 0FFh, 07Eh, 03Ch, 018h, 000h
heart_empty     db 066h, 099h, 081h, 081h, 042h, 024h, 018h, 000h
; 8x8 font, characters 32 (space) to 90 ('Z'), 8 bytes each

font8           db 000h,000h,000h,000h,000h,000h,000h,000h  ; ' '
                db 010h,010h,010h,010h,010h,000h,010h,000h  ; '!'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '"'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '#'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '$'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '%'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '&'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; quote
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '('
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; ')'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '*'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '+'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; ','
                db 000h,000h,000h,07Ch,000h,000h,000h,000h  ; '-'
                db 000h,000h,000h,000h,000h,030h,030h,000h  ; '.'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '/'
                db 038h,044h,04Ch,054h,064h,044h,038h,000h  ; '0'
                db 010h,030h,010h,010h,010h,010h,038h,000h  ; '1'
                db 038h,044h,004h,008h,010h,020h,07Ch,000h  ; '2'
                db 07Ch,008h,010h,008h,004h,044h,038h,000h  ; '3'
                db 008h,018h,028h,048h,07Ch,008h,008h,000h  ; '4'
                db 07Ch,040h,078h,004h,004h,044h,038h,000h  ; '5'
                db 018h,020h,040h,078h,044h,044h,038h,000h  ; '6'
                db 07Ch,004h,008h,010h,020h,020h,020h,000h  ; '7'
                db 038h,044h,044h,038h,044h,044h,038h,000h  ; '8'
                db 038h,044h,044h,03Ch,004h,008h,030h,000h  ; '9'
                db 000h,030h,030h,000h,030h,030h,000h,000h  ; ':'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; ';'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '<'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '='
                db 020h,010h,008h,004h,008h,010h,020h,000h  ; '>'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '?'
                db 000h,000h,000h,000h,000h,000h,000h,000h  ; '@'
                db 038h,044h,044h,07Ch,044h,044h,044h,000h  ; 'A'
                db 078h,044h,044h,078h,044h,044h,078h,000h  ; 'B'
                db 038h,044h,040h,040h,040h,044h,038h,000h  ; 'C'
                db 078h,044h,044h,044h,044h,044h,078h,000h  ; 'D'
                db 07Ch,040h,040h,078h,040h,040h,07Ch,000h  ; 'E'
                db 07Ch,040h,040h,078h,040h,040h,040h,000h  ; 'F'
                db 038h,044h,040h,05Ch,044h,044h,038h,000h  ; 'G'
                db 044h,044h,044h,07Ch,044h,044h,044h,000h  ; 'H'
                db 038h,010h,010h,010h,010h,010h,038h,000h  ; 'I'
                db 01Ch,008h,008h,008h,008h,048h,030h,000h  ; 'J'
                db 044h,048h,050h,060h,050h,048h,044h,000h  ; 'K'
                db 040h,040h,040h,040h,040h,040h,07Ch,000h  ; 'L'
                db 044h,06Ch,054h,054h,044h,044h,044h,000h  ; 'M'
                db 044h,064h,054h,04Ch,044h,044h,044h,000h  ; 'N'
                db 038h,044h,044h,044h,044h,044h,038h,000h  ; 'O'
                db 078h,044h,044h,078h,040h,040h,040h,000h  ; 'P'
                db 038h,044h,044h,044h,054h,048h,034h,000h  ; 'Q'
                db 078h,044h,044h,078h,050h,048h,044h,000h  ; 'R'
                db 03Ch,040h,040h,038h,004h,004h,078h,000h  ; 'S'
                db 07Ch,010h,010h,010h,010h,010h,010h,000h  ; 'T'
                db 044h,044h,044h,044h,044h,044h,038h,000h  ; 'U'
                db 044h,044h,044h,044h,044h,028h,010h,000h  ; 'V'
                db 044h,044h,044h,054h,054h,06Ch,044h,000h  ; 'W'
                db 044h,044h,028h,010h,028h,044h,044h,000h  ; 'X'
                db 044h,044h,028h,010h,010h,010h,010h,000h  ; 'Y'
                db 07Ch,004h,008h,010h,020h,040h,07Ch,000h  ; 'Z'
