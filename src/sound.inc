* Short nonblocking effects. SSSS uses unsigned left/right bytes at
* 20 kHz. Keep a small lead in the queue and mix outside supervisor mode.
sound   TST.W   muted-state(A5)
        BNE     hush
        TST.L   capture(A5)
        BNE.S   quiet
        MOVE.W  fxloops-state(A5),D7
refill  TST.L   fxgun-state(A5)
        BNE.S   audible
        TST.W   fxland-state(A5)
        BEQ.S   quiet
audible BSR.S   pending
        CMP.L   fxlimit-state(A5),D0
        BHI.S   quiet
        BSR.S   mix
        BSR     enqueue
        DBRA    D7,refill
quiet   RTS

* Return the number of queued stereo pairs or -1 if SSSS is unavailable.
pending MOVEQ   #-1,D0
        TRAP    #0
        BSR.S   sssfind
        BNE.S   nosystem
        JSR     $14(A2)                 SSS_SAMPLE, stereo pairs pending
nosystem
        ANDI.W  #$DFFF,SR
        RTS

* A0 walks the three countdowns. A silent voice reads the shared pad.
voice   MOVE.W  (A0),D1
        BNE.S   playingfx
        MOVE.W  #snd_ground,D0
        BRA.S   locate
playingfx
        SUB.W   #400,(A0)
locate  ADDQ.L  #2,A0
        MOVE.L  A4,A1
        ADD.L   0(A4,D0.W),A1
        ADD.W   #6000,A1
        SUB.W   D1,A1
        RTS
mix     LEA     fxgun-state(A5),A0
        MOVE.W  #snd_report,D0
        BSR.S   voice
        MOVE.L  A1,A2
        MOVE.W  airclip-state(A5),D0
        BSR.S   voice
        MOVE.L  A1,A3
        MOVE.W  #snd_ground,D0
        BSR.S   voice
        LEA     fxbuf-state(A5),A0
        MOVE.W  #399,D1
mixpair MOVEQ   #-128,D0
        ADD.B   (A1)+,D0
        ADD.B   (A2)+,D0
        ADD.B   (A3)+,D0
        MOVE.B  D0,(A0)+
        MOVE.B  D0,(A0)+
        DBRA    D1,mixpair
        RTS

* Look up the SMSQ/E Sampled Sound System through the level 4 vector.
sssfind MOVE.L  $70,A3
        CMP.L   #8,A3
        BHI.S   vector
        MOVEQ   #-1,D0
        RTS
vector  MOVE.L  -(A3),A2
        CMP.L   #$53535353,-(A3)
        RTS

* Submit a 20 ms block. Handle a queue wrap without waiting for space.
enqueue LEA     fxbuf-state(A5),A0
        MOVE.W  #400,D2
        TRAP    #0
        BSR.S   sssfind
        BNE.S   pushed
pcmspace
        JSR     8(A2)                   SSS_SETM returns start and limit
        CMP.L   A2,A1
        BHS.S   pushed
pushpcm MOVE.W  (A0)+,(A1)+
        SUBQ.W  #1,D2
        BEQ.S   commitfx
        CMP.L   A2,A1
        BLO.S   pushpcm
commitfx
        MOVE.L  4(A3),A2
        JSR     12(A2)                  SSS_ADDM
        TST.W   D2
        BNE.S   pcmspace
pushed  ANDI.W  #$DFFF,SR
        MOVE.W  #400,D0
        SUB.W   D2,D0
        MOVE.W  D0,fxsent-state(A5)
        RTS
