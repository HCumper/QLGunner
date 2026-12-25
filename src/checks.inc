* At this point the left button is still held and gun 02 is ready.
* Steer one pixel outside the viewport and back without a release.
bordercheck
        MOVEQ   #1,D0
        MOVEQ   #0,D4
        BSR.S   atborder
        MOVEQ   #1,D0
        BSR     press
        LEA     fired(A5),A1
        MOVEQ   #2,D2
        BSR     write
        MOVEQ   #0,D0
        MOVEQ   #80,D4                  Pause in margin
        BSR.S   atborder
        MOVEQ   #0,D0
        MOVEQ   #77,D4                  Toggle mute there
        BSR.S   atborder
        LEA     page-state(A5),A1
        MOVEQ   #6,D2
        BSR     write
        MOVEQ   #0,D0
        MOVEQ   #80,D4
        BSR.S   atborder
        MOVE.W  #6,page-state(A5)
        MOVEQ   #0,D0
        MOVEQ   #80,D4
        BSR.S   atborder
        MOVEQ   #0,D0
        MOVEQ   #77,D4
        BSR.S   atborder
        LEA     initials-state(A5),A1
        MOVEQ   #4,D2
        BRA     write
atborder
        MOVE.L  origin-state(A5),D1
        SUB.L   #65536,D1
        BSR     logical
        BRA     route

* The following paths can only point to the isolated test device.
* riskboards starts truncated, with a valid backup and an older bad00.
failtests
        LEA     primary-state+7(A5),A0
        MOVEQ   #4,D0
riskpath
        MOVE.B  #114,(A0)
        MOVE.B  #105,1(A0)
        MOVE.B  #115,2(A0)
        MOVE.B  #107,3(A0)
        LEA     24(A0),A0
        DBRA    D0,riskpath
* Lock the backup while the primary is unreadable. A sharing failure
* must not be diagnosed as corruption. Release it and recover normally.
        LEA     backup-state(A5),A0
        MOVEQ   #0,D3
        BSR     fileopen
        BNE     quit
        MOVE.L  A0,-(SP)
        BSR     loadbest
        BSR     reportio
        MOVE.L  (SP)+,A0
        BSR     closefile
        BSR     loadbest
        BSR     reportio
        BSR     newgame
        MOVE.W  #1,muted-state(A5)
        MOVE.L  #7000,points-state(A5)
        MOVE.W  #-1,active(A5)
        MOVE.W  #overwait-1,endtime(A5)
        CLR.W   buttons(A5)
        MOVE.W  #2,steps-state(A5)
        MOVEQ   #1,D0                   Shot on the tick that opens initials
        BSR     onsave
        BSR     reportio
        MOVEQ   #0,D0
        BSR     onsave
        MOVEQ   #1,D0                   Too early even after release
        BSR     onsave
        BSR     reportio
        MOVE.W  #14,steps-state(A5)
        MOVEQ   #1,D0
        BSR     onsave
        MOVEQ   #1,D0                   Held through the delay
        BSR     onsave
        BSR     reportio
        MOVEQ   #0,D0
        MOVEQ   #80,D4
        BSR     atborder
        MOVEQ   #0,D0
        MOVEQ   #77,D4
        BSR     atborder
        MOVEQ   #2,D0                   A right click over Save cannot accept
        BSR     onsave
        BSR     reportio
        MOVEQ   #0,D0
        BSR     onsave
        BSR     blockfile
        MOVEQ   #1,D0                   Intentional save, device missing
        BSR     onsave
        BSR     reportio
        MOVE.W  #12345,fired(A5)
        MOVE.W  #1000,hits(A5)
        MOVE.W  #1234,streak-state(A5)
        MOVE.W  #12345,peak-state(A5)
        MOVE.W  #23456,wave-state(A5)
        BSR     paint
        BSR     snapraw
        BSR.S   allowfile
        MOVE.W  #1,retryin-state(A5)
        MOVEQ   #0,D0
        BSR.S   onsave                  Automatic retry without re-ranking
        BSR.S   reportio

* A second failure via End Round. The title clears points, then the
* exit-time save must still flush the pending table exactly once.
        BSR     newgame
        MOVE.L  #8000,points-state(A5)
        MOVE.W  #2,page-state(A5)
        MOVEQ   #1,D0
        MOVE.W  #400,D1
        MOVE.W  #300,D2
        MOVEQ   #0,D4
        BSR     frame
        BSR.S   blockfile
        MOVEQ   #0,D0
        MOVEQ   #65,D4
        BSR     atborder
        MOVEQ   #0,D0
        MOVEQ   #13,D4
        BSR     atborder
        BSR.S   reportio
        BSR     title
        BSR     snapraw
        BSR.S   allowfile
        BSR     savebest
        BSR.S   reportio
        BSR     loadbest
        BSR.S   reportio
        BRA.S   keyprobe

onsave  MOVE.W  #510,D1
        MOVE.W  #428,D2
        MOVEQ   #0,D4
        CMP.W   buttons(A5),D0
        BEQ.S   samepress
        MOVE.W  D0,D4                   Stroke on the first pressed frame
samepress
        BRA     frame
blockfile
        MOVE.L  #$7A7A7A39,staging-state+2(A5)
        RTS
allowfile
        MOVE.L  primary-state+2(A5),staging-state+2(A5)
        RTS
reportio
        LEA     page-state(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     fileerr-state(A5),A1
        MOVEQ   #4,D2
        BSR     write
        LEA     leaders-state+40(A5),A1
        MOVEQ   #8,D2
        BRA     write

* Go through the emulator's actual pointer driver at the end of the
* private test job. Place each stroke only in our active pointer queue.
* Keep this separate from pixel tests since RPTR displays the pointer.
keyprobe
        BSR     newgame
        MOVE.L  #9000,points-state(A5)
        BSR     offer
        CLR.L   points-state(A5)        No extra leaderboard entry
        MOVEQ   #$21,D2                 Activate this window's pointer queue
        BSR.S   readstroke
        MOVEQ   #1,D5                   HIT, DO and keyboard Enter
        BSR.S   sendstroke
        MOVEQ   #2,D5
        BSR.S   sendstroke
        MOVEQ   #10,D5
        BSR.S   sendstroke
        LEA     page-state(A5),A1
        MOVEQ   #2,D2
        BRA     write
sendstroke
        MOVEQ   #0,D0                   SMS.INFO
        TRAP    #1
        MOVE.L  linkage(A5),A1
        MOVE.L  $80(A1),A2              pt_dumq1
        LEA     $70(A2),A2              sd.dq2
        MOVEQ   #-1,D0
        TRAP    #0
        CMP.L   $4C(A0),A2              sys_ckyq
        BNE.S   skipkey
        MOVE.W  $E0,A3                  IOQ.PBYT
        MOVE.L  D5,D1
        JSR     (A3)
skipkey ANDI.W  #$DFFF,SR
        TST.L   D0
        BNE     quit
        MOVEQ   #1,D2                   Wait for an actual keystroke
        BSR.S   readstroke
        LEA     pointer+10(PC),A1
        MOVEQ   #2,D2
        BSR     write
        MOVEQ   #0,D4
        MOVE.B  pointer-state+10(A5),D4
        MOVEQ   #0,D0
        MOVE.B  pointer-state+11(A5),D0
        MOVE.W  #510,D1
        MOVE.W  #428,D2
        BRA     route
readstroke
        MOVE.L  channel(A5),A0
        LEA     pointer(PC),A1
        MOVEQ   #$71,D0
        MOVE.L  #$00C800C8,D1
        MOVEQ   #12,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        RTS
