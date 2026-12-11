; ======================================================================
; camera.inc  -  Module 6: camera and scrolling
;
; camera_x = world x of the left screen edge.
; screen_x = world_x - camera_x
; ======================================================================

;--------------------------------------------------------------
; ResetCamera
; Purpose : put the camera at the level start (new life, new game)
; Inputs  : none
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
ResetCamera:
        mov     word [camera_x],0
        ret

;--------------------------------------------------------------
; UpdateCamera
; Purpose : the camera rule of Section 5.3, once per frame after
;           Mario has moved:
;           1. screen_x = hero_x - camera_x
;           2. if screen_x > 160: new camera = hero_x - 160
;           3. limit the new camera to CAM_MAX (640)
;           4. the camera never moves back (left)
;           5. left wall: Mario may not be left of the camera
;           6. whole pixels only (the caller passes hero_x)
; Inputs  : [bp+4] = hero_x (word, world, whole pixels)
; Outputs : AX = hero_x after the left wall. If AX is not the
;           input, Mario hit the wall: the caller stores AX in
;           hero_x and sets hero_vx and hero_xf to 0.
; Changes : AX, flags (all other registers preserved)
;--------------------------------------------------------------
UpdateCamera:
        push    bp
        mov     bp,sp
        push    bx
        push    cx
        mov     ax,[bp+4]               ; ax = hero_x

        ; steps 1 and 2: scroll only when Mario is past the middle
        mov     bx,ax
        sub     bx,[camera_x]           ; bx = screen_x
        cmp     bx,CAM_FOLLOW_X
        jle     .left_wall
        mov     cx,ax
        sub     cx,CAM_FOLLOW_X         ; cx = new camera
        ; step 3: stop at the end of the level
        cmp     cx,CAM_MAX
        jle     .limit_ok
        mov     cx,CAM_MAX
.limit_ok:
        ; step 4: never decrease the camera
        cmp     cx,[camera_x]
        jle     .left_wall
        mov     [camera_x],cx

.left_wall:
        ; step 5: Mario stands against the left screen edge
        cmp     ax,[camera_x]
        jge     .done
        mov     ax,[camera_x]
.done:
        pop     cx
        pop     bx
        pop     bp
        ret     2

;--------------------------------------------------------------
; FollowHero
; Purpose : step 8 of a PLAYING frame: UpdateCamera for Mario,
;           and when the left wall pushes him back his
;           horizontal speed becomes 0
; Inputs  : none (reads hero_x)
; Outputs : none
; Changes : flags only (all other registers preserved)
;--------------------------------------------------------------
FollowHero:
        push    ax
        push    word [hero_x]
        call    UpdateCamera
        ; ax = hero_x after the left wall
        cmp     ax,[hero_x]
        je      .done
        mov     [hero_x],ax
        mov     byte [hero_xf],0
        mov     word [hero_vx],0
.done:
        pop     ax
        ret
