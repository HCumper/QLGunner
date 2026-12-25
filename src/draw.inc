* Decode once per palette change. Every run covers two physical scanlines.
sky     ST      repaint-state(A5)
        MOVE.L  back(A5),A0
        MOVE.L  A4,A1
        ADD.L   im_sky(A4),A1
        MOVE.W  #299,D7
skyrow  MOVE.W  #400,D6
skyrun  MOVE.W  (A1)+,D2
        SUB.W   D2,D6
        SUBQ.W  #1,D6
        MOVE.W  (A1)+,D1
        MOVE.W  0(A2,D1.W),D0
        SWAP    D0
        MOVE.W  0(A2,D1.W),D0
skypix  MOVE.L  D0,stride(A0)
        MOVE.L  D0,(A0)+
        DBRA    D2,skypix
        TST.W   D6
        BNE.S   skyrun
        LEA     stride(A0),A0
        DBRA    D7,skyrow
        RTS

paint   BSR     daylight
        BSR     restore
        BSR     weather
        BSR     drawfalls
        LEA     planes(A5),A3
        MOVEQ   #nplanes-1,D7
aplane  TST.W   8(A3)
        BNE.S   hidden
        MOVE.W  (A3),D1
        MOVE.W  2(A3),D2
        MOVE.W  6(A3),D0
        TST.W   16(A3)
        BMI.S   ordinary
        BEQ.S   hidden
        CMP.W   #2*reveal,16(A3)
        BGT.S   hidden
        ADD.W   #im_stealthr-im_jetr,D0
        BRA.S   steady
ordinary
        CMP.W   #raider,18(A3)
        BGE.S   animate
        CMP.W   #bomber,18(A3)
        BLT.S   animate
        BSR     heavyart
        BRA.S   hidden
animate BSR     spin
steady
        BSR     sprite
hidden  LEA     plen(A3),A3
        DBRA    D7,aplane

        MOVEQ   #nguns-1,D7
agun    MOVE.W  D7,D3
        ADD.W   D3,D3
        MOVE.W  gunx(A5,D3.W),D1
        ADD.W   D3,D3                   Longword timer index
        MOVE.W  #guny,D2
        BTST    D7,damage+1(A5)
        BEQ.S   intact
        TST.W   active(A5)
        BMI.S   wrecked
        BSR     repairhud
wrecked
        MOVE.W  #im_ruin,D0
        BTST    #2,ticks+1(A5)
        BEQ     dim
        ADDQ.W  #4,D0
        BRA     dim
intact
* Each segment represents five frames. Show ready only at zero.
        MOVE.L  gunwait(A5,D3.W),D0
        ADDQ.W  #4,D0
        DIVU    #5,D0
        LSL.W   #2,D0
        ADD.W   #im_meter0,D0
        MOVE.W  #542,D2
        BSR     sprite
        MOVE.W  #guny,D2
        MOVEQ   #0,D6
        MOVEQ   #8,D0
        LEA     aimx(A5),A0
        MOVE.W  #reload,D4
        SUB.W   gunwait+2(A5,D3.W),D4
        CMP.W   #12,D4
        BGT.S   tracking
        SUBQ.W  #1,D4
        LSR.W   #2,D4
        ADDQ.W  #1,D4
        MULU    #17,D4
        MOVE.W  D4,D6
        LEA     gunaim-state(A5),A0
        ADD.W   D3,A0
        BRA.S   bearing
tracking
        CMP.W   active(A5),D7
        BNE.S   still
bearing MOVE.W  (A0),D0
        SUB.W   D1,D0
        MOVE.W  D0,D3
        BPL.S   right
        NEG.W   D3
right   MOVE.W  #guny,D4
        SUB.W   2(A0),D4
        BGT.S   angle
        MOVEQ   #1,D4
angle   ADD.W   D4,D3
        MULS    #8,D0
        DIVS    D3,D0
        ADDQ.W  #8,D0
still   ADD.W   D6,D0
        LSL.W   #2,D0
        ADD.W   #im_tube0_0,D0
        BSR     sprite
        MOVE.W  D7,D0
        LSL.W   #2,D0
        ADD.W   #im_gun00,D0
        CMP.W   active(A5),D7
        BNE.S   dim
        ADD.W   #im_gun10-im_gun00,D0
dim     BSR     sprite
        DBRA    D7,agun

        LEA     bombs(A5),A3
        MOVEQ   #nBombs-1,D7
