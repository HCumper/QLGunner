* Replace the reload meter with a spanner and seconds remaining, rounded up.
repairhud
        MOVEM.L D1-D2/D7,-(SP)
        MOVE.L  gunwait(A5,D3.W),D6
        ADD.L   #49,D6
        DIVU    #50,D6
        MOVE.W  #im_fix,D0
        MOVEQ   #1,D7
        CMP.W   #100,D6
        BLO.S   showfix
        MOVE.W  #im_longfix,D0
        MOVEQ   #2,D7
        CMP.W   #1000,D6
        BLO.S   showfix
        ADDQ.W  #1,D7
        CMP.W   #10000,D6
        BLO.S   showfix
        ADDQ.W  #1,D7
showfix
        MOVE.W  #542,D2
        BSR     sprite
        MOVE.W  #536,D2
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        BSR     numeral
        MOVEM.L (SP)+,D1-D2/D7
        RTS

* D1,D2 locate the rightmost digit. D3 is the pitch, D4 the sprite set.
hud     MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        MOVEQ   #28,D2
        MOVE.L  points-state(A5),D6
        MOVE.W  #104,D1
        BSR     longnum
        BSR     gettable
        MOVE.L  (A1),D6
        CMP.L   points-state(A5),D6
        BHS.S   bestnow
        MOVE.L  points-state(A5),D6
bestnow MOVE.W  #232,D1
        BSR     longnum
        MOVE.W  wave-state(A5),D6
        MOVE.W  #300,D1
        BSR     three
        BSR     accuracy
        MOVE.W  #388,D1
        MOVEQ   #2,D7
        CMP.W   #100,D6
        BHS.S   pct
        MOVEQ   #1,D7
        CMP.W   #10,D6
        BHS.S   pct
        MOVEQ   #0,D7
pct     BSR     numeral
        MOVE.W  streak-state(A5),D6
        MOVE.W  #496,D1
        BSR     three
        MOVE.W  hits(A5),D6
        MOVE.W  #586,D1
        BSR     three
        MOVE.W  fired(A5),D6
        MOVE.W  #686,D1
        MOVEQ   #4,D7
        BSR     numeral
        MOVE.W  active(A5),D6
        ADDQ.W  #1,D6
        MOVE.W  #754,D1
        MOVEQ   #1,D7
        BSR     numeral
        TST.W   active(A5)
        BMI.S   hudend
        TST.W   rest-state(A5)
        BNE.S   hudend
        MOVE.W  #464,D1
        MOVE.W  #576,D2
        TST.W   airleft-state(A5)
        BNE.S   report
        MOVE.W  #im_danger,D0
        TST.W   landing-state(A5)
        BEQ.S   warning
        MOVE.W  #im_down,D0
warning
        BRA     sprite
report  TST.W   notice-state(A5)
        BEQ.S   remaining
        MOVE.W  banner-state(A5),D0
        BSR     sprite
        MOVE.W  award-state(A5),D6
        MOVE.W  #560,D1
        MOVE.W  #570,D2
        MOVEQ   #3,D7
        BRA     numeral
remaining
        MOVE.W  #im_left,D0
        BSR     sprite
        MOVE.W  airleft-state(A5),D6
        MOVE.W  #562,D1
        MOVE.W  #570,D2
        MOVEQ   #1,D7
        BRA     numeral
hudend  RTS

board   MOVE.W  #im_over,D0
        MOVE.W  #400,D1
        MOVE.W  #288,D2
        BSR     sprite
        MOVE.L  points-state(A5),D6
        MOVE.W  #562,D1
        MOVE.W  #198,D2
        MOVEQ   #24,D3
        MOVE.W  #im_num0,D4
        BSR.S   longnum
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        MOVE.W  #252,D2
        MOVE.W  peak-state(A5),D6
        MOVE.W  #374,D1
        CMP.W   #1000,D6
        BLO.S   peakfits
        ADD.W   #14,D1
peakfits
        BSR.S   three
        MOVE.W  wave-state(A5),D6
        MOVE.W  #574,D1
        BSR.S   three
        BSR     gettable
        MOVE.L  A1,A3
        MOVE.W  #514,D1
        MOVE.W  #284,D2
        BSR     levelname
        MOVE.W  #308,D2
        MOVEQ   #4,D5
ranking MOVE.L  (A3),D6
        BEQ.S   boardend
        MOVE.W  #316,D1
        LEA     4(A3),A1
        BSR     drawtag
        ADDQ.L  #8,A3
        MOVE.W  #574,D1
        BSR.S   longnum
        ADD.W   #20,D2
        DBRA    D5,ranking
boardend RTS

* Split an eight-digit score into two four-digit groups so the 68000
* DIVU instruction always has a quotient that fits in a word.
longnum DIVU    #10000,D6
        MOVE.W  D6,-(SP)
        SWAP    D6
        MOVEQ   #3,D7
        BSR.S   numeral
        MOVE.W  (SP)+,D6
        MOVEQ   #3,D7
        BRA.S   numeral
* Expand other three-digit fields symmetrically through 65535.
three   MOVEQ   #2,D7
        CMP.W   #1000,D6
        BLO.S   numeral
        MOVEQ   #3,D7
        MOVE.W  D3,D0
        LSR.W   #1,D0
        ADD.W   D0,D1
        CMP.W   #10000,D6
        BLO.S   numeral
        MOVEQ   #4,D7
        ADD.W   D0,D1
numeral AND.L   #$FFFF,D6
        DIVU    #10,D6
        MOVE.L  D6,D0
        SWAP    D0
        LSL.W   #2,D0
        ADD.W   D4,D0
        BSR     sprite
        SUB.W   D3,D1
        DBRA    D7,numeral
        RTS

wavecard
        MOVE.W  #im_cleared,D0
        MOVE.W  #400,D1
        MOVE.W  #288,D2
        BSR     sprite
        MOVEQ   #24,D3
        MOVE.W  #im_num0,D4
        MOVE.W  wave-state(A5),D6
        MOVE.W  #406,D1
        MOVE.W  #192,D2
        BSR.S   three
        MOVE.W  rest-state(A5),D6
        ADD.W   #49,D6
        AND.L   #$FFFF,D6
        DIVU    #50,D6
        MOVE.W  #450,D1
        MOVE.W  #350,D2
        MOVEQ   #0,D7
        BSR.S   numeral
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        MOVE.W  safe-state(A5),D6
        MOVE.W  #366,D1
        MOVE.W  #254,D2
        MOVEQ   #0,D7
        BSR     numeral
        MOVE.W  award-state(A5),D6
        MOVE.W  #554,D1
        MOVEQ   #3,D7
        BSR     numeral
        MOVE.W  wave-state(A5),D6
        ADDQ.W  #1,D6
        MOVE.W  #366,D1
        MOVE.W  #304,D2
        BSR     three
        MOVE.W  raidsize-state(A5),D6
        MOVE.W  #554,D1
        MOVEQ   #1,D7
        BSR     numeral
        TST.W   vtype-state(A5)
        BMI.S   noalert
        MOVE.W  #im_diver,D0
        CMP.W   #raider,vtype-state(A5)
        BGE.S   alertdir
        MOVE.W  #im_alertr,D0
        CMP.W   #bomber,vtype-state(A5)
        BLT.S   alertdir
        MOVE.W  #im_bomberr,D0
alertdir
        BTST    #0,vtype-state+1(A5)
        BEQ.S   showv
        ADDQ.W  #4,D0
showv   MOVE.W  #212,D1
        MOVE.W  #340,D2
        BRA     sprite
noalert RTS
