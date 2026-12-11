; ======================================================================
; data.inc  -  every shared variable is declared HERE, once.
; Names are fixed. Add new shared variables here (tell the group).
; Private variables of one module go at the end of that module's file.
; ======================================================================

; ---------- Video / camera ----------
seg_buffer      dw 0                ; frame buffer segment (CS + 1000h)
camera_x        dw 0                ; world x of left screen edge

; ---------- Hero (position = whole word + fraction byte) ----------
hero_x          dw HERO_START_X
hero_xf         db 0
hero_y          dw HERO_START_Y     ; feet y
hero_yf         db 0
hero_vx         dw 0                ; signed 8.8
hero_vy         dw 0                ; signed 8.8
hero_facing     db DIR_RIGHT
hero_pose       db POSE_STAND
hero_on_ground  db 1
hero_hp         db 1                ; 1 = Small, 2 = Super
hero_form       db 1                ; written ONLY by SetHealth
hero_invuln     db 0                ; ticks left, 0 = vulnerable
stomp_chain     db 0                ; stomps since last landing
hero_jump_held  db 0                ; Space was held last frame

; ---------- Score, lives, clock ----------
score_lo        dw 0
score_hi        dw 0
coins           db 0
lives           db START_LIVES
time_left       dw START_TIME
sec_ticks       db 0                ; 0..29, one second at 30

; ---------- Game state ----------
game_state      db ST_TITLE
state_timer     dw 0                ; countdown used by timed screens
menu_sel        db 0                ; 0 = START, 1 = EXIT

; ---------- Keyboard (Person 2 fills these) ----------
key_state       times 128 db 0      ; 1 = held, indexed by scan code
key_last        db 0                ; last make code, consumer sets to 0
old_int09       dd 0

; ---------- Timer (Person 2 fills these) ----------
tick_count      dw 0                ; +1 every game tick
tick_acc        db 0                ; BIOS chaining accumulator
old_int08       dd 0

; ---------- Collision results (Person 2 fills these) ----------
head_hit        db 0                ; 1 = Mario's head hit a solid tile
head_hit_x      dw 0                ; world pixel inside the tile hit
head_hit_y      dw 0                ; (give them to GetTile / SetTile)

; ---------- Working copies ----------
map_work        times MAP_SIZE db 0 ; changed during play
ent_table       times ENT_MAX*ENT_SIZE db 0
; map_original and ent_start (initial entities) are in level.inc
