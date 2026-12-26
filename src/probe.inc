* Private "size" test command. Exercise the real scheduler counter and
* pointer transforms, then compare native video with a fresh composition.
badsize MOVEQ   #-4,D0
        BRA     quit
probe   BSR     clockon
        MOVEQ   #8,D0
        MOVEQ   #-1,D1
        MOVEQ   #4,D3
        SUB.L   A1,A1
        TRAP    #1
        BSR     elapsed
        BSR     clockoff
        LEA     steps-state(A5),A1
        MOVEQ   #14,D2                  ticks, format, pitch, viewport and offset
        BSR     write
        MOVE.W  #1,steps-state(A5)
        MOVE.W  #1,muted-state(A5)
        MOVE.W  #1,page-state(A5)
        BSR     title
        BSR     compareview
        MOVE.W  #400,aimx(A5)
        MOVE.W  #360,aimy(A5)
        MOVEQ   #1,D0                   Click Start
        BSR.S   press
        MOVEQ   #0,D0
        BSR.S   press
        MOVE.W  #300,aimy(A5)
        MOVE.W  #7,steps-state(A5)      A late click starts a fresh cooldown
        MOVEQ   #1,D0                   Fire at the centre
        BSR.S   press
        BSR.S   measure
        MOVE.W  #-10,sampled-state(A5)
        MOVE.W  #38,pulse-state(A5)     48 elapsed ticks across wrap
        BSR     elapsed
        MOVEQ   #1,D0                   Holding must not fire again
        BSR.S   press
        BSR.S   measure
        MOVEQ   #1,D0
        BSR.S   press
        BSR.S   measure
        MOVE.W  #4,wave-state(A5)
        BSR     paint
        ADD.W   #32,ticks(A5)
        BSR     paint
        BSR.S   compareview
        BSR     bordercheck
* Exercise the forced removal path as well as the explicit clockoff.
        BSR     clockon
        MOVEQ   #0,D3
        MOVEQ   #-1,D1
        MOVEQ   #5,D0
        TRAP    #1
press   BSR     physical
        BSR     logical
        MOVEQ   #0,D4
        BRA     frame

measure LEA     ticks(A5),A1
        MOVEQ   #14,D2
        BSR     write
        LEA     gunwait+6(A5),A1
        MOVEQ   #2,D2
        BSR     write
        SUBQ.W  #1,ticks(A5)            Frame increments after painting
        BSR.S   compareview
        ADDQ.W  #1,ticks(A5)
        RTS
compareview
        LEA     touched-state(A5),A1
        MOVE.W  #300,D2
        BSR     write
* Transfer the viewport via RAM, including on mapped Q60 video hardware.
        MOVE.L  display(A5),A0
        MOVE.L  A6,A1
        MOVE.W  outh-state(A5),D7
        SUBQ.W  #1,D7
readrow MOVE.L  A0,A2
        MOVE.W  outw-state(A5),D6
        LSR.W   #1,D6
        SUBQ.W  #1,D6
readpix MOVE.L  (A2)+,(A1)+
        DBRA    D6,readpix
        ADD.W   rowbytes-state(A5),A0
        DBRA    D7,readrow
        MOVE.W  outw-state(A5),D5
        MULU    outh-state(A5),D5
        ADD.L   D5,D5
        BSR.S   dumpbuf
        ST      repaint-state(A5)
        TST.W   page-state(A5)
        BEQ.S   repaintgame
        BSR     title
        BRA.S   reference
repaintgame
        BSR     paint
reference
        MOVE.L  #bufsize,D5
dumpbuf MOVE.L  A6,A1
dumpblk MOVE.W  #32000,D2
        CMP.L   #32000,D5
        BLS.S   dumplast
        BSR     write
        SUB.L   #32000,D5
        BRA.S   dumpblk
dumplast
        MOVE.W  D5,D2
        BRA     write

* Private 'adpt' probe. Run the animated title for one complete 30 s
* loop plus its restart. Capture each block accepted by SSSS, paced
* by its real queue. In capture mode titleaudio submits one at a time.
adpprobe
        MOVE.W  #1,page-state(A5)
        BSR     title
        BSR     clockon
adpdraw BSR     elapsed
        MOVE.W  steps-state(A5),D0
        ADD.W   D0,ticks(A5)
        CMP.W   #2100,ticks(A5)         Stop if the sound device stalls
        BHI.S   adpfail
        BSR     title
        MOVE.W  muloops-state(A5),D6
adpfeed MOVE.W  D6,-(SP)
        BSR     pending
        CMP.L   mulimit-state(A5),D0
        BHI.S   adpwait
        BSR     titleaudio
        MOVE.W  (SP)+,D6
        TST.W   adpmode-state(A5)
        BEQ.S   adpfail
        CMP.W   #400,fxsent-state(A5)
        BNE.S   adpfail
        LEA     fxbuf-state(A5),A1
        MOVE.W  #800,D2
        BSR     write
        SUBQ.W  #1,adpframes-state(A5)
        BEQ.S   adpdone
        DBRA    D6,adpfeed
        BRA.S   adpdraw
adpwait ADDQ.L  #2,SP
        BRA.S   adpdraw
adpdone BSR     stoptune
        BRA     finish
adpfail BSR     stoptune
        BRA     badsize
