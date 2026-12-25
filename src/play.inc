* D0 = current physical button, D1/D2 = screen x/y. Edge detection
* ensures holding a button cannot fire or change gun repeatedly.
controls
        CMP.W   #799,D1
        BHI.S   invalid
        CMP.W   #599,D2
        BHI.S   invalid
        MOVE.W  D1,aimx(A5)
        MOVE.W  D2,aimy(A5)
        MOVE.W  buttons(A5),D3
        MOVE.W  D0,buttons(A5)
        CMP.W   D3,D0
        BEQ.S   nofire
        TST.W   active(A5)
        BPL.S   playing
        CMP.W   #overwait,endtime(A5)   Require a fresh click once the panel appears
        BLT.S   nofire
        CMP.W   #1,D0
        BEQ     newgame
        RTS
playing
        CMP.W   #2,D0
        BNE.S   left
        BRA     nextgun
invalid MOVE.W  D0,buttons(A5)
nofire  RTS
left    CMP.W   #1,D0
        BNE.S   nofire
        TST.W   rest-state(A5)
        BNE.S   nofire
        TST.W   landing-state(A5)
        BNE.S   nofire
        CMP.W   #52,D2                  Ignore instrument strip and ground
        BLT.S   nofire
        CMP.W   #guny,D2
        BGE.S   nofire
        MOVE.W  active(A5),D3
        ADD.W   D3,D3
        ADD.W   D3,D3
        TST.L   gunwait(A5,D3.W)
        BNE.S   nofire
        LEA     shots(A5),A0
        MOVEQ   #nshots-1,D7
find    TST.W   (A0)
        BEQ.S   launch
        LEA     slen(A0),A0
        DBRA    D7,find
        RTS

* Shell: age (negative during burst), launch x, target x/y, flight
* duration, current x/y, burst sprite. Aim is fixed at the instant of fire.
launch  MOVE.L  #reload,gunwait(A5,D3.W)
        MOVE.W  #6000,fxgun-state(A5)
        LEA     gunaim-state(A5),A1
        MOVE.L  aimx(A5),0(A1,D3.W)
        LSR.W   #1,D3
        MOVE.W  gunx(A5,D3.W),D4
        MOVE.W  D4,2(A0)
        MOVE.W  D1,4(A0)
        MOVE.W  D2,6(A0)
        SUB.W   D4,D1
        BPL.S   absx
        NEG.W   D1
absx    MOVE.W  #guny,D3
        SUB.W   D2,D3
        CMP.W   D1,D3
        BGE.S   longest
        EXG     D3,D1
longest LSR.W   #1,D1
        ADD.W   D1,D3                   Approximate distance, 24 px/tick
        MOVEQ   #0,D0
        MOVE.W  D3,D0
        DIVU    #24,D0
        ADDQ.W  #1,D0
        MOVE.W  D0,8(A0)
        MOVE.W  #1,(A0)
        ADDQ.W  #1,fired(A5)
        RTS

* Only the attacking side uses this clock. The pointer, guns, shells and
* hit effects still update every frame. The pace saturates without wrapping.
airclock
        MOVE.W  toppace-state(A5),D0
        CMP.W   pace(A5),D0
        BLE.S   capped
        ADDQ.W  #1,pace(A5)
capped  CLR.W   airstep(A5)
        MOVE.W  pace(A5),D0
        ADD.W   D0,phase(A5)
        CMP.W   #normal,phase(A5)
        BLT.S   partial
        SUB.W   #normal,phase(A5)
        MOVE.W  #1,airstep(A5)
partial RTS

* D0.w = signed pixel velocity, D1.w = this object's fractional carry.
* Preserve the signed remainder so even the slowest biplane keeps moving.
scale   MULS    pace(A5),D0
        EXT.L   D1
        ADD.L   D1,D0
        DIVS    #normal,D0
        MOVE.L  D0,D1
        SWAP    D1
        RTS

update  BSR     diveclock
        TST.W   active(A5)
        BPL.S   running
        CMP.W   #25,endtime(A5)
        BGE.S   frozen
        ADDQ.W  #1,endtime(A5)
        BSR.S   airclock                Keep falling bombs smooth during the last blast
        BRA     gravity
frozen  RTS
running TST.W   rest-state(A5)
        BNE.S   gunclock
        BSR.S   airclock
* Count game frames, including breaks. Match the descending timer index
* to the damage bit. A repair also leaves the gun fully loaded.
gunclock
        LEA     fixnext(A5),A0
        MOVEQ   #nguns-1,D0
rearm   TST.L   -(A0)
        BEQ.S   nextarm
        SUBQ.L  #1,(A0)
        BNE.S   nextarm
        BCLR    D0,damage+1(A5)
        BEQ.S   nextarm                 Ordinary reloads never lengthen repairs
        ADD.L   #extra,nguns*4(A0)
nextarm DBRA    D0,rearm
        BSR     gravity
        TST.W   active(A5)
        BPL.S   airborne
        RTS                             Offer initials after the final explosion
airborne
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D7
nextair TST.W   8(A1)
        BEQ.S   flying
        BMI     airend                  This lane has exhausted its reserves
        TST.W   airstep(A5)
        BEQ     airend
        SUBQ.W  #1,8(A1)
        BNE     airend
        BRA.S   respawn
