* A1 points to a high jet starting at the edge with no fractional carry.
* Allow more crossing time at the lower opening speed on Easy.
stealthplan
        MOVE.W  4(A1),D1
        BPL.S   eastjet
        NEG.W   D1
eastjet MULU    #reveal,D1
        MOVE.W  pace(A5),D2
        ADD.W   #550,D2
        TST.W   skill-state(A5)
        BNE.S   jetcap
        ADD.W   #200,D2
jetcap  CMP.W   toppace-state(A5),D2
        BLE.S   speedok
        MOVE.W  toppace-state(A5),D2
speedok MULU    D2,D1
        DIVU    #normal,D1
        ADD.W   #46,D1
        MOVE.W  #800,D0
        SUB.W   D1,D0
        SUB.W   D1,D0
        MULU    seed(A5),D0             Reuse this pass's random draw
        SWAP    D0
        ADD.W   D1,D0
        MOVE.W  D0,12(A1)

* Predict the exact crossing once per pass. Count down the remaining
* distance in scaled pixels using the same acceleration as airclock.
        SUB.W   (A1),D0
        MULS    #normal,D0
        MOVE.W  4(A1),D1
        BPL.S   predict
        NEG.W   D1
        NEG.L   D0
predict MOVE.W  pace(A5),D2
        MOVEQ   #reveal,D3
forecast
        CMP.W   toppace-state(A5),D2
        BGE.S   advancejet
        ADDQ.W  #1,D2
advancejet
        MOVE.W  D1,D4
        MULU    D2,D4
        ADDQ.W  #1,D3
        SUB.L   D4,D0
        BGT.S   forecast
        MOVE.W  D3,16(A1)
        RTS
