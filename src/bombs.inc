* Released bombs live independently of aircraft.
newgame MOVE.W  #1,active(A5)
        CLR.W   namepos-state(A5)
        MOVE.L  #$2D2D2D00,initials-state(A5)
        CLR.L   fxgun-state(A5)
        CLR.W   fxland-state(A5)
        CLR.L   points-state(A5)
        CLR.L   good-state(A5)
        CLR.W   peak-state(A5)
        MOVE.W  #1,wave-state(A5)
        MOVE.W  #nplanes,airleft-state(A5)
        MOVE.W  #nplanes,raidsize-state(A5)
        CLR.W   rest-state(A5)
        CLR.W   safe-state(A5)
        CLR.W   landing-state(A5)
        MOVE.W  #-1,vtype-state(A5)
        CLR.L   award-state(A5)
        MOVE.W  #3,jetwait(A5)          Introduce the low jet on the third return
        MOVE.W  skill-state(A5),D0
        LSL.W   #2,D0
        LEA     speeds(PC),A0
        MOVE.W  0(A0,D0.W),pace(A5)
        MOVE.W  2(A0,D0.W),toppace-state(A5)
        CLR.L   phase(A5)               Clear fractional time and tick flag
        CLR.L   hits(A5)                Hits and shots
        CLR.L   damage(A5)              Destroyed gun mask and release count
        CLR.W   endtime(A5)
        LEA     gunwait(A5),A0
        MOVEQ   #nguns-1,D0
ready   MOVE.L  #repair,nguns*4(A0)
        CLR.L   (A0)+
        DBRA    D0,ready
        LEA     shots(A5),A0
        MOVE.W  #((nshots*slen)+(nBombs*blen)+(nfalls*flen))/4-1,D0
clear   CLR.L   (A0)+
        DBRA    D0,clear
        LEA     formation(PC),A2
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D7
initial MOVE.L  (A2)+,(A1)
        MOVE.L  (A2)+,4(A1)
        MOVE.L  (A2)+,8(A1)
        MOVE.W  #-1,16(A1)
        MOVEQ   #nplanes-1,D0
        SUB.W   D7,D0
        MOVE.W  D0,18(A1)
        BSR.S   plan
        LEA     plen(A1),A1
        DBRA    D7,initial
        RTS
* Start minus one (airclock advances before moving), speed limit.
speeds  DC.W    3375-1,10125,opening-1,normal,8100-1,normal

* The initial formation is already on screen, so choose only from the
* part of the route still ahead. Subsequent passes use x = 40 to 759.
plan    MOVEQ   #40,D1
        CLR.L   20(A1)                  No armour or extra bombs on a normal pass
        CLR.W   14(A1)                  No subpixel carry from the previous pass
        MOVE.W  #760,D2
        TST.W   4(A1)
        BMI.S   west
        CMP.W   (A1),D1
        BGT.S   choose
        MOVE.W  (A1),D1
        ADDQ.W  #1,D1
        BRA.S   choose
west    CMP.W   (A1),D2
        BLE.S   choose
        MOVE.W  (A1),D2
choose  BSR.S   randrange
        MOVE.W  D0,12(A1)
        RTS
* Return a random word in [D1,D2).
randrange
        SUB.W   D1,D2
        MOVE.W  seed(A5),D0
        MULU    #25173,D0
        ADD.W   #13849,D0
        MOVE.W  D0,seed(A5)
        MULU    D2,D0
        SWAP    D0
        ADD.W   D1,D0
        RTS

* Detect crossing rather than equality, even for a fast jet. The bomb
* starts at the chosen x, not at the end of the aircraft's movement step.
release MOVE.W  12(A1),D0
        BMI.S   nodrop
        TST.W   4(A1)
        BMI.S   fromeast
        CMP.W   (A1),D0
        BGT.S   nodrop
        BRA.S   allocate
fromeast
        CMP.W   (A1),D0
        BLT.S   nodrop
allocate
        LEA     bombs(A5),A0
        MOVEQ   #nBombs-1,D1
vacant  TST.W   (A0)
        BEQ.S   letgo
        LEA     blen(A0),A0
        DBRA    D1,vacant
