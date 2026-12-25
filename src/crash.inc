* Detached wrecks cannot drop a bomb, block a replacement or score twice.
* Record: age (negative for impact), 16.16 x/y, 8.8 vx/vy, sprite,
* then the last twelve smoke positions, newest first.
damageair
        LEA     falls(A5),A2
        MOVEQ   #nfalls-1,D0
findfall
        TST.W   (A2)
        BEQ.S   struck
        LEA     flen(A2),A2
        DBRA    D0,findfall
        RTS
struck  MOVE.W  #1,(A2)
        MOVE.W  (A1),2(A2)
        CLR.W   4(A2)
        MOVE.W  2(A1),6(A2)
        CLR.W   8(A2)
        MOVE.W  #128,12(A2)
        MOVE.W  18(A1),D0
        TST.W   16(A1)
        BMI.S   falltype
        ADDQ.W  #6,D0                   Stealth variants follow the six lanes
falltype
        LSL.W   #2,D0
        ADD.W   #im_dive0,D0
        MOVE.W  D0,14(A2)
* Start with the actual speed on impact. Reduce horizontal travel near
* the edges so even an outgoing jet usually crashes in view.
        MOVE.W  4(A1),D0
        LSL.W   #8,D0
        MULS    pace(A5),D0
        DIVS    #normal,D0
        MOVE.W  #800,D1
        TST.W   D0
        BPL.S   eastfall
        NEG.W   D0
        MOVE.W  (A1),D1
        BRA.S   limitvx
eastfall
        SUB.W   (A1),D1
limitvx TST.W   D1
        BPL.S   room
        CLR.W   D1
room    MULU    #7,D1
        CMP.W   D1,D0
        BLE.S   headed
        MOVE.W  D1,D0
headed  TST.W   4(A1)
        BPL.S   storevx
        NEG.W   D0
storevx MOVE.W  D0,10(A2)
        LEA     16(A2),A2
        MOVEQ   #11,D0
noash   CLR.L   (A2)+
        DBRA    D0,noash
        RTS

* Wrecks coast under drag and accelerate downwards. Sample the actual
* flight path more often as the wreck accelerates to keep a continuous trail.
diveclock LEA   falls(A5),A0
        MOVEQ   #nfalls-1,D7
fallone TST.W   (A0)
        BEQ.S   fallnext
        BMI.S   fadefall
        CMP.W   #1536,12(A0)
        BGE.S   samplepos
        BTST    #0,1(A0)
        BEQ.S   coast
samplepos
        LEA     flen(A0),A2
        LEA     flen-4(A0),A1
        MOVEQ   #10,D0
history MOVE.L  -(A1),-(A2)
        DBRA    D0,history
        MOVE.W  2(A0),16(A0)
        MOVE.W  6(A0),18(A0)
coast   MOVE.W  10(A0),D0
        MOVE.W  D0,D1
        ADD.W   #16,D1
        ASR.W   #5,D1
        SUB.W   D1,10(A0)
        MULS    #256,D0
        ADD.L   D0,2(A0)
        ADD.W   #48,12(A0)
        MOVE.W  12(A0),D0
        MULS    #256,D0
        ADD.L   D0,6(A0)
        CMP.W   #500,6(A0)
        BLT.S   fadefall
        MOVE.W  #500,6(A0)
        MOVE.W  #-12,(A0)
        MOVE.W  #6000,fxland-state(A5)
        BRA.S   fallnext
fadefall
        ADDQ.W  #1,(A0)
fallnext
        LEA     flen(A0),A0
        DBRA    D7,fallone
        RTS

drawfalls
        LEA     falls(A5),A3
        MOVEQ   #nfalls-1,D7
drawone TST.W   (A3)
        BEQ     nextfall
        MOVEQ   #11,D6
trail   MOVE.W  D6,D0
        LSL.W   #2,D0
        MOVE.W  18(A3,D0.W),D2
        BEQ.S   puffend
        MOVE.W  16(A3,D0.W),D1
        TST.W   (A3)
        BPL.S   puff
        MOVE.W  (A3),D5
        ADD.W   #12,D5
        LSL.W   #2,D5
        ADD.W   D5,D0
        CMP.W   #48,D0
        BGE.S   puffend
puff    ADD.W   #im_smoke0,D0
        BSR     sprite
puffend DBRA    D6,trail
        MOVE.W  2(A3),D1
        MOVE.W  6(A3),D2
        MOVE.W  (A3),D0
        BPL.S   pitch
        ADD.W   #12,D0
        LSR.W   #1,D0
        LSL.W   #2,D0
        ADD.W   #im_boom10,D0
        BRA.S   drawbody
* Each bank contains one sprite per type and direction.
pitch   MOVE.W  10(A3),D5
        BPL.S   slope
        NEG.W   D5
slope   CMP.W   #512,D5
        BGE.S   tilt
        MOVE.W  #512,D5
tilt    MOVE.W  14(A3),D0
        MOVE.W  12(A3),D6
        ADD.W   D6,D6
        CMP.W   D5,D6
        BLT.S   drawbody
        ADD.W   #im_dive12-im_dive0,D0
        ADD.W   D5,D5
        CMP.W   D5,D6
        BLT.S   drawbody
        ADD.W   #im_dive12-im_dive0,D0
        ADD.W   D5,D5
        CMP.W   D5,D6
        BLT.S   drawbody
        ADD.W   #im_dive12-im_dive0,D0
drawbody
        BSR     sprite
nextfall
        LEA     flen(A3),A3
        DBRA    D7,drawone
        RTS
