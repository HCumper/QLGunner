* Stream the optional recording in 20 ms blocks using the effects buffer.
* Only the title page owns this stream. Leave the game effects alone.
titleaudio
        CMP.W   #1,page-state(A5)
        BNE     stoptune
        TST.W   muted-state(A5)
        BNE     stoptune
        MOVE.L  tunech-state(A5),D0
        BEQ.S   musicopen
        CMP.L   #-1,D0
        BEQ.S   musicend
        BRA.S   musicrun
musicopen
        BSR     pending
        TST.L   D0
        BMI.S   nomusic
        LEA     tunename(PC),A0
        BSR     openpcm
        BNE.S   nomusic
        MOVE.L  A0,tunech-state(A5)
musicrun
        MOVE.W  muloops-state(A5),D7
musicfill
        TST.L   capture(A5)
        BNE.S   musicread               One block per scripted frame
        BSR     pending
        TST.L   D0
        BMI.S   badmusic
        CMP.L   mulimit-state(A5),D0
        BHI.S   musicend
musicread
        BSR.S   readpcm
        BEQ.S   musicout
        CMP.L   #-10,D0                 ERR.EF, rewind once at EOF
        BNE.S   badmusic
        TST.W   D1                      A partial block is a damaged stream
        BNE.S   badmusic
        MOVEQ   #$42,D0                 IOF.POSA
        MOVEQ   #0,D1
        MOVEQ   #1,D3                   Allow at most one tick for a seek
        TRAP    #3
        TST.L   D0
        BNE.S   badmusic
        BSR.S   readpcm
        BNE.S   badmusic
musicout
        BSR     enqueue
        CMP.W   #400,fxsent-state(A5)
        BNE.S   badmusic
        TST.L   capture(A5)
        BNE.S   musicend
        DBRA    D7,musicfill
musicend
        RTS
badmusic
        BSR.S   stoptune
nomusic MOVE.L  #-1,tunech-state(A5)    Avoid repeated opens every frame
        RTS

readpcm MOVE.L  tunech-state(A5),A0
        LEA     fxbuf-state(A5),A1
        MOVEQ   #0,D1
        MOVE.W  #800,D2
        MOVEQ   #1,D3                   Abandon slow reads, keep input responsive
        MOVEQ   #3,D0                   IOB.FMUL
        TRAP    #3
        TST.L   D0
        BNE.S   musicend
        CMP.W   #800,D1
        RTS

stoptune
        MOVE.L  tunech-state(A5),D0
        BEQ.S   musicend
        CMP.L   #-1,D0
        BEQ.S   musicend
        MOVE.L  D0,A0
        CLR.L   tunech-state(A5)
        BSR     closefile
flushpcm
        CLR.W   fxsent-state(A5)
        TRAP    #0
        BSR     sssfind
        BNE.S   musicoff
        JSR     $10(A2)                 SSS_KILL, discard queued samples
musicoff
        ANDI.W  #$DFFF,SR
        RTS

openpcm TST.W   qmode-state(A5)
        BEQ.S   pcmio
        MOVE.L  #$77696E31,2(A0)        win1 instead of dos1
pcmio   MOVEQ   #1,D0                   IOA.OPEN, shared read
        MOVEQ   #-1,D1
        MOVEQ   #1,D3
        TRAP    #2
        TST.L   D0
        RTS

tunename DC.W   13
        DC.B    'dos1_titlepcm',0
