* One three-plane V on waves 2, 5, 8, ... . The template is an index
* into the normal six aircraft, alternating directions on each outing.
nextflight
        MOVE.W  #-1,vtype-state(A5)
        MOVEQ   #0,D0
        MOVE.W  wave-state(A5),D0
        DIVU    #3,D0
        SWAP    D0
        CMP.W   #2,D0
        BEQ.S   heavywave
        CMP.W   #1,D0
        BNE     pickgun
        CLR.W   D0
        SWAP    D0
        DIVU    #6,D0
        SWAP    D0
        ADD.W   D0,D0
        LEA     vplanes(PC),A0
        MOVE.W  0(A0,D0.W),vtype-state(A5)
nov     RTS
* Current wave 2, 5, 8 ... announces a bomber on the following wave.
heavywave
        SWAP    D0
        AND.W   #1,D0
        ADDQ.W  #bomber,D0
        MOVE.W  D0,vtype-state(A5)
        RTS
vplanes DC.W    2,1,4,3,0,5

* Restore the lane's original type, facing and speed on its next pass.
* The base altitude at +10 stays with the lane throughout.
homeplane
        MOVEQ   #nplanes-1,D0
        SUB.W   D7,D0
        MOVE.W  D0,18(A1)
        MULU    #12,D0
        LEA     formation(PC),A2
        MOVE.L  4(A2,D0.W),4(A1)
        RTS

* Use three existing wave members. All use the same signed speed and
* start with zero fractional carry, so they hold station as pace changes.
launchv MOVE.W  vtype-state(A5),D0
        BMI.S   nov
        CMP.W   #raider,D0
        BGE     senddive
        CMP.W   #bomber,D0
        BGE.S   sendheavy
        LEA     formation(PC),A2
        MULU    #12,D0
        ADD.L   D0,A2
        LEA     planes(A5),A1
        MOVE.W  #124,D4
        CMP.W   #2,vtype-state(A5)
        BLT.S   vside
        LEA     2*plen(A1),A1
        MOVE.W  #238,D4
        CMP.W   #4,vtype-state(A5)
        BLT.S   vside
        LEA     plen(A1),A1
        MOVE.W  #354,D4
vside   MOVE.W  #-42,D3
        MOVEQ   #-72,D6
        TST.W   4(A2)
        BPL.S   leader
        MOVE.W  #842,D3
        MOVEQ   #72,D6
leader  BSR.S   member
        ADD.W   D6,D3
        SUB.W   #44,D4
        BSR.S   member
        ADD.W   #88,D4
member  MOVE.W  D3,(A1)
        MOVE.W  D4,2(A1)
        MOVE.L  4(A2),4(A1)
        CLR.W   8(A1)
        MOVE.W  #-1,16(A1)
        MOVE.W  vtype-state(A5),18(A1)
        BSR     plan                    Each gets its own random drop point
        LEA     plen(A1),A1
        RTS
