* The scheduler passes the number of unaccounted 20 ms polls in D3.
* A0 points at the link. Only the scheduler writes the wrapping counter.
* Register a close routine on the job's own landscape allocation first.
* SMSQ/E calls it before freeing the job even on an external forced exit.
clockon LEA     clockdrv(PC),A0
        LEA     releaseclock(PC),A1
        MOVE.L  A1,12(A0)               chp_orel
        MOVE.L  back(A5),A1
        MOVE.L  A0,-12(A1)              chp_drlk - chp.len
        LEA     shdlink(PC),A0
        LEA     count50(PC),A1
        MOVE.L  A1,4(A0)
        MOVEQ   #$1E,D0                 SMS.LSHD
        TRAP    #1
        MOVE.W  pulse-state(A5),sampled-state(A5)
        RTS
count50 ADD.W   D3,8(A0)
        RTS

clockoff
        LEA     shdlink(PC),A0
        TST.L   4(A0)
        BEQ.S   nohook
        MOVEQ   #$1F,D0                 SMS.RSHD
        TRAP    #1
        CLR.L   shdlink-state+4(A5)
        MOVE.L  back(A5),A0
        CLR.L   -12(A0)
nohook  RTS

* In the forced-removal path A6 points to system variables and A0 to
* the allocation header. Use kernel vectors here, never nested traps.
releaseclock
        MOVE.L  A0,-(SP)
        LEA     shdlink(PC),A0
        LEA     $40(A6),A1              sys_shdl
        MOVE.W  $D4,A2                  mem.rlst
        JSR     (A2)
        MOVE.L  (SP)+,A0
        MOVE.W  $C2,A2                  mem.rchp
        JMP     (A2)

* Yield only when caught up. Bound a single batch after a long stall.
elapsed MOVE.W  pulse-state(A5),D0
        MOVE.W  D0,D1
        SUB.W   sampled-state(A5),D1
        BNE.S   consume
        MOVEQ   #8,D0                   SMS.SSJB
        MOVEQ   #-1,D1
        MOVEQ   #1,D3
        SUB.L   A1,A1
        TRAP    #1
        BRA.S   elapsed
consume MOVE.W  D0,sampled-state(A5)
        CMP.W   #50,D1
        BLS.S   batch
        MOVEQ   #50,D1
batch   MOVE.W  D1,steps-state(A5)
        RTS
