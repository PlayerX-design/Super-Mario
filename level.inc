; ======================================================================
; level.inc  -  Module 3: the level map and the entity start table
;
; map_original: 60 columns x 12 rows, one byte per tile, row by row
; (index = row*60 + column). It is never written; ResetMap copies it
; into map_work (data.inc). Row 0 is the HUD row, the ground is rows 10
; and 11, Mario stands on row 9 (feet y = GROUND_Y = 160).
;
; Level plan (column numbers):
;    8 ? coin  | 12-14 bricks, 15 ? mushroom, 16 ? coin
;   22-23 pipe 2 high | 28-29 pit | 33-34 pipe 3 high
;   36-39 brick platform | 40-42 pit | 45 ? mushroom, 46 ? coin
;   50-53 stairs | 57 flag pole (rows 2-8) on a stair block
; ======================================================================

map_original:
        ; row 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        ; row 1
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        ; row 2
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,12, 0, 0
        ; row 3
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,12, 0, 0
        ; row 4
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,12, 0, 0
        ; row 5
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,11, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,12, 0, 0
        ; row 6
        db      0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 2, 2, 2, 4, 3, 0, 0, 0
        db      0, 0,11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,11,11,11,11
        db      0, 0, 0, 0, 0, 4, 3, 0, 0, 0, 0, 0, 0,10, 0, 0, 0,12, 0, 0
        ; row 7
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0,11,11, 0, 0, 0, 6, 7, 0, 2, 2, 2, 2
        db      11,11,11, 0, 0, 0, 0, 0, 0, 0, 0, 0,10,10, 0, 0, 0,12, 0, 0
        ; row 8
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 9, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,10,10,10, 0, 0, 0,12, 0, 0
        ; row 9
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        db      0, 0, 8, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 9, 0, 0, 0, 0, 0
        db      0, 0, 0, 0, 0, 0, 0, 0, 0, 0,10,10,10,10, 0, 0, 0,10, 0, 0
        ; row 10
        db      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
        db      1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
        db      0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
        ; row 11
        db      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
        db      1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
        db      0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1

; ----------------------------------------------------------------------
; ent_start: the entities at the start of a life, ENT_MAX records of
; ENT_SIZE bytes in the ENT_ layout of constants.inc, so ResetLevel can
; copy the whole table into ent_table with one REP MOVSB.
; x = left edge (world), y = feet, vx = signed 8.8 (negative = left).
; Unused records are zero (ET_NONE).
; ----------------------------------------------------------------------
; enemy type, x, speed
%macro enemy 3
        db      %1,ES_WAIT              ; ENT_TYPE, ENT_STATE
        dw      %2,GROUND_Y             ; ENT_X, ENT_Y (feet)
        dw      -%3,0                   ; ENT_VX (walks left), ENT_VY
        db      0,0                     ; ENT_XF, ENT_YF
        db      DIR_LEFT,0              ; ENT_DIR, ENT_TIMER
        dw      0                       ; ENT_SPARE
%endmacro

ent_start:
        enemy   ET_GOOMBA,304,GOOMBA_V  ; Goomba 1: first stomp
        enemy   ET_GOOMBA,400,GOOMBA_V  ; Goomba 2: near pit 1
        enemy   ET_KOOPA,496,KOOPA_V    ; Koopa 1: before pipe 2
        enemy   ET_KOOPA,704,KOOPA_V    ; Koopa 2: shell for goombas
        enemy   ET_GOOMBA,736,GOOMBA_V  ; Goomba 3: stomp chain
        enemy   ET_GOOMBA,768,GOOMBA_V  ; Goomba 4: stomp chain
        ; fill the rest of the table with empty records
        times   ENT_MAX*ENT_SIZE-($-ent_start) db 0
