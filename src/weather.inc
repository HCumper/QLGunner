* Stagger the four animation phases across aircraft.
spin    MOVE.W  ticks(A5),D3
        LSR.W   #1,D3
        ADD.W   D7,D3
        AND.W   #3,D3
        LSL.W   #3,D3
        ADD.W   D3,D0
        RTS

* A wave lasts one time of day. Blend to the next in 25 steps
* during the countdown, rebuilding the cached backdrop only on changes.
daylight
        MOVE.W  wave-state(A5),D0
        SUBQ.W  #1,D0
        AND.W   #3,D0
        MULU    #25,D0
        TST.W   rest-state(A5)
        BEQ.S   palette
        MOVEQ   #0,D1
        MOVE.W  #wavegap,D1
        SUB.W   rest-state(A5),D1
        DIVU    #wavegap/25,D1
        ADD.W   D1,D0
palette CMP.W   light-state(A5),D0
        BEQ.S   cached
        MOVE.W  D0,light-state(A5)
        MULU    #palbytes,D0
        MOVE.L  A4,A2
        ADD.L   im_palette(A4),A2
        ADD.L   D0,A2
        MOVE.L  A2,palptr-state(A5)
        BRA     sky
cached  RTS

* Two layers wrap beyond both sides of the playfield.
weather MOVE.L  palptr-state(A5),A2
        LEA     banks(PC),A0
        MOVEQ   #5,D7
drift   MOVE.W  ticks(A5),D1
        MOVE.W  (A0)+,D3
        LSR.W   D3,D1
        ADD.W   (A0)+,D1
        AND.W   #1023,D1
        SUB.W   #208,D1
        MOVE.W  (A0)+,D2
        MOVE.W  (A0)+,D0
        BSR     sprite
        DBRA    D7,drift
        CMP.W   #75,light-state(A5)
        BNE.S   cached
        MOVE.L  A4,A2
        ADD.L   im_sweep(A4),A2
        MOVE.W  ticks(A5),D0
        LSR.W   #1,D0
        AND.W   #255,D0
        ADD.W   D0,D0
        MOVE.W  0(A2,D0.W),D3
        MOVE.W  #170,D1
        BSR.S   beam
        MOVE.W  ticks(A5),D0
        LSR.W   #2,D0
        ADD.W   #60,D0
        AND.W   #255,D0
        ADD.W   D0,D0
        MOVE.W  0(A2,D0.W),D3
        NEG.W   D3
        MOVE.W  #630,D1
        BRA.S   beam
banks   DC.W    2,144,78,im_cloud0,2,496,106,im_cloud2
        DC.W    2,867,64,im_cloud1,1,28,204,im_cloud2
        DC.W    1,355,170,im_cloud1,1,771,224,im_cloud0

* The cone rises 204 double rows. Centre is 24.8 fixed point.
* Half-width grows from 4 to 54. Sweep limits keep both edges inside.
* Blend two native pixels together with pale blue light.
beam    MOVEQ   #0,D4
        MOVE.W  D1,D4
        LSL.L   #8,D4
        EXT.L   D3
        MOVE.L  A6,A0
        ADD.L   #458*stride,A0
        MOVEQ   #0,D7
beamrow MOVE.L  D4,D0
        LSR.L   #8,D0
        AND.W   #-2,D0
        MOVE.W  D7,D5
        LSR.W   #3,D5
        ADDQ.W  #2,D5
        ADD.W   D5,D5
        SUB.W   D5,D0
* Mark the cone's actual width on this pair of scanlines.
        MOVEM.L D3-D7/A0-A1,-(SP)
        MOVE.W  D0,D3
        MOVE.W  #458,D4
        SUB.W   D7,D4
        SUB.W   D7,D4
        ADD.W   D5,D5
        ADD.W   D0,D5
        SUBQ.W  #1,D5
        MOVE.W  D4,D6
        BSR.S   markbox
        MOVEM.L (SP)+,D3-D7/A0-A1
        ADD.W   D0,D0
        LEA     0(A0,D0.W),A1
        SUBQ.W  #1,D5
shine   MOVE.L  (A1),D6
        LSR.L   #1,D6
        AND.L   raymask-state(A5),D6
        ADD.L   rayadd-state(A5),D6
        MOVE.L  D6,stride(A1)
        MOVE.L  D6,(A1)+
        DBRA    D5,shine
        ADD.L   D3,D4
        SUB.L   #stride*2,A0
        ADDQ.W  #1,D7
        CMP.W   #204,D7
        BLT     beamrow
        MOVE.W  #im_lamp,D0
        MOVE.W  #460,D2
        BRA     sprite
