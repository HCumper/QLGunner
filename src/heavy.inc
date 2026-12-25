* Replace a monoplane with a single bomber. Leave room for all five
* releases and their drift even at the far end of the random run.
sendheavy
        LEA     planes+(2*plen)(A5),A1
        MOVE.W  D0,18(A1)
        MOVE.W  #208,2(A1)
        CLR.W   8(A1)
        CLR.W   14(A1)
        MOVE.W  #-1,16(A1)
        MOVE.W  #1,20(A1)
        MOVE.W  #stick,22(A1)
        BTST    #0,D0
        BNE.S   heavywest
        MOVE.W  #-74,(A1)
        MOVE.W  #3,4(A1)
        MOVE.W  #im_heavyr,6(A1)
        MOVE.W  #170,D1
        MOVE.W  #520,D2
        BRA     choose
heavywest
        MOVE.W  #874,(A1)
        MOVE.W  #-3,4(A1)
        MOVE.W  #im_heavyl,6(A1)
        MOVE.W  #281,D1
        MOVE.W  #631,D2
        BRA     choose

* Called only after allocation. The next release is spaced by distance
* so the flight and bomb stick stay in step as the game accelerates.
nextbomb
        ADDQ.W  #8,4(A0)                Clear the deeper fuselage
        SUBQ.W  #1,22(A1)
        BEQ.S   stickend
        MOVE.W  2(A0),D0
        MOVEQ   #spacing,D1
        TST.W   4(A1)
        BPL.S   nextmark
        NEG.W   D1
nextmark
        ADD.W   D1,D0
        MOVE.W  D0,12(A1)
stickend RTS

* D0 is the direction-specific sprite. Propellers and engine flames use
* four animation phases. The damaged variant has one remaining armour pip.
heavyart
        BSR     spin
        TST.W   20(A3)
        BNE     sprite
        ADD.W   #im_hurtr-im_heavyr,D0
        MOVE.W  D0,D6
        MOVEQ   #0,D5
        MOVE.W  ticks(A5),D5
        AND.W   #7,D5
        MOVEQ   #8,D4
smoking MOVE.W  D4,D0
        ADDQ.W  #2,D0
        LSL.W   #2,D0
        ADD.W   #im_smoke0,D0
        MOVE.W  D4,D1
        MULU    #11,D1
        ADD.W   #22,D1
        ADD.W   D5,D1
        TST.W   4(A3)
        BMI.S   smokeleft
        NEG.W   D1
smokeleft
        ADD.W   (A3),D1
        MOVE.W  2(A3),D2
        SUBQ.W  #8,D2
        SUB.W   D4,D2
        SUB.W   D4,D2
        MOVE.W  D5,D3
        LSR.W   #1,D3
        SUB.W   D3,D2
        BSR     sprite
        DBRA    D4,smoking
        MOVE.W  D6,D0
        MOVE.W  (A3),D1
        MOVE.W  2(A3),D2
        BRA     sprite
