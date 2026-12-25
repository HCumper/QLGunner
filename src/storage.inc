* The file family is fixed for the lifetime of a job. Tests use a
* separate device mapping and distinct names, even on a standalone job.
initfiles
        LEA     livebase(PC),A0
        TST.L   capture(A5)
        BEQ.S   livepath
        LEA     testbase(PC),A0
livepath
        LEA     primary-state(A5),A1
        LEA     endings(PC),A2
        MOVEQ   #4,D7
makepath
        MOVE.L  A0,A3
        MOVE.W  (A3)+,D0
        MOVE.W  D0,D1
        ADD.W   (A2)+,D1
        MOVE.W  D1,(A1)+
        MOVE.L  A1,-(SP)
        SUBQ.W  #1,D0
basebyte
        MOVE.B  (A3)+,(A1)+
        DBRA    D0,basebyte
        MOVEQ   #5,D0
endbyte MOVE.B  (A2)+,(A1)+
        DBRA    D0,endbyte
        MOVE.L  (SP)+,A1
        TST.W   qmode-state(A5)
        BEQ.S   dospath
        MOVE.L  #$77696E32,(A1)
        BRA.S   nextpath
dospath TST.L   capture(A5)
        BNE.S   nextpath
        TST.L   summary-state(A5)
        BNE.S   nextpath
        MOVE.B  #49,3(A1)
nextpath
        LEA     22(A1),A1
        DBRA    D7,makepath
        RTS
livebase DC.W   11
        DC.B    'dos2_gunner',0
testbase DC.W   9
        DC.B    'dos2_test',0
endings DC.W    6
        DC.B    'boards'
        DC.W    6
        DC.B    'backup'
        DC.W    5
        DC.B    'stage',0
        DC.W    5
        DC.B    'bad00',0
        DC.W    6
        DC.B    'scores'

fileopen
        MOVEQ   #1,D0
        MOVEQ   #-1,D1
        TRAP    #2
        TST.L   D0
        RTS

* Validate in scratch memory. Only an EOF or a format violation means
* damage. A device or sharing error is never permission to replace data.
corrupt EQU     -100
readset MOVEQ   #1,D3
        BSR.S   fileopen
        BNE     readret
        LEA     diskbuf-state(A5),A1
        MOVEQ   #124,D2
        MOVEQ   #-1,D3
        MOVEQ   #3,D0
        TRAP    #3
        CMP.L   #-10,D0
        BEQ.S   shortset
        TST.L   D0
        BNE.S   readclose
        CMP.W   #124,D1
        BNE.S   shortset
        MOVEQ   #1,D0                   IOB.FBYT must report EOF
        MOVEQ   #-1,D3
        TRAP    #3
        CMP.L   #-10,D0
        BEQ.S   exact
        TST.L   D0
        BNE.S   readclose
shortset
        MOVEQ   #corrupt,D0
readclose
        BRA     endio
exact   BSR     closefile
        TST.L   D0
        BNE.S   readret
        LEA     diskbuf-state(A5),A1
        CMP.L   #$41414732,(A1)+
        BNE.S   badset
        MOVEQ   #2,D2
tableck MOVE.L  #99999999,D0
        MOVEQ   #4,D1
rowck   CMP.L   (A1),D0
        BLO.S   badset
        MOVE.L  (A1)+,D0
        BNE.S   tagck
        CMP.L   #$2D2D2D00,(A1)        Older AAG1 imports used dashes
        BEQ.S   tagck
        TST.L   (A1)+
        BNE.S   badset
        BRA.S   rownext
tagck   MOVEQ   #2,D3
charck  MOVE.B  (A1)+,D4
        CMP.B   #45,D4
        BEQ.S   charok
        CMP.B   #65,D4
        BLO.S   badset
        CMP.B   #90,D4
        BHI.S   badset
charok  DBRA    D3,charck
        TST.B   (A1)+
        BNE.S   badset
rownext DBRA    D1,rowck
        DBRA    D2,tableck
        MOVEQ   #0,D0
readret RTS
badset  MOVEQ   #corrupt,D0
        RTS

loadbest
        BSR     wipe
        CLR.W   fileerr-state(A5)
        LEA     primary-state(A5),A0
        BSR     readset
        BEQ.S   adopt
        CMP.L   #-7,D0
        BEQ.S   trybackup
        MOVE.W  #3,fileerr-state(A5)
        CMP.L   #corrupt,D0
        BEQ.S   trybackup
        MOVE.W  #4,fileerr-state(A5)
trybackup
        LEA     backup-state(A5),A0
        BSR     readset
        BEQ.S   recovered
        CMP.L   #-7,D0
        BEQ     importold
        CMP.L   #corrupt,D0
        BEQ.S   badbackup
        MOVE.W  #4,fileerr-state(A5)    I/O error or sharing conflict
        BRA     importold
badbackup
        MOVE.W  #3,fileerr-state(A5)
        BRA     importold
recovered
        MOVE.W  #2,fileerr-state(A5)
adopt   LEA     diskbuf-state(A5),A0
        LEA     scores-state(A5),A1
        MOVEQ   #30,D0