abomb   MOVE.W  (A3),D0
        BEQ.S   nobomb
        BMI.S   blast
        BSR     bombicon
        BRA.S   dropimg
blast   ADD.W   #12,D0
        LSR.W   #1,D0
        LSL.W   #2,D0
        ADD.W   6(A3),D0
dropimg MOVE.W  2(A3),D1
        MOVE.W  4(A3),D2
        BSR     sprite
nobomb  LEA     blen(A3),A3
        DBRA    D7,abomb

        LEA     shots(A5),A3
        MOVEQ   #nshots-1,D7
ashot   MOVE.W  (A3),D0
        BEQ.S   noshot
        MOVE.W  10(A3),D1
        MOVE.W  12(A3),D2
        TST.W   D0
        BMI.S   flash
        MOVE.W  #im_round,D0
        BSR.S   sprite
        MOVE.W  D1,D4
        SUB.W   2(A3),D4
        EXT.L   D4
        DIVS    (A3),D4
        MOVE.W  D2,D5
        SUB.W   #guny,D5
        EXT.L   D5
        DIVS    (A3),D5
        ASR.W   #1,D4
        ASR.W   #1,D5
        SUB.W   D4,D1
        SUB.W   D5,D2
        MOVE.W  #im_ember,D0
        BRA.S   show
flash   ADD.W   #12,D0
        LSR.W   #1,D0
        LSL.W   #2,D0
        ADD.W   14(A3),D0
show    BSR.S   sprite
noshot  LEA     slen(A3),A3
        DBRA    D7,ashot

        BSR     hud
        BSR     strip
        TST.W   page-state(A5)
        BNE     overlay
        TST.W   rest-state(A5)
        BEQ.S   normalhud
        BSR     wavecard
        BRA     arrow
normalhud
        CMP.W   #overwait,endtime(A5)
        BLT.S   cross
        BSR     board
        BRA     arrow
cross
        MOVE.W  #im_sight,D0
        MOVE.W  aimx(A5),D1
        MOVE.W  aimy(A5),D2
        BSR.S   sprite
present BRA     publish

* D0 = asset table offset, D1/D2 = anchor. Clip each span to the
* framebuffer, including aircraft entering the scene and the mouse sight.
sprite  MOVEM.L D1-D7/A0-A1,-(SP)
        MOVE.L  A4,A0
        ADD.L   im_boxes(A4),A0
        ADD.W   D0,A0
        ADD.W   D0,A0
        MOVE.W  (A0)+,D3
        ADD.W   D1,D3
        MOVE.W  (A0)+,D4
        ADD.W   D2,D4
        MOVE.W  (A0)+,D5
        ADD.W   D1,D5
        MOVE.W  (A0),D6
        ADD.W   D2,D6
        BSR     markbox
        MOVE.L  A4,A0
        ADD.L   0(A4,D0.W),A0
span    MOVE.W  (A0)+,D3
        CMP.W   #$7FFF,D3
        BEQ.S   blitend
        ADD.W   D1,D3
        MOVE.W  (A0)+,D4
        ADD.W   D2,D4
        MOVE.W  (A0)+,D5
        MOVE.W  (A0)+,D6
        CMP.W   #im_cloud0,D0
        BLO.S   literal
        MOVE.W  0(A2,D6.W),D6           Clouds use the current sky palette
literal
        CMP.W   #-1,D4
        BLT.S   span
        CMP.W   #599,D4
        BGT.S   span
        CMP.W   #800,D3
        BGE.S   span
        ADD.W   D3,D5
        BLE.S   span
        CMP.W   #800,D5
        BLE.S   leftclip
        MOVE.W  #800,D5
leftclip
        TST.W   D3
        BPL.S   place
        CLR.W   D3
place   SUB.W   D3,D5
        SUBQ.W  #1,D5
        MOVE.W  D4,D7
        BPL.S   positive
        CLR.W   D4
positive
        MULU    #stride,D4
        ADD.W   D3,D3
        LEA     0(A6,D4.L),A1
        ADD.W   D3,A1
        CMP.W   #598,D7
        BHI.S   single
pixel   MOVE.W  D6,stride(A1)
        MOVE.W  D6,(A1)+
        DBRA    D5,pixel
        BRA.S   span
single  MOVE.W  D6,(A1)+
        DBRA    D5,single
        BRA.S   span
blitend MOVEM.L (SP)+,D1-D7/A0-A1
        RTS
