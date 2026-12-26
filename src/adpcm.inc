* Mono IMA WAV data, 10 kHz, no RIFF wrapper. Each 1024-byte block
* starts with a signed little-endian predictor, step index and zero.
* Consume 200 samples per call. D7 belongs to the queue refill loop.
initadp MOVE.L  A0,tunech-state(A5)
        MOVE.W  #1,adpmode-state(A5)
        CLR.L   adpleft-state(A5)       Reset nibble count and last sample
        RTS

decodeadp
        LEA     fxbuf-state(A5),A3
        MOVE.L  A4,A2
        ADD.L   im_ima(A4),A2
        MOVE.W  #199,D6
        MOVE.W  adpleft-state(A5),D5
        MOVE.W  adprow-state(A5),D4
        MOVE.W  adplast-state(A5),D2
        EXT.L   D2
        LEA     adpbuf+1024-state(A5),A1
        MOVE.W  D5,D0
        ADDQ.W  #1,D0
        LSR.W   #1,D0
        SUB.W   D0,A1
adpnext TST.W   D5
        BNE.S   nibble
* A predictor is itself the first sample. Block boundaries can fall
* anywhere in the output buffer, including partway through a loop.
        MOVEM.L D2/A2-A3,-(SP)
        BSR     readchunk
        MOVEM.L (SP)+,D2/A2-A3
        BNE     adperr
        LEA     adpbuf-state(A5),A1
        MOVE.W  (A1)+,D1
        ROR.W   #8,D1
        EXT.L   D1
        MOVEQ   #0,D4
        MOVE.B  (A1)+,D4
        CMP.W   #88,D4
        BHI.S   adperr
        TST.B   (A1)+
        BNE.S   adperr
        LSL.W   #7,D4
        MOVE.W  #2040,D5
        BRA.S   adpemit

nibble  MOVEQ   #0,D3
        BTST    #0,D5
        BNE.S   highcode
        MOVE.B  (A1),D3
        AND.W   #15,D3
        BRA.S   adplook
highcode
        MOVE.B  (A1)+,D3
        LSR.W   #4,D3
adplook SUBQ.W  #1,D5
        LSL.W   #3,D3
        ADD.W   D4,D3
        MOVE.W  4(A2,D3.W),D4
        MOVE.L  0(A2,D3.W),D1
        ADD.L   D2,D1
        CMP.L   #32767,D1
        BLE.S   lower
        MOVE.L  #32767,D1
        BRA.S   adpemit
lower   CMP.L   #-32768,D1
        BGE.S   adpemit
        MOVE.L  #-32768,D1
* Linear interpolation doubles the rate. Convert to unsigned 8-bit
* stereo only after interpolation, retaining the full predictor.
adpemit ADD.L   D1,D2
        ASR.L   #1,D2
        LSR.W   #8,D2
        EORI.B  #$80,D2
        MOVE.B  D2,(A3)+
        MOVE.B  D2,(A3)+
        MOVE.L  D1,D2
        LSR.W   #8,D1
        EORI.B  #$80,D1
        MOVE.B  D1,(A3)+
        MOVE.B  D1,(A3)+
        DBRA    D6,adpnext
        MOVE.W  D5,adpleft-state(A5)
        MOVE.W  D4,adprow-state(A5)
        MOVE.W  D2,adplast-state(A5)
        MOVEQ   #0,D0
        RTS
adperr  MOVEQ   #-1,D0
        RTS
