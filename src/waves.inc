* Every kill or exit consumes one aircraft. While at least six remain the
* vacated lane can take another plane. Otherwise park it until the next raid.
retire  SUBQ.W  #1,airleft-state(A5)
        CMP.W   #nplanes,airleft-state(A5)
        BGE.S   reserved
        MOVE.W  #-1,8(A1)
reserved RTS

waveclock
        TST.W   rest-state(A5)
        BNE.S   pausewave
        TST.W   notice-state(A5)
        BEQ.S   wavecheck
        SUBQ.W  #1,notice-state(A5)
wavecheck
        TST.W   airleft-state(A5)
        BNE.S   waveend
* Bombs in flight still threaten the guns, even after their planes leave.
        LEA     bombs(A5),A0
        MOVEQ   #nBombs-1,D0
hazard  TST.W   (A0)
        BGT.S   waveend
        LEA     blen(A0),A0
        DBRA    D0,hazard
* Let the final dive and the start of its impact play before the summary.
        MOVE.W  #1,landing-state(A5)
        LEA     falls(A5),A0
        MOVEQ   #nfalls-1,D0
debris  TST.W   (A0)
        BGT.S   waveend
        CMP.W   #-6,(A0)
        BLT.S   waveend
        LEA     flen(A0),A0
        DBRA    D0,debris
        CLR.W   landing-state(A5)
        MOVEQ   #0,D0
        MOVEQ   #nguns-1,D1
survive BTST    D1,damage+1(A5)
        BNE.S   lost
        ADDQ.W  #1,D0
lost    DBRA    D1,survive
        MOVE.W  D0,safe-state(A5)
        MULU    #500,D0
        ADD.L   D0,points-state(A5)
        MOVE.W  D0,award-state(A5)
        CLR.W   notice-state(A5)
        MOVE.W  #wavegap,rest-state(A5)
        BSR.S   nextflight
        CMP.W   #maxraid,raidsize-state(A5)
        BGE.S   waveend
        ADDQ.W  #2,raidsize-state(A5)
waveend RTS

* Reloads and shots already in flight continue during the break. Restore
* only the flight lanes. Damage, selection, streak, random seed and pace
* belong to the whole round.
pausewave
        SUBQ.W  #1,rest-state(A5)
        BNE.S   waveend
        ADDQ.W  #1,wave-state(A5)
        MOVE.W  raidsize-state(A5),airleft-state(A5)
        LEA     evenraid(PC),A0
        BTST    #0,wave-state+1(A5)
        BEQ.S   deploy
        LEA     oddraid(PC),A0
deploy  LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D0
callup  MOVE.W  (A0)+,8(A1)
        LEA     plen(A1),A1
        DBRA    D0,callup
        BRA     launchv

* Delays in air ticks, in formation order. Stagger arrivals from the
* two edges and alternate the leading aircraft on successive waves.
evenraid DC.W   1,18,30,12,1,6
oddraid  DC.W   30,12,1,18,6,1