copyset MOVE.L  (A0)+,(A1)+
        DBRA    D0,copyset
        RTS

* Fully write and read back the candidate before moving any valid file.
* The backup remains readable if execution stops between the two renames.
storebest
        LEA     primary-state(A5),A0
        BSR     readset
        BEQ.S   combine
        CMP.L   #-7,D0
        BEQ.S   fallback
        CMP.L   #corrupt,D0
        BNE     savefail
fallback
        LEA     backup-state(A5),A0
        BSR     readset
        BNE.S   stageit
combine BSR     mergedisk
stageit LEA     staging-state(A5),A0
        BSR     writecheck
        BNE     savefail
        LEA     primary-state(A5),A0
        BSR     readset
        BEQ.S   rotate
        CMP.L   #-7,D0
        BEQ.S   firstsave
        CMP.L   #corrupt,D0
        BNE     savefail
        LEA     primary-state(A5),A0
        BSR     preserve
        BNE     savefail
firstsave
        LEA     backup-state(A5),A0
        BSR     readset
        BEQ.S   publishset
        CMP.L   #-7,D0
        BEQ.S   seedbackup
        CMP.L   #corrupt,D0
        BNE.S   savefail
        LEA     backup-state(A5),A0
        BSR     preserve
        BNE.S   savefail
seedbackup
        LEA     backup-state(A5),A0
        BSR.S   writecheck
        BNE.S   savefail
        BRA.S   publishset
rotate  LEA     backup-state(A5),A0
        BSR     readset
        BEQ.S   dropold
        CMP.L   #-7,D0
        BEQ.S   moveold
        CMP.L   #corrupt,D0
        BNE.S   savefail
        LEA     backup-state(A5),A0
        BSR     preserve
        BNE.S   savefail
        BRA.S   moveold
dropold LEA     backup-state(A5),A0
        MOVEQ   #4,D0                   IOA.DELF
        TRAP    #2
        TST.L   D0
        BNE.S   savefail
moveold LEA     primary-state(A5),A0
        LEA     backup-state(A5),A1
        BSR     renameit
        BNE.S   savefail
publishset
        LEA     staging-state(A5),A0
        LEA     primary-state(A5),A1
        BSR     renameit
        BNE.S   savefail
        LEA     primary-state(A5),A0
        BSR.S   matches
        BNE.S   savefail
        CLR.L   fileerr-state(A5)       Also clear unsaved
        RTS
savefail
        MOVE.W  #1,fileerr-state(A5)
        MOVE.W  #250,retryin-state(A5)
        RTS

writecheck
        MOVE.L  A0,-(SP)
        MOVEQ   #3,D3
        BSR     fileopen
        BNE.S   writeend
        LEA     scores-state(A5),A1
        MOVEQ   #124,D2
        MOVEQ   #-1,D3
        MOVEQ   #7,D0
        TRAP    #3
        TST.L   D0
        BNE.S   written
        CMP.W   #124,D1
        BEQ.S   written
        MOVEQ   #-1,D0
written BSR     endio
writeend
        MOVE.L  (SP)+,A0
        TST.L   D0
        BNE.S   matchend
matches BSR     readset
        BNE.S   matchend
        LEA     scores-state(A5),A0
        LEA     diskbuf-state(A5),A1
        MOVEQ   #30,D1
cmpdata CMPM.L  (A0)+,(A1)+
        BNE.S   badcopy
        DBRA    D1,cmpdata
        MOVEQ   #0,D0
matchend RTS
badcopy MOVEQ   #-1,D0
        RTS

* A failed quarantine leaves the original untouched. Never reuse a name.
preserve
        MOVE.L  A0,-(SP)
        LEA     badfile-state(A5),A1
        MOVE.W  (A1),D0
        ADD.W   D0,A1
        MOVE.L  A1,-(SP)
        MOVE.B  #48,(A1)
        MOVE.B  #48,1(A1)
trybad  MOVE.L  4(SP),A0
        LEA     badfile-state(A5),A1
        BSR.S   renameit
        CMP.L   #-8,D0
        BNE.S   kept
        MOVE.L  (SP),A1
        ADDQ.B  #1,1(A1)
        CMP.B   #58,1(A1)
        BLO.S   trybad
        MOVE.B  #48,1(A1)
        ADDQ.B  #1,(A1)
        CMP.B   #58,(A1)
        BLO.S   trybad
kept    ADDQ.L  #8,SP
        TST.L   D0
        RTS
renameit
        MOVE.L  A1,-(SP)
        MOVEQ   #0,D3
        BSR     fileopen
        MOVE.L  (SP)+,A1
        TST.L   D0
        BNE.S   renret
        MOVEQ   #$4A,D0                 IOF.RNAM
        MOVEQ   #-1,D3
        TRAP    #3
endio   MOVE.L  D0,-(SP)
        BSR     closefile
        MOVE.L  (SP)+,D1
        TST.L   D1
        BEQ.S   renret
        MOVE.L  D1,D0
renret  TST.L   D0
        RTS
