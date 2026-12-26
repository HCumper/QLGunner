* Advance missed combat ticks before accepting a new click, so that a
* slow frame cannot backdate a shot. Never replay a button or a key.
frame   MOVE.W  steps-state(A5),-(SP)
        TST.W   page-state(A5)
        BNE.S   menusample
        CMP.W   #1,steps-state(A5)
        BEQ.S   menusample
        MOVEM.L D0-D2/D4,-(SP)
catchup SUBQ.W  #1,steps-state(A5)
        BSR.S   simulate
        ADDQ.W  #1,ticks(A5)
        TST.W   page-state(A5)
        BNE.S   caught
        CMP.W   #1,steps-state(A5)
        BHI.S   catchup
caught  MOVEM.L (SP)+,D0-D2/D4
menusample
        BSR.S   route
        MOVE.W  (SP)+,D0
        BSR     retrywrite
        BSR     titleaudio
        MOVE.W  steps-state(A5),D1
        MOVE.W  #1,steps-state(A5)
        MOVE.W  page-state(A5),D0
        BEQ.S   combat
        CMP.W   #6,D0
        BNE.S   otherpage
        TST.W   namewait-state(A5)
        BPL.S   waitdown
        MOVE.W  #13,namewait-state(A5)
        BRA.S   displaygame
waitdown SUB.W  D1,namewait-state(A5)
        BPL.S   displaygame
        CLR.W   namewait-state(A5)
        BRA.S   displaygame
otherpage
        BTST    #0,D0
        BEQ     paint
        SUBQ.W  #1,D1
        ADD.W   D1,ticks(A5)
        BSR     title
        BRA.S   tick
combat  BSR.S   simulate
        BSR     sound
displaygame
        BSR     paint
tick    ADDQ.W  #1,ticks(A5)
        RTS
simulate
        BSR     update
        CMP.W   #overwait,endtime(A5)
        BEQ     offer
        RTS

* D0 buttons, D1/D2 position and D4 keystroke. Keep the combat aim
* independent of the menu cursor. Consume clicks across page changes.
route   CMP.W   #799,D1
        BHI.S   offscreen
        CMP.W   #599,D2
        BHI.S   offscreen
        MOVE.W  D1,menux-state(A5)
        MOVE.W  D2,menuy-state(A5)
        BRA.S   checkkey
* Keep the last valid cursor position. Consume any mouse transition in
* the border, but still dispatch shortcuts and initials to their page.
offscreen
        MOVE.W  D0,buttons(A5)
checkkey
        CMP.W   #6,page-state(A5)
        BEQ     entername
        AND.W   #$DF,D4
        CMP.W   #77,D4                  M
        BEQ.S   keymute
        CMP.W   #80,D4                  P
        BEQ.S   keypause
        CMP.W   #799,D1
        BHI.S   ignore
        CMP.W   #599,D2
        BHI.S   ignore
        TST.W   page-state(A5)
        BNE.S   inmenu
        CMP.W   #1,D0
        BNE     controls
        CMP.W   buttons(A5),D0
        BEQ     controls
        CMP.W   #554,D2
        BLT     controls
        CMP.W   #610,D1
        BLT     controls
        CMP.W   #666,D1
        BLT.S   keymute
        TST.W   active(A5)
        BPL.S   keypause
        MOVE.W  D0,buttons(A5)
        CMP.W   #overwait,endtime(A5)
        BGE     totitle
        RTS
keymute MOVE.W  D0,buttons(A5)
        BRA     toggle
keypause
        MOVE.W  D0,buttons(A5)
        CMP.W   #2,page-state(A5)
        BEQ     resume
        TST.W   page-state(A5)
        BNE.S   ignore
        TST.W   active(A5)
        BMI.S   ignore
        MOVE.W  #2,page-state(A5)
        BRA     hush
ignore  RTS
inmenu  MOVE.W  buttons(A5),D3
        MOVE.W  D0,buttons(A5)
        CMP.W   D3,D0
        BEQ.S   ignore
        CMP.W   #1,D0
        BNE.S   ignore
        BSR     findbtn
        MOVE.W  hover-state(A5),D0
        BMI.S   ignore
        CMP.W   #3,D0
        BGE.S   action
        MOVE.W  D0,skill-state(A5)
        RTS
