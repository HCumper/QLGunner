* Each bit covers 50 x 8 logical pixels. Two masks per band retain
* both erased and newly drawn regions, including overlapping sprites.
* D3/D4 through D5/D6 inclusive. Preserve D0-D2 and A2 (cloud palette).
markbox TST.W   D5
        BMI.S   boxend
        TST.W   D6
        BMI.S   boxend
        CMP.W   #800,D3
        BGE.S   boxend
        CMP.W   #600,D4
        BGE.S   boxend
        TST.W   D3
        BPL.S   boxleft
        CLR.W   D3
boxleft TST.W   D4
        BPL.S   boxtop
        CLR.W   D4
boxtop  CMP.W   #799,D5
        BLE.S   boxrt
        MOVE.W  #799,D5
boxrt   CMP.W   #599,D6
        BLE.S   boxbot
        MOVE.W  #599,D6
boxbot  AND.L   #$FFFF,D3
        AND.L   #$FFFF,D5
        DIVU    #50,D3
        DIVU    #50,D5
        MOVEQ   #-1,D7
        LSR.W   D3,D7
        ADDQ.W  #1,D5
        MOVEQ   #-1,D3
        LSR.W   D5,D3
        EOR.W   D3,D7
        LSR.W   #3,D4
        LSR.W   #3,D6
        SUB.W   D4,D6
        ADD.W   D4,D4
        LEA     touched-state(A5),A0
        ADD.W   D4,A0
boxrow  OR.W    D7,(A0)+
        DBRA    D6,boxrow
boxend  RTS

* Restore only last frame's tiles from the cached landscape. A palette
* change invalidates everything, even pixels outside the sprite bounds.
restore LEA     touched-state(A5),A0
        LEA     erased-state(A5),A1
        MOVEQ   #74,D7
        TST.B   repaint-state(A5)
        BEQ.S   partrows
        CLR.B   repaint-state(A5)
allrows MOVE.W  #-1,(A1)+
        CLR.W   (A0)+
        DBRA    D7,allrows
        BRA.S   restorebuf
partrows MOVE.W  (A0),(A1)+
        CLR.W   (A0)+
        DBRA    D7,partrows
restorebuf
        MOVEQ   #0,D7
eraserow  MOVE.W  D7,D6
        LSR.W   #3,D6
        ADD.W   D6,D6
        LEA     erased-state(A5),A0
        MOVE.W  0(A0,D6.W),D6
        BEQ.S   oldnext
        MOVE.W  D7,D0
        MULU    #stride,D0
        MOVE.L  back(A5),A0
        ADD.L   D0,A0
        LEA     0(A6,D0.L),A1
        BSR.S   widecopy
oldnext ADDQ.W  #1,D7
        CMP.W   #600,D7
        BLO.S   eraserow
        RTS

* Select the same logical row as the mouse mapping. No video reads.
publish MOVE.L  display(A5),A1
        MOVEQ   #0,D7
outrow  MOVE.W  D7,D2
        BSR     maprow
        MOVE.W  D2,D1
        LSR.W   #3,D1
        ADD.W   D1,D1
        LEA     erased-state(A5),A0
        MOVE.W  0(A0,D1.W),D6
        LEA     touched-state(A5),A0
        OR.W    0(A0,D1.W),D6
        BEQ.S   outnext
        MULU    #stride,D2
        LEA     0(A6,D2.L),A0
        MOVE.L  A1,-(SP)
        CMP.W   #512,outw-state(A5)
        BEQ.S   smallrow
        BSR.S   widecopy
        BRA.S   rowdone
smallrow
        BSR.S   narrow
rowdone MOVE.L  (SP)+,A1
outnext ADD.W   rowbytes-state(A5),A1
        ADDQ.W  #1,D7
        CMP.W   outh-state(A5),D7
        BLO.S   outrow
        RTS

* Stop as soon as the last dirty tile on this row has been copied.
widecopy
        ADD.W   D6,D6
        BCS.S   wideput
        LEA     100(A0),A0
        LEA     100(A1),A1
        BRA.S   widecopy
wideput MOVEM.L (A0)+,D0-D5/A2-A3
        MOVEM.L D0-D5/A2-A3,(A1)
        MOVEM.L (A0)+,D0-D5/A2-A3
        MOVEM.L D0-D5/A2-A3,32(A1)
        MOVEM.L (A0)+,D0-D5/A2-A3
        MOVEM.L D0-D5/A2-A3,64(A1)
        MOVE.L  (A0)+,96(A1)
        LEA     100(A1),A1
        TST.W   D6
        BNE.S   widecopy
        RTS

* 50 logical pixels map exactly to 32. Offsets = 2*floor(i*50/32).
narrow  ADD.W   D6,D6
        BCS.S   smallput
        LEA     100(A0),A0
        LEA     64(A1),A1
        BRA.S   narrow
smallput
        MOVE.W  0(A0),(A1)+
        MOVE.W  2(A0),(A1)+
        MOVE.W  6(A0),(A1)+
        MOVE.W  8(A0),(A1)+
        MOVE.W  12(A0),(A1)+
        MOVE.W  14(A0),(A1)+
        MOVE.W  18(A0),(A1)+
        MOVE.W  20(A0),(A1)+
        MOVE.W  24(A0),(A1)+
        MOVE.W  28(A0),(A1)+
        MOVE.W  30(A0),(A1)+
        MOVE.W  34(A0),(A1)+
        MOVE.W  36(A0),(A1)+
        MOVE.W  40(A0),(A1)+
        MOVE.W  42(A0),(A1)+
        MOVE.W  46(A0),(A1)+
        MOVE.W  50(A0),(A1)+
        MOVE.W  52(A0),(A1)+
        MOVE.W  56(A0),(A1)+
        MOVE.W  58(A0),(A1)+
        MOVE.W  62(A0),(A1)+
        MOVE.W  64(A0),(A1)+
        MOVE.W  68(A0),(A1)+
        MOVE.W  70(A0),(A1)+
        MOVE.W  74(A0),(A1)+
        MOVE.W  78(A0),(A1)+
        MOVE.W  80(A0),(A1)+
        MOVE.W  84(A0),(A1)+
        MOVE.W  86(A0),(A1)+
        MOVE.W  90(A0),(A1)+
        MOVE.W  92(A0),(A1)+
        MOVE.W  96(A0),(A1)+
        LEA     100(A0),A0
        TST.W   D6
        BNE     narrow
        RTS
