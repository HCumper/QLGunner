* Score the aircraft on this pass, even when a formation borrows a lane.
* A negative drop coordinate means the bomb is already out.
airpoints
        MOVE.L  #300,D0
        CMP.W   #raider,18(A1)
        BGE.S   payload
        CMP.W   #bomber,18(A1)
        BLT.S   standard
        MOVE.L  #500,D0
        CMP.W   #stick,22(A1)           Bonus only before the first release
        BNE.S   credit
        BRA.S   early
standard
        MOVE.L  #400,D0
        CMP.W   #2,18(A1)
        BLT.S   payload
        MOVE.L  #200,D0
        CMP.W   #4,18(A1)
        BLT.S   payload
        MOVEQ   #100,D0
payload TST.W   12(A1)
        BMI.S   credit
early   ADD.L   #100,D0
credit  ADD.L   D0,points-state(A5)
        RTS

* Count a shell only once for accuracy and streak, even on a double kill.
* Resolve streaks in burst order so a shell still in flight is not a miss.
tally   CMP.L   points-state(A5),D3     Armour damage counts for accuracy, not kills
        BNE.S   success
        CLR.W   streak-state(A5)
        RTS
success MOVE.W  #snd_hit,airclip-state(A5)
        ADDQ.W  #1,good-state(A5)
        CMP.W   #2,D2
        BLT.S   singlehit
        ADD.L   #500,points-state(A5)
singlehit
        MOVE.W  streak-state(A5),D0
        CMP.W   #5,D0
        BLS.S   multiplier
        MOVEQ   #5,D0
multiplier
        MULU    #50,D0
        ADD.L   D0,points-state(A5)
        ADDQ.W  #1,streak-state(A5)
        MOVE.W  streak-state(A5),D0
        CMP.W   peak-state(A5),D0
        BLS.S   message
        MOVE.W  D0,peak-state(A5)
message MOVE.W  #im_credit,banner-state(A5)
        TST.W   D2
        BNE.S   multi
        MOVE.W  #im_damaged,banner-state(A5)
multi
        CMP.W   #2,D2
        BLT.S   gain
        MOVE.W  #im_double,banner-state(A5)
gain    MOVE.L  points-state(A5),D0
        SUB.L   D3,D0
        MOVE.W  D0,award-state(A5)
        MOVE.W  #61,notice-state(A5)
tallied RTS

* Round half up. The denominator includes shots in flight and never counts
* blocked clicks. A burst hitting several targets still gives at most 100%.
accuracy
        MOVEQ   #0,D6
        MOVEQ   #0,D0
        MOVE.W  fired(A5),D0
        BEQ.S   pctdone
        MOVE.W  good-state(A5),D6
        MULU    #100,D6
        LSR.W   #1,D0
        ADD.L   D0,D6
        DIVU    fired(A5),D6
pctdone RTS

wipe    MOVE.L  #$41414732,scores-state(A5)
        LEA     leaders-state(A5),A1
        MOVEQ   #29,D1
erasept CLR.L   (A1)+
        DBRA    D1,erasept
        RTS
closefile
        MOVEQ   #2,D0                   IOA.CLOS
        TRAP    #2
absent  RTS

* Earlier games had one anonymous table. Import into Normal only and
* keep the AAG1 file intact. Future saves always use the new file.
importold
        MOVEQ   #1,D3
        LEA     oldpath-state(A5),A0
        BSR     fileopen
        BNE.S   absent
        LEA     legacy-state(A5),A1
        MOVEQ   #24,D2
        MOVEQ   #-1,D3
        MOVEQ   #3,D0
        TRAP    #3
        TST.L   D0
        BNE.S   closefile
        CMP.W   #24,D1
        BNE.S   closefile
        LEA     legacy-state(A5),A1
        CMP.L   #$41414731,(A1)+
        BNE.S   closefile
        LEA     leaders-state+40(A5),A2
        MOVE.L  #99999999,D0
        MOVEQ   #4,D1
oldrow  CMP.L   (A1),D0
        BLO.S   badlegacy
        MOVE.L  (A1)+,D0
        MOVE.L  D0,(A2)+
        MOVE.L  #$2D2D2D00,(A2)+
        DBRA    D1,oldrow
        BRA.S   closefile
badlegacy
        BSR     wipe
        BRA     closefile

* Return the selected table in A1. Each row occupies eight bytes.
gettable
        LEA     leaders-state(A5),A1
        MOVE.W  skill-state(A5),D0
        MULU    #40,D0
        ADD.W   D0,A1
        RTS

* Return a nonzero D0 plus insertion slot and loop count if qualified.
qualify BSR.S   gettable
        MOVE.L  points-state(A5),D0
rankrow TST.L   D0
        BEQ.S   unchanged
        MOVEQ   #4,D1
rank    CMP.L   (A1),D0
        BEQ.S   unchanged
        BHI.S   ranked
        ADDQ.L  #8,A1
        DBRA    D1,rank
unchanged
        MOVEQ   #0,D0
ranked  RTS

savebest
        BSR.S   qualify
        TST.L   D0
        BEQ.S   flushbest
        MOVE.L  initials-state(A5),D3
        BSR.S   insert
        MOVE.W  #1,unsaved-state(A5)
flushbest
        TST.W   unsaved-state(A5)
        BNE     storebest
        RTS

* Retry the complete table, even after a round reset or a change of
* difficulty. Retrying never re-ranks the previous score.
retrywrite
        TST.W   unsaved-state(A5)
        BEQ.S   retryend
        SUB.W   D0,retryin-state(A5)
        BLE     storebest
retryend RTS

insert  MOVE.L  (A1),D2
        MOVE.L  D0,(A1)+
        MOVE.L  D2,D0
        MOVE.L  (A1),D2
        MOVE.L  D3,(A1)+
        MOVE.L  D2,D3
        DBRA    D1,insert
        RTS

* If the drive was temporarily unavailable at startup, merge any scores
* that have become readable. Keep the current initials on a tie.
mergedisk
        LEA     diskbuf-state+4(A5),A2
        LEA     leaders-state(A5),A3
        MOVEQ   #2,D6
mergelevel
        MOVEQ   #4,D5
mergeentry
        MOVE.L  (A2)+,D0
        MOVE.L  (A2)+,D3
        MOVE.L  A3,A1
        BSR     rankrow
        TST.L   D0
        BEQ.S   merged
        BSR.S   insert
merged  DBRA    D5,mergeentry
        LEA     40(A3),A3
        DBRA    D6,mergelevel
        RTS
