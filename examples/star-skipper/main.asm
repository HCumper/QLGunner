* Star Skipper -- QMAC / SMSQ/E, QPC mode 32.
* A4 = console ID, A5 = job state, A6 = display base from IOP.SLNK.
        SECTION CODE
        XREF    scenery,rocket

width   EQU     112
height  EQU     64
stride  EQU     1600

base    BRA.S   start
        DS.B    6-(*-base)
        DC.W    $4AFB,12
        DC.B    'Star Skipper'

* Only the automated EW job passes one output channel and the word test.
start   LEA     state(PC),A5
        CMP.W   #1,(SP)
        BNE.S   open
        CMP.W   #4,6(SP)
        BNE.S   open
        CMP.L   #$74657374,8(SP)
        BNE.S   open
        MOVE.L  2(SP),capture-state(A5)

open    LEA     device(PC),A0
        MOVEQ   #1,D0                   IOA.OPEN
        MOVEQ   #-1,D1
        MOVEQ   #0,D3
        TRAP    #2
        TST.L   D0
        BNE     quit
        MOVE.L  A0,A4
        MOVEQ   #$6F,D0                 IOP.SLNK, zero bytes to change
        MOVEQ   #0,D1
        MOVEQ   #0,D2
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        MOVEQ   #-4,D0                  Reject incompatible screens
        CMP.B   #32,$DC(A1)
        BNE     quit
        CMP.W   #stride,$F0(A1)
        BNE     quit
        CMP.W   #800,$F2(A1)
        BNE     quit
        CMP.W   #600,$F4(A1)
        BNE     quit
        MOVE.L  $E8(A1),A6
        MOVE.L  A4,A0
        LEA     bounds(PC),A1
        MOVEQ   #$7A,D0                 IOP.OUTL, full screen without shadow
        MOVEQ   #0,D1
        MOVEQ   #0,D2
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        BSR     scenery
        BSR     snapshot                Clean background for comparison

* Save the pixels underneath, draw, wait one display tick, restore.
frame   MOVE.W  ypos-state(A5),D0
        MULU    #stride,D0
        MOVE.W  xpos-state(A5),D1
        ADD.W   D1,D1
        ADD.L   D1,D0
        LEA     0(A6,D0.L),A0
        MOVE.L  A0,corner-state(A5)
        LEA     saved(PC),A1
        MOVEQ   #height-1,D2
savey   MOVEQ   #width/2-1,D1
savex   MOVE.L  (A0)+,(A1)+
        DBRA    D1,savex
        LEA     stride-width*2(A0),A0
        DBRA    D2,savey
        MOVE.L  corner-state(A5),A0
        MOVE.W  dx-state(A5),D0
        MOVE.W  ticks-state(A5),D1
        BSR     rocket

        BTST    #0,ticks-state+1(A5)
        BNE.S   waitkey
        BSR     snapshot
waitkey MOVE.L  A4,A0
        MOVEQ   #1,D0                   IOB.FBYT, any key ends the demo
        MOVEQ   #1,D3
        TRAP    #3
        MOVE.L  D0,D4
        MOVE.L  corner-state(A5),A0
        LEA     saved(PC),A1
        MOVEQ   #height-1,D2
resty   MOVEQ   #width/2-1,D1
restx   MOVE.L  (A1)+,(A0)+
        DBRA    D1,restx
        LEA     stride-width*2(A0),A0
        DBRA    D2,resty
        CMP.L   #-1,D4                  ERR.NC means the timeout elapsed
        BNE.S   stopped
        ADDQ.W  #1,ticks-state(A5)
        TST.L   capture-state(A5)
        BEQ.S   moveit
        CMP.W   #281,ticks-state(A5)
        BNE.S   moveit
        BSR.S   snapshot                Verify final restoration
        MOVEQ   #0,D4
stopped MOVE.L  D4,D0
quit    MOVE.L  D0,D3                   Job removal closes its own console
        MOVEQ   #-1,D1
        MOVEQ   #5,D0                   SMS.FRJB
        TRAP    #1

* Reverse velocity on reaching an edge. Both axes land exactly on a limit
* on the first outward trip. Clamp on subsequent trips to keep writes safe.
moveit  LEA     xpos-state(A5),A0
        MOVE.W  #800-width,D1
        BSR.S   advance
        LEA     ypos-state(A5),A0
        MOVE.W  #600-height,D1
        BSR.S   advance
        BRA     frame
advance MOVE.W  (A0),D0
        ADD.W   2(A0),D0
        BGT.S   upper
        CLR.W   D0
        BRA.S   bounce
upper   CMP.W   D1,D0
        BLT.S   store
        MOVE.W  D1,D0
bounce  NEG.W   2(A0)
store   MOVE.W  D0,(A0)
        RTS

* Only in test mode, stream the actual screen in 20-scanline chunks.
* IOB.SMUL advances A1. The file is supplied by the parent SMSQ/E job.
snapshot
        TST.L   capture-state(A5)
        BEQ.S   snapend
        MOVE.L  A6,A1
        MOVEQ   #29,D5
snaprow MOVE.L  capture-state(A5),A0
        MOVEQ   #7,D0
        MOVE.W  #32000,D2
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        DBRA    D5,snaprow
snapend RTS

device  DC.W    devend-devname
devname DC.B    'con_800x600a0x0'
devend  DC.B    0
bounds  DC.W    800,600,0,0
state
capture DC.L    0
corner  DC.L    0
ticks   DC.W    0
xpos    DC.W    88
dx      DC.W    5
ypos    DC.W    112
dy      DC.W    4
saved   DS.B    14336
        END
