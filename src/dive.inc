* Pick a working gun while the sky is clear. Approach from the far
* edge so even the two outer guns allow room for the full descent.
pickgun MOVEQ   #0,D1
        MOVEQ   #nguns,D2
        BSR     randrange
        MOVEQ   #nguns-1,D1
trygun  BTST    D0,damage+1(A5)
        BEQ.S   targeted
        ADDQ.W  #1,D0
        AND.W   #nguns-1,D0
        DBRA    D1,trygun
        RTS
targeted
        ADD.W   D0,D0
        MOVE.W  gunx(A5,D0.W),D1
        MOVE.W  D1,divex-state(A5)
        MOVE.W  #raider,vtype-state(A5)
        CMP.W   #400,D1
        BGE.S   chosen
        ADDQ.W  #1,vtype-state(A5)
chosen  RTS

* One monoplane slot flies this attack. At y=334 the bomb leaves
* at y=364 with speed 3. Its 32 air ticks of drift cover 64 pixels.
senddive
        LEA     planes+(2*plen)(A5),A1
        MOVE.W  D0,18(A1)
        CLR.W   8(A1)
        CLR.W   14(A1)
        MOVE.W  #-1,16(A1)
        CLR.L   20(A1)
        MOVE.W  divex-state(A5),D1
        BTST    #0,D0
        BNE.S   divewest
        MOVE.W  #-44,(A1)
        MOVE.W  #4,4(A1)
        SUB.W   #64,D1
        BRA.S   diveplan
divewest
        MOVE.W  #844,(A1)
        MOVE.W  #-4,4(A1)
        ADD.W   #64,D1
diveplan
        MOVE.W  D1,12(A1)

* Signed distance along the flight path indexes height and pitch.
* Keep flying the same curve after release, even if the bomb is shot.
divepath
        MOVE.W  (A1),D0
        SUB.W   divex-state(A5),D0
        MOVE.W  #im_run0_0r,D1
        TST.W   4(A1)
        BPL.S   pathindex
        NEG.W   D0
        ADDQ.W  #4,D1
pathindex
        ADD.W   #240,D0
        CMP.W   #480,D0
        BLS.S   oncurve
        CLR.W   D0                      Level beyond either end
oncurve LSL.W   #2,D0
        LEA     profile(PC),A2
        MOVE.W  0(A2,D0.W),2(A1)
        ADD.W   2(A2,D0.W),D1
        MOVE.W  D1,6(A1)
        RTS
profile
        INCBIN  'dos1_profile'
