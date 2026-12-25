* Separate module to exercise QLINK's external references.
        SECTION CODE
        XDEF    report
report  LEA     message(PC),A1
        MOVEQ   #finish-message,D2
        MOVEQ   #-1,D3
        MOVEQ   #7,D0           IO.SSTRG
        TRAP    #3
        RTS
message DC.B    'QMAC + QLINK OK',10
finish  EQU     *
        END
