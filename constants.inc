; ======================================================================
; constants.inc  -  THE TEAM CONTRACT. Everyone follows this file.
; Only change it after all 3 members agree, then tell the group chat.
; ======================================================================
;
; 1. BUILD
;    nasm mario.asm -o MARIO.COM        (bin is NASM's default format)
;    afd MARIO.COM                      (step through code in AFD)
;    MARIO.COM                          (final test: run it directly)
;    mario.asm starts with:  cpu 186 / org 100h / jmp Start
;    then %include in this order: constants.inc, data.inc, level.inc,
;    spritedata.inc, then the code files, then the Start label.
;    CPU is 186: PUSHA/POPA, SHL AX,4 and PUSH imm are allowed.
;
; 2. CALLING CONVENTION (every procedure, no exceptions)
;    - Parameters are WORDS, pushed left to right (first param first).
;    - Callee uses BP frame and removes its parameters: RET 2*N.
;        push bp / mov bp,sp ... pop bp / ret 2*N
;      Last parameter is at [bp+4], the one before it at [bp+6], etc.
;    - Return value in AX (32-bit value in DX:AX). Flags are not kept.
;    - Callee preserves EVERY register it does not return (push/pop).
;      PUSHA/POPA only in procedures that return nothing in registers.
;    - Direction flag is always clear (CLD). A procedure that uses STD
;      must CLD again before returning.
;    - DS = ES = CS on entry and exit of every procedure. A procedure
;      that loads ES with the frame buffer must restore ES before RET.
;    - Interrupt handlers save and restore every register they touch.
;    - Inputs come through the stack, never through hidden globals.
;
; 3. COORDINATES AND NUMBERS
;    - All coordinates are SIGNED words. Use JL/JG, not JB/JA.
;    - World pixels. y = 16*row, so map row 0 (HUD) is y 0..15 and the
;      ground starts at y 160. There is no vertical scrolling.
;    - hero_x / ENT_X = left edge of the 16 px sprite (world x).
;    - hero_y / ENT_Y = y of the FEET (bottom edge).
;      Top of sprite = y - height (height = 16 Small, 32 Super).
;    - screen_x = world_x - camera_x.
;    - Position = whole-pixel WORD + separate fraction BYTE
;      (hero_x + hero_xf, hero_y + hero_yf).
;    - Velocity = signed 8.8 WORD (high byte whole, low byte fraction).
;    - Move step (same code for x and y, enemies and hero):
;        frac  = frac + (V AND 00FFh)          ; carry out -> c
;        whole = whole + (V SAR 8) + c
;    - Only the whole part is used for drawing, camera and tiles.
;
; 4. MEMORY
;    - Code, data and stack share the COM segment.
;    - Frame buffer segment = CS + 1000h (free segment above the
;      program). Store it in seg_buffer. At start check
;      CS + 1000h + FRAME_PARAS <= word [0002h] (PSP top of memory);
;      if not, print a message and exit.
;    - Video memory segment is VGA_SEG (0A000h).
;    - map_original is never written. map_work is the only copy that
;      changes. ResetMap = REP MOVSB original -> work.
;
; 5. NAMING
;    - Procedures: PascalCase            DrawSprite, GetTile
;    - Local labels inside a procedure: .lowercase   .loop, .done
;    - Variables: lower_snake_case       hero_x, score_lo
;    - Constants (EQU): UPPER_SNAKE_CASE with group prefix
;        T_ tile, C_ colour, SC_ scan code, ST_ game state,
;        ET_ enemy type, ES_ enemy state, ENT_ record offset,
;        SPR_ sprite flag
;    - Commit messages: "Module N: what you did"
;
; 6. LAYOUT (spaces only, no tabs, lines max 80 characters)
;    column 0  : labels and procedure names
;    column 8  : instructions
;    column 16 : operands
;    column 40 : comments (start with ;)
;    Every block of logic gets a human-written comment line above it.
;
; 7. PROCEDURE COMMENT BLOCK (copy this above every procedure)
;    ;--------------------------------------------------------------
;    ; ProcName
;    ; Purpose : what it does, in one or two plain sentences
;    ; Inputs  : [bp+6] = x (word), [bp+4] = y (word)
;    ; Outputs : AX = result (or "none")
;    ; Changes : flags only (all other registers preserved)
;    ;--------------------------------------------------------------
;
; 8. FILE OWNERSHIP (edit only your own files)
;    Person 1: mario.asm, video.inc, tiles.inc, sprites.inc,
;              spritedata.inc, camera.inc, level.inc, README.md
;    Person 2: keyboard.inc, timer.inc, player.inc, collision.inc,
;              gameflow.inc
;    Person 3: enemies.inc, blocks.inc, hud.inc, states.inc
;    Shared (change only by agreement): constants.inc, data.inc
;
; 9. SHARED PROCEDURE SIGNATURES (names and parameters are fixed)
;    PutPixel(x, y, colour)
;    FillRect(x, y, w, h, colour)
;    GetTile(px, py)              -> AL = tile code (world pixels)
;    SetTile(px, py, code)
;    DrawSprite(x, y, addr, flags) x,y = SCREEN top-left, signed
;    Overlap(x1, y1, w1, h1, x2, y2, w2, h2) -> AX = 1 if overlap
;    AddScore(points)             -> clamps to 999999
;    SetHealth(hp)                -> sets hero_hp and hero_form together
;    ResetLevel()   NewGame()   Cleanup()
;
; 10. DEBUG KEYS (must be listed in README)
;    F1 = time_left to 5, F2 = coins to 99, F3 = become Super.
;
; ======================================================================

; ---------- Display and tiles ----------
VGA_SEG         equ 0A000h
SCREEN_W        equ 320
SCREEN_H        equ 200
VIEW_H          equ 192             ; 12 rows x 16, bottom 8 px black
TILE            equ 16
TILE_SHIFT      equ 4
VIEW_COLS       equ 20
MAP_COLS        equ 60
MAP_ROWS        equ 12
MAP_SIZE        equ MAP_COLS*MAP_ROWS
LEVEL_W_PX      equ MAP_COLS*TILE   ; 960
CAM_MAX         equ LEVEL_W_PX-SCREEN_W    ; 640
CAM_FOLLOW_X    equ 160
FRAME_BYTES     equ 64000
FRAME_WORDS     equ 32000
FRAME_PARAS     equ 0FA0h
HUD_H           equ 16
PIT_Y           equ 192             ; top of Mario at/below this = pit
GROUND_Y        equ 160             ; y of top of ground (row 10)
FLAG_COL        equ 57              ; flag pole column
FLAG_ROW_FIRST  equ 2               ; pole occupies rows 2..8
FLAG_ROW_LAST   equ 8

; ---------- Tile codes ----------
T_SKY           equ 0
T_GROUND        equ 1
T_BRICK         equ 2
T_QCOIN         equ 3
T_QMUSH         equ 4
T_EMPTY         equ 5
T_PIPE_TL       equ 6
T_PIPE_TR       equ 7
T_PIPE_BL       equ 8
T_PIPE_BR       equ 9
T_STAIR         equ 10
T_COIN          equ 11
T_FLAG          equ 12
T_SOLID_MAX     equ 10              ; solid = code 1..10

; ---------- Colours (default VGA palette) ----------
C_TRANSPARENT   equ 0               ; never drawn in sprites
C_BLACK         equ 0
C_BLUE          equ 1
C_GREEN         equ 2
C_CYAN          equ 3
C_RED           equ 4
C_BROWN         equ 6
C_GRAY          equ 7
C_DKGRAY        equ 8
C_SKY           equ 9
C_LGREEN        equ 10
C_LRED          equ 12
C_YELLOW        equ 14
C_WHITE         equ 15

; ---------- Sprites (256 bytes per 16x16, row by row, facing RIGHT) ----------
SPR_MIRROR      equ 1               ; flip left-right
SPR_TALL        equ 2               ; 16x32 sprite (512 bytes)
SPR_HALF        equ 4               ; draw every second pixel (blink)

; ---------- Hero ----------
HERO_W          equ 16
HERO_H_SMALL    equ 16
HERO_H_SUPER    equ 32
HIT_W           equ 12              ; hitbox width, centred
HIT_X_OFF       equ 2
HERO_START_X    equ 32
HERO_START_Y    equ GROUND_Y        ; feet y at level start
DIR_LEFT        equ 0
DIR_RIGHT       equ 1
POSE_STAND      equ 0
POSE_RUN        equ 1
POSE_JUMP       equ 2

; ---------- Physics (8.8 signed words, 30 fps) ----------
WALK_ACC        equ 0020h
BRAKE_ACC       equ 0040h           ; opposite key, faster than friction
FRICTION        equ 0010h
MAX_WALK        equ 0180h
MAX_RUN         equ 0280h
GRAVITY         equ 0040h
JUMP_V          equ 0FA80h          ; -5.5
JUMP_CUT        equ 0FE00h          ; -2.0
MAX_FALL        equ 0400h
STOMP_BOUNCE    equ 0FD00h          ; -3.0
GOOMBA_V        equ 0080h
KOOPA_V         equ 00C0h
SHELL_V         equ 0300h
MUSH_V          equ 0100h

; ---------- Timing ----------
TICKS_PER_SEC   equ 30
PIT_DIVISOR     equ 39773           ; 1193182 / 39773 = 30 Hz
BIOS_ACC_ADD    equ 18              ; tick_acc += 18; if >= 30: -30 and
                                    ; chain to old INT 08h, else EOI
INVULN_TICKS    equ 60              ; 2 s
FLAT_TICKS      equ 30              ; flat Goomba 1 s
KICK_GRACE      equ 8
DEATH_TICKS     equ 45              ; 1.5 s
LIFELOST_TICKS  equ 60              ; 2 s
DEATH_HOP       equ 48              ; pixels up before falling

; ---------- Game limits and scoring ----------
START_LIVES     equ 3
MAX_LIVES       equ 99
START_TIME      equ 300
COINS_FOR_LIFE  equ 100
MAX_ENEMIES_ON  equ 8
SCORE_MAX_HI    equ 000Fh           ; 999999 = 000F423Fh
SCORE_MAX_LO    equ 423Fh
SCORE_COIN      equ 200
SCORE_KICK      equ 400
SCORE_SHELL_KILL equ 500
SCORE_MUSHROOM  equ 1000
SCORE_BRICK     equ 50
SCORE_TIME_SEC  equ 50
STOMP_ONEUP     equ 10              ; chain index 10 (11th stomp) = 1-UP

; ---------- Game states ----------
ST_TITLE        equ 0
ST_PLAYING      equ 1
ST_PAUSED       equ 2
ST_DYING        equ 3
ST_LIFELOST     equ 4
ST_WINSEQ       equ 5
ST_LEVELDONE    equ 6
ST_GAMEOVER     equ 7
ST_EXIT         equ 8
ST_COUNT        equ 9

; ---------- Entity table (enemies, shells, mushrooms: one table) ----------
ENT_MAX         equ 16              ; records in the table
ENT_SIZE        equ 16              ; bytes per record
ENT_TYPE        equ 0               ; byte
ENT_STATE       equ 1               ; byte
ENT_X           equ 2               ; word, world x (left edge)
ENT_Y           equ 4               ; word, world y of feet
ENT_VX          equ 6               ; word, signed 8.8
ENT_VY          equ 8               ; word, signed 8.8
ENT_XF          equ 10              ; byte, x fraction
ENT_YF          equ 11              ; byte, y fraction
ENT_DIR         equ 12              ; byte, DIR_LEFT / DIR_RIGHT
ENT_TIMER       equ 13              ; byte, flat / kick grace timer
ENT_SPARE       equ 14              ; word, free for later

ET_NONE         equ 0               ; empty record (also "removed")
ET_GOOMBA       equ 1
ET_KOOPA        equ 2
ET_MUSHROOM     equ 3

ES_WAIT         equ 0               ; placed, not yet activated
ES_WALK         equ 1
ES_FLAT         equ 2               ; Goomba only
ES_SHELL_IDLE   equ 3               ; Koopa only
ES_SHELL_SLIDE  equ 4               ; Koopa only

; ---------- Keyboard scan codes ----------
SC_ESC          equ 01h
SC_ENTER        equ 1Ch
SC_P            equ 19h
SC_SPACE        equ 39h
SC_LSHIFT       equ 2Ah
SC_LEFT         equ 4Bh
SC_RIGHT        equ 4Dh
SC_UP           equ 48h
SC_DOWN         equ 50h
SC_F1           equ 3Bh
SC_F2           equ 3Ch
SC_F3           equ 3Dh
SC_EXTENDED     equ 0E0h            ; ignore this prefix byte