action  BEQ.S   startgame
        CMP.W   #4,D0
        BEQ.S   showhelp
        CMP.W   #5,D0
        BEQ.S   toggle
        CMP.W   #6,D0
        BEQ.S   resume
        CMP.W   #7,D0
        BEQ.S   totitle
        CMP.W   #9,D0
        BEQ.S   lists
        CMP.W   #5,page-state(A5)
        BEQ.S   backtitle
        SUBQ.W  #2,page-state(A5)       Back to the page that opened help
        RTS
lists   MOVE.W  #5,page-state(A5)
        RTS
showhelp
        ADDQ.W  #2,page-state(A5)
        RTS
startgame
        CLR.W   page-state(A5)
        CLR.W   ticks(A5)
        MOVE.L  menux-state(A5),aimx(A5)
        BRA     newgame
resume  CLR.W   page-state(A5)
        RTS
totitle BSR     offer
        CMP.W   #6,page-state(A5)
        BEQ.S   hush
backtitle
        MOVE.W  #1,page-state(A5)
        CLR.L   points-state(A5)
        BRA.S   hush
toggle  EORI.W  #1,muted-state(A5)
hush    CLR.L   fxgun-state(A5)
        CLR.W   fxland-state(A5)
        TST.W   qmode-state(A5)
        BEQ.S   hushed
        TST.L   tunech-state(A5)         The title stream flushes on close
        BGT.S   hushed
        TST.W   fxsent-state(A5)
        BNE     flushpcm
hushed
        RTS

* Each entry has the top left, dimensions, sprite and action number.
* Use the same rectangles for painting, hover and click detection.
mainbtn DC.W    166,276,148,44,im_btneasy0,0
        DC.W    326,276,148,44,im_btnnormal0,1
        DC.W    486,276,148,44,im_btnhard0,2
        DC.W    166,330,468,56,im_btnstart0,3
        DC.W    166,398,228,44,im_btnhelp0,4
        DC.W    406,398,228,44,im_btnon0,5
        DC.W    566,2,228,44,im_btnscores0,9
        DC.W    -1
pausebtn DC.W   166,276,468,44,im_btnend0,7
        DC.W    166,330,468,56,im_btnresume0,6
        DC.W    166,398,228,44,im_btnhelp0,4
        DC.W    406,398,228,44,im_btnon0,5
        DC.W    -1
helpbtn DC.W    286,450,228,44,im_btnback0,8
        DC.W    -1
findbtn LEA     mainbtn(PC),A3
        CMP.W   #2,page-state(A5)
        BLT.S   scanbtn
        LEA     pausebtn(PC),A3
        BEQ.S   scanbtn
        LEA     helpbtn(PC),A3
scanbtn MOVE.W  #-1,hover-state(A5)
        MOVE.L  A3,A0
inside  TST.W   (A0)
        BMI.S   scanned
        MOVE.W  menux-state(A5),D1
        SUB.W   (A0),D1
        CMP.W   4(A0),D1
        BHS.S   outside
        MOVE.W  menuy-state(A5),D2
        SUB.W   2(A0),D2
        CMP.W   6(A0),D2
        BHS.S   outside
        MOVE.W  10(A0),hover-state(A5)
scanned RTS
outside LEA     12(A0),A0
        BRA.S   inside

* Fly aircraft behind the lettering, without consuming any wave, score,
* random numbers or combat time. Use the sunset palette and moving clouds.
title   MOVEQ   #25,D0
        BSR     palette
        BSR     restore
        BSR     weather
        MOVE.W  ticks(A5),D1
        ADD.W   D1,D1
        ADD.W   #210,D1
        AND.W   #1023,D1
        SUB.W   #100,D1
        MOVEQ   #0,D7
        MOVE.W  #116,D2
        MOVE.W  #im_jetr,D0
        BSR     spin
        BSR     sprite
        SUB.W   #72,D1
        ADD.W   #42,D2
        BSR     sprite
        SUB.W   #84,D2
        BSR     sprite
        MOVE.W  ticks(A5),D1
        NEG.W   D1
        ADD.W   #836,D1
        AND.W   #1023,D1
        SUB.W   #100,D1
        MOVE.W  #260,D2
        MOVE.W  #im_monol,D0
        BSR     spin
        BSR     sprite