nodrop  RTS
letgo   MOVE.W  #-1,12(A1)
        ADDQ.W  #1,drops(A5)
        MOVE.W  #1,(A0)
        MOVE.W  D0,2(A0)
        MOVE.W  2(A1),D1
        ADD.W   #18,D1
        MOVE.W  D1,4(A0)
        CLR.W   8(A0)
        MOVE.W  4(A1),10(A0)            Signed launch speed survives its parent
        CLR.W   12(A0)
        TST.W   22(A1)
        BNE     nextbomb
        CMP.W   #raider,18(A1)
        BLT.S   released
        ADD.W   #12,4(A0)               Clear the lowered nose
        MOVE.W  #9,(A0)                 Start one speed step faster in the dive
released
        RTS

* Age, x, y, burst, vertical carry, horizontal speed, horizontal carry.
* Divide by twice normal for half-speed drift, including slow biplanes.
gravity LEA     bombs(A5),A0
        MOVEQ   #nBombs-1,D7
fall    MOVE.W  (A0),D0
        BEQ.S   fallend
        BMI.S   older
        MOVE.W  10(A0),D0
        MULS    pace(A5),D0
        MOVE.W  12(A0),D1
        EXT.L   D1
        ADD.L   D1,D0
        DIVS    #2*normal,D0
        ADD.W   D0,2(A0)
        CMP.W   #-20,2(A0)
        BLT.S   gone
        CMP.W   #820,2(A0)
        BGT.S   gone
        SWAP    D0
        MOVE.W  D0,12(A0)
        MOVE.W  (A0),D0
        LSR.W   #3,D0
        ADDQ.W  #2,D0
        MOVE.W  8(A0),D1
        BSR     scale
        MOVE.W  D1,8(A0)
        ADD.W   D0,4(A0)
        CMP.W   #510,4(A0)
        BLT.S   falling
        BSR.S   landed
        BRA.S   fallend
gone    CLR.W   (A0)                    No threat once completely offscreen
        BRA.S   fallend
falling TST.W   airstep(A5)
        BEQ.S   fallend
older   ADDQ.W  #1,(A0)
fallend LEA     blen(A0),A0
        DBRA    D7,fall
        RTS

* The flat top of each gun platform is 88 physical pixels wide.
landed  MOVE.W  #-12,(A0)
        MOVE.W  #6000,fxland-state(A5)
        MOVE.W  #510,4(A0)
        MOVE.W  #im_boom00,6(A0)
        LEA     gunx(A5),A2
        MOVEQ   #0,D2
site    MOVE.W  2(A0),D0
        SUB.W   (A2)+,D0
        ADD.W   #44,D0
        CMP.W   #88,D0
        BLO.S   direct
        ADDQ.W  #1,D2
        CMP.W   #nguns,D2
        BLT.S   site
        RTS
direct  BSET    D2,damage+1(A5)
        BNE.S   already                 Another hit cannot restart a repair
        MOVE.W  D2,D3
        ADD.W   D3,D3
        ADD.W   D3,D3
        MOVE.L  fixnext(A5,D3.W),gunwait(A5,D3.W)
        MOVE.W  #im_boom10,6(A0)
        CMP.W   active(A5),D2
        BEQ.S   nextgun
already RTS

* Shared by right-click and destruction of the selected gun. A bounded
* search permits the last survivor to select itself and ends at -1 if none.
nextgun MOVE.W  active(A5),D3
        MOVEQ   #nguns-1,D4
cycle   ADDQ.W  #1,D3
        CMP.W   #nguns,D3
        BLT.S   testgun
        CLR.W   D3
testgun BTST    D3,damage+1(A5)
        BEQ.S   select
        DBRA    D4,cycle
        MOVEQ   #-1,D3
select  MOVE.W  D3,active(A5)
        RTS

* Point the nose along the arc. Compare |vx|/2 against vertical speed,
* using integer thresholds for the four pairs of tilted bomb sprites.
bombicon
        SUBQ.W  #1,D0
        LSR.W   #3,D0
        ADDQ.W  #2,D0
        MOVE.W  D0,D1
        MOVE.W  #im_drift0r,D0
        MOVEQ   #0,D2
        MOVE.W  10(A3),D2
        BPL.S   angler
        NEG.W   D2
        ADDQ.W  #4,D0
angler  LSL.W   #3,D2
        DIVU    D1,D2
        CMP.W   #2,D2
        BHS.S   slant
        MOVE.W  #im_bomb,D0
        RTS
slant   CMP.W   #7,D2
        BLO.S   iconend
        ADDQ.W  #8,D0
        CMP.W   #12,D2
        BLO.S   iconend
        ADDQ.W  #8,D0
        CMP.W   #20,D2
        BLO.S   iconend
        ADDQ.W  #8,D0
iconend RTS