flying  TST.W   16(A1)
        BLE.S   motion
        SUBQ.W  #1,16(A1)               Count real frames, independent of pace
motion  MOVE.W  4(A1),D0
        MOVE.W  14(A1),D1
        BSR     scale
        MOVE.W  D1,14(A1)
        ADD.W   D0,(A1)
        CMP.W   #raider,18(A1)
        BLT.S   levelpass
        BSR     divepath
        BRA.S   ordinaryedge
* Only retire on the outgoing edge. Wingmen enter behind their leader.
levelpass
        CMP.W   #bomber,18(A1)
        BLT.S   ordinaryedge
        CMP.W   #-76,(A1)
        BLT.S   departed
        CMP.W   #876,(A1)
        BGT.S   departed
        BRA.S   onpass
ordinaryedge
        TST.W   4(A1)
        BPL.S   outbound
        CMP.W   #-44,(A1)
        BLT.S   departed
        BRA.S   onpass
outbound
        CMP.W   #844,(A1)
        BGT.S   departed
onpass  BSR     release
        BRA.S   airend
departed
        BSR     retire
        BMI.S   airend
respawn BSR     homeplane
        MOVE.W  #-42,(A1)
        TST.W   4(A1)
        BPL.S   altitude
        MOVE.W  #842,(A1)
altitude
        MOVE.W  #-1,16(A1)
* Count returns from either jet. Change only this pass's height so the
* next flight uses its normal high lane, even after a shoot-down.
        CMP.W   #nplanes-njets,D7
        BLT.S   regular
        SUBQ.W  #1,jetwait(A5)
        BEQ.S   lowpass
        CMP.W   #lowgap-1,jetwait(A5)
        BNE.S   regular
        CLR.W   16(A1)                  First jet return following a low pass
        BRA.S   regular
lowpass
        MOVE.W  #lowgap,jetwait(A5)
        MOVE.W  #lowjety,D0
        BRA.S   setheight
regular
        MOVE.W  ticks(A5),D0
        AND.W   #15,D0
        SUBQ.W  #8,D0
        ADD.W   10(A1),D0
setheight
        MOVE.W  D0,2(A1)
        BSR     plan
        TST.W   16(A1)
        BMI.S   airend
        BSR     stealthplan
airend  LEA     plen(A1),A1
        DBRA    D7,nextair

        LEA     shots(A5),A0
        MOVEQ   #nshots-1,D7
nextshot
        MOVE.W  (A0),D0
        BEQ.S   shotend
        BMI.S   fade
        CMP.W   8(A0),D0
        BGE.S   burst
        MOVE.W  4(A0),D1
        SUB.W   2(A0),D1
        MULS    D0,D1
        DIVS    8(A0),D1
        ADD.W   2(A0),D1
        MOVE.W  D1,10(A0)
        MOVE.W  6(A0),D1
        SUB.W   #guny,D1
        MULS    D0,D1
        DIVS    8(A0),D1
        ADD.W   #guny,D1
        MOVE.W  D1,12(A0)
fade    ADDQ.W  #1,(A0)
shotend LEA     slen(A0),A0
        DBRA    D7,nextshot
        BRA     waveclock

* Apply one burst to all live targets. Only aircraft count toward HITS.
burst   MOVE.W  #-12,(A0)
        MOVE.W  #6000,fxair-state(A5)
        MOVE.W  #snd_burst,airclip-state(A5)
        MOVEQ   #0,D2                   Number of targets in this burst
        MOVE.L  points-state(A5),D3    Score before this shell burst
        MOVE.L  4(A0),10(A0)
        MOVE.W  #im_boom00,14(A0)
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D6
check   TST.W   8(A1)
        BNE.S   missed
        MOVE.W  (A1),D0
        MOVE.W  2(A1),D1
        BSR.S   inburst
        BGT.S   missed
        MOVE.W  #im_flash0,14(A0)
        TST.W   20(A1)
        BEQ.S   downed
        CLR.W   20(A1)                  A separate shell must finish this bomber
        ADD.L   #100,points-state(A5)
        BRA.S   missed
downed
        BSR     damageair
        MOVE.W  #35,8(A1)
        BSR     retire
        ADDQ.W  #1,hits(A5)
        ADDQ.W  #1,D2
        BSR     airpoints
missed  LEA     plen(A1),A1
        DBRA    D6,check
        LEA     bombs(A5),A1
        MOVEQ   #nBombs-1,D6
checkbomb
        TST.W   (A1)
        BLE.S   skipbomb
        MOVE.W  2(A1),D0
        MOVE.W  4(A1),D1
        BSR.S   inburst
        BGT.S   skipbomb
        MOVE.W  #-12,(A1)               Explode here and stop falling
        MOVE.W  #im_boom10,6(A1)
        MOVE.W  #im_boom10,14(A0)
        ADDQ.W  #1,D2
        ADD.L   #250,points-state(A5)
skipbomb
        LEA     blen(A1),A1
        DBRA    D6,checkbomb
        BSR     tally
        BRA     shotend

* Compare squared distance from (D0,D1) to the 46-pixel shell radius.
inburst SUB.W   4(A0),D0
        MULS    D0,D0
        SUB.W   6(A0),D1
        MULS    D1,D1
        ADD.L   D1,D0
        CMP.L   #2116,D0
        RTS