* One sweep every 256 ticks. Each gun follows its left neighbour by
* 32 ticks. The lookup holds offsets into the resting barrel poses.
        MOVE.L  A4,A3
        ADD.L   im_gunsweep(A4),A3
        MOVE.W  ticks(A5),D4
        SUB.W   #48,D4                  Rightmost gun is drawn first
        MOVEQ   #nguns-1,D7
titlegun
        MOVE.W  D7,D3
        ADD.W   D3,D3
        MOVE.W  gunx(A5,D3.W),D1
        MOVE.W  #guny,D2
        AND.W   #255,D4
        MOVEQ   #0,D0
        MOVE.B  0(A3,D4.W),D0
        ADD.W   #im_scan0,D0
        BSR     sprite
        ADD.W   #32,D4
        ADD.W   D3,D3
        MOVE.W  #im_gun00,D0
        ADD.W   D3,D0
        BSR     sprite
        DBRA    D7,titlegun
        MOVEQ   #0,D1
        MOVEQ   #0,D2
        MOVE.W  #im_logo,D0
        BSR     sprite
        MOVE.W  #554,D2
        MOVE.W  #im_footer,D0
        BSR     sprite
        MOVEQ   #18,D2
        MOVE.W  #238,D1
        BSR     levelname
        MOVE.W  #496,D1
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        BSR     gettable
        MOVE.L  (A1),D6
        BSR     longnum
        BRA.S   overlay

* The in-game strip is also usable during the wave countdown.
strip   MOVE.W  #im_speaker0,D0
        TST.W   muted-state(A5)
        BEQ.S   volume
        ADDQ.W  #4,D0
volume  MOVE.W  #616,D1
        MOVE.W  #558,D2
        BSR     sprite
        CMP.W   #overwait,endtime(A5)
        BLT.S   stripend
        MOVE.W  #im_totitle,D0
        MOVE.W  #668,D1
        BSR     sprite
stripend RTS

overlay CMP.W   #6,page-state(A5)
        BEQ     namepanel
        CMP.W   #5,page-state(A5)
        BEQ     allscores
        CMP.W   #2,page-state(A5)
        BLT.S   showbtn
        BGT.S   howto
        MOVE.W  #im_paused,D0
        MOVE.W  #132,D1
        MOVE.W  #138,D2
        BRA.S   panel
howto   MOVE.W  #im_guide,D0
        MOVEQ   #70,D1
        MOVEQ   #62,D2
panel   BSR     sprite
showbtn BSR     findbtn
drawbtn MOVE.W  (A3),D1
        BMI.S   arrow
        MOVE.W  2(A3),D2
        MOVE.W  8(A3),D0
        MOVE.W  10(A3),D3
        CMP.W   skill-state(A5),D3
        BNE.S   soundbtn
        ADDQ.W  #8,D0
        BRA.S   button
soundbtn
        CMP.W   #5,D3
        BNE.S   highlight
        TST.W   muted-state(A5)
        BEQ.S   highlight
        MOVE.W  #im_btnoff0,D0
highlight
        CMP.W   hover-state(A5),D3
        BNE.S   button
        ADDQ.W  #4,D0
button  BSR     sprite
        LEA     12(A3),A3
        BRA.S   drawbtn
arrow   MOVE.W  fileerr-state(A5),D0
        BEQ.S   cursor
        SUBQ.W  #1,D0
        LSL.W   #2,D0
        ADD.W   #im_saveerr,D0
        MOVE.W  #400,D1
        MOVE.W  #576,D2
        BSR     sprite
cursor  MOVE.W  menux-state(A5),D1
        MOVE.W  menuy-state(A5),D2
        MOVE.W  #im_cursor,D0
        BSR     sprite
        BRA     present
