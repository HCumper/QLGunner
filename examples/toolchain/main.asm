* Original QDOS toolchain test. With a channel supplied by EW, write a message.
        SECTION CODE
        XREF    report
base    BRA.S   start
        DS.B    6-(*-base)
        DC.W    $4AFB,6
        DC.B    'QLGame'
start   MOVEQ   #0,D0
        TST.W   (A7)
        BEQ.S   done
        MOVE.L  2(A7),A0
        BSR     report
done    MOVE.L  D0,D3
        MOVEQ   #-1,D1
        MOVEQ   #5,D0           MT.FRJOB
        TRAP    #1
        END
