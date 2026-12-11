; ======================================================================
; mario.asm  -  Super Mario Engine (EL2003 COAL Semester Project)
; Person 1: Engine and Graphics (Modules 1 to 6)
;
; Module 1  mario.asm      include order, memory check, Start, DOS exit
; Module 2  video.inc      SetVideoMode13, RestoreTextMode, PutPixel,
;                          FillRect, ColourTest
; Module 3  tiles.inc      DrawTile, DrawMap, GetTile, SetTile, ResetMap
;           level.inc      map_original, ent_start
; Module 4  sprites.inc    DrawSprite, SpriteTest
;           spritedata.inc all sprite artwork
; Module 5  video.inc      ClearBuffer, ShowBuffer
; Module 6  camera.inc     ResetCamera, UpdateCamera
;
; Build: nasm mario.asm -o MARIO.COM
;
; Start shows the colour test and the sprite page, then runs the game.
; ======================================================================

cpu 186
org 100h
        jmp     Start

%include "constants.inc"
%include "data.inc"
%include "level.inc"
%include "spritedata.inc"

; Person 1 code files
%include "video.inc"
%include "tiles.inc"
%include "sprites.inc"
%include "camera.inc"

; Person 2 code files
%include "keyboard.inc"
%include "timer.inc"
%include "player.inc"
%include "collision.inc"
%include "gameflow.inc"

; Person 3 code files
%include "enemies.inc"
%include "blocks.inc"
%include "hud.inc"
%include "states.inc"

;--------------------------------------------------------------
; Start
; Purpose : program entry. Reserves the frame buffer, shows the
;           colour test and the sprite page (Enter goes on, Esc
;           leaves), installs the keyboard and timer handlers, then
;           runs the game: RunState (Person 3) once per frame,
;           starting at the Title screen.
; Inputs  : none
; Outputs : none (exits to DOS)
; Changes : everything (it never returns)
;--------------------------------------------------------------
Start:
        ; frame buffer = the free 64 KB block right after our segment
        mov     ax,cs
        add     ax,1000h
        mov     [seg_buffer],ax
        ; word [0002h] of the PSP is the top of our memory, check the room
        add     ax,FRAME_PARAS
        cmp     ax,[0002h]
        ja      .no_memory              ; segments are unsigned

        call    SetVideoMode13

        ; Module 2 test: colour test screen (BIOS keyboard until now)
        call    ColourTest
        call    ShowBuffer
        call    WaitEnter
        cmp     ax,1
        je      .quit_video
        ; Module 4 test: the sprite page
        call    ClearBuffer
        call    SpriteTest
        call    ShowBuffer
        call    WaitEnter
        cmp     ax,1
        je      .quit_video

        ; Modules 7 and 8: our keyboard and timer handlers from now on
        call    InstallKeyboard
        call    InstallTimer
        mov     byte [game_state],ST_TITLE

        ; Module 14: one frame of the current state, again and again.
        ; The Exit state restores everything and returns to DOS.
.frame:
        call    RunState
        jmp     .frame

.quit_video:
        ; left on a test page: our handlers are not installed yet
        call    RestoreTextMode
        mov     ax,4C00h
        int     21h

.no_memory:
        ; not enough memory: message and exit with error code 1
        mov     dx,msg_no_memory
        mov     ah,09h
        int     21h
        mov     ax,4C01h
        int     21h

;--------------------------------------------------------------
; WaitEnter
; Purpose : wait for Enter or Esc with the BIOS keyboard (only
;           before our keyboard handler is installed). Other keys,
;           such as DOSBox screenshots, are ignored.
; Inputs  : none
; Outputs : AX = 0 Enter, 1 Esc
; Changes : AX, flags (all other registers preserved)
;--------------------------------------------------------------
WaitEnter:
.key:
        mov     ah,0
        int     16h
        cmp     ah,SC_ESC
        je      .esc
        cmp     ah,SC_ENTER
        jne     .key
        mov     ax,0
        ret
.esc:
        mov     ax,1
        ret

; ---------- private data of mario.asm ----------
msg_no_memory:
        db      'Not enough memory for the frame buffer.',13,10,'$'
