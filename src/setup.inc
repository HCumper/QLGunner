* Probe with the smallest console, then claim the full physical screen.
* The colour layout is independent of the size and margins.
setup   BSR     getlink
        MOVEQ   #-4,D0
        CMP.B   #32,$DC(A1)
        BEQ.S   findsize
        CMP.B   #33,$DC(A1)
        BNE     quit
        MOVE.W  #1,qmode-state(A5)
findsize
        LEA     sizes(PC),A2
        MOVE.L  $F2(A1),D1
nextsize
        TST.W   (A2)
        BEQ     quit
        CMP.L   (A2),D1
        BEQ.S   layout
        LEA     30(A2),A2
        BRA.S   nextsize
layout  MOVE.W  (A2),D2
        ADD.W   D2,D2
        CMP.W   $F0(A1),D2
        BHI     quit
        MOVE.W  $F0(A1),rowbytes-state(A5)
        MOVE.L  8(A2),outw-state(A5)
        SUB.L   8(A2),D1               Even margins in both axes
        LSR.L   #1,D1
        MOVE.L  D1,origin-state(A5)
        MOVE.L  A2,-(SP)
        MOVE.L  channel(A5),A0
        BSR     closefile
        MOVE.L  (SP),A0
        LEA     12(A0),A0
        BSR.S   getlink
        MOVE.L  (SP)+,A2
        MOVE.L  A1,linkage(A5)
        MOVE.L  origin-state(A5),D1
        MOVE.L  D1,D2
        SWAP    D2
        ADD.W   D2,D2
        MULU    rowbytes-state(A5),D1
        MOVE.L  $E8(A1),A0
        ADD.L   D1,A0
        ADD.W   D2,A0
        MOVE.L  A0,display(A5)
        MOVE.L  channel(A5),A0
        MOVE.L  A2,A1
        MOVEQ   #$7A,D0                 IOP.OUTL
        MOVEQ   #0,D1
        MOVEQ   #0,D2
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        MOVE.L  linkage(A5),A1
        CMP.B   #33,$DC(A1)
        BEQ.S   q60
        RTS

getlink MOVEQ   #1,D0                   IOA.OPEN
        MOVEQ   #-1,D1
        MOVEQ   #0,D3
        TRAP    #2
        TST.L   D0
        BNE     quit
        MOVE.L  A0,channel(A5)
        MOVEQ   #$6F,D0                 IOP.SLNK
        MOVEQ   #0,D1
        MOVEQ   #0,D2
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        RTS

q60     MOVE.L  #$7BDE7BDE,raymask-state(A5)
        MOVE.L  #$6B206B20,rayadd-state(A5)
* Prime Q-emuLator with a complete effect or 600 ms of music.
        MOVE.L  #5600,fxlimit-state(A5)
        MOVE.L  #12000,mulimit-state(A5)
        MOVE.W  #14,fxloops-state(A5)
        MOVE.W  #16,muloops-state(A5)

* Convert literal sprite colours and all sky palettes once in job RAM.
* Cloud and sky runs contain indices. Leave them and the audio untouched.
        MOVE.L  A4,A0
        ADD.L   (A4),A0
        MOVE.L  A4,A1
        ADD.L   im_cloud0(A4),A1
qspan   CMP.L   A1,A0
        BHS.S   qsky
        CMP.W   #$7FFF,(A0)+
        BEQ.S   qspan
        ADDQ.L  #4,A0
        BSR.S   qcolour
        BRA.S   qspan
qsky    MOVE.L  A4,A0
        ADD.L   im_palette(A4),A0
        MOVE.L  A4,A1
        ADD.L   im_sweep(A4),A1
qentry  BSR.S   qcolour
        CMP.L   A1,A0
        BLO.S   qentry
        RTS

* Little-endian RGB565 to the Q60's GGGGGRRRRRBBBBBG word.
qcolour MOVE.W  (A0),D0
        ROR.W   #8,D0
        MOVE.W  D0,D1
        LSR.W   #5,D1
        AND.W   #$07C1,D1               Red plus the least significant green bit
        MOVE.W  D0,D2
        AND.W   #$07C0,D2
        LSL.W   #5,D2                   Upper five green bits
        OR.W    D2,D1
        AND.W   #31,D0
        ADD.W   D0,D0
        OR.W    D0,D1
        MOVE.W  D1,(A0)+
        RTS

* Screen outline, viewport, and length-prefixed console name.
sizes   DC.W    800,600,0,0,800,600,15
        DC.B    'con_800x600a0x0',0
        DC.W    1024,768,0,0,800,600,16
        DC.B    'con_1024x768a0x0'
        DC.W    1024,512,0,0,800,512,16
        DC.B    'con_1024x512a0x0'
        DC.W    512,384,0,0,512,384,15
        DC.B    'con_512x384a0x0',0
        DC.W    512,256,0,0,512,256
device  DC.W    15
        DC.B    'con_512x256a0x0',0
        DC.W    0

* Packed logical aim -> physical pointer request. The inverse maps the
* sampled pixel back to the same source pixel as the display scaler.
physical
        MOVE.W  aimx(A5),D1
        MULU    outw-state(A5),D1
        ADD.L   #799,D1
        DIVU    #800,D1
        MOVE.W  aimy(A5),D2
        CMP.W   #256,outh-state(A5)
        BNE.S   aimlinear
        CMP.W   #64,D2
        BLO.S   aimedge
        CMP.W   #536,D2
        BLO.S   aimmiddle
        SUB.W   #88,D2
aimedge LSR.W   #1,D2
        BRA.S   packaim
aimmiddle
        SUB.W   #64,D2
        MULU    #192,D2
        ADD.L   #471,D2
        DIVU    #472,D2
        ADD.W   #32,D2
        BRA.S   packaim
aimlinear
        MULU    outh-state(A5),D2
        ADD.L   #599,D2
        DIVU    #600,D2
packaim SWAP    D1
        MOVE.W  D2,D1
        ADD.L   origin-state(A5),D1
        RTS
logical MOVE.W  D1,D2
        SWAP    D1
        SUB.W   origin-state(A5),D1
        SUB.W   origin-state+2(A5),D2
        CMP.W   outw-state(A5),D1
        BHS.S   margin
        CMP.W   outh-state(A5),D2
        BHS.S   margin
        MULU    #800,D1
        DIVU    outw-state(A5),D1
        BRA.S   maprow
margin  MOVEQ   #-1,D1
        RTS

* In 256-line mode preserve every double row in the HUD and gun
* readouts, taking the extra reduction from the sky between them.
maprow  CMP.W   #256,outh-state(A5)
        BNE.S   linear
        CMP.W   #32,D2
        BLO.S   edge
        CMP.W   #224,D2
        BLO.S   middle
        ADD.W   #44,D2
edge    ADD.W   D2,D2
        RTS
middle  SUB.W   #32,D2
        MULU    #472,D2
        DIVU    #192,D2
        ADD.W   #64,D2
        RTS
linear  MULU    #600,D2
        DIVU    outh-state(A5),D2
        RTS
