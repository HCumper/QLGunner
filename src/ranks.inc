* Offer a name only for a new top-five score on the current difficulty.
offer   BSR     qualify
        TST.L   D0
        BEQ.S   noentry
        MOVE.W  #6,page-state(A5)
        MOVE.W  #-1,namewait-state(A5)  Start delay on first paint
        ST      nameheld-state(A5)
* Tell the Pointer Environment to deliver Enter as a character while
* entering initials. Otherwise it translates Enter and right click to DO.
        MOVE.L  linkage(A5),A0
        LEA     namewin(PC),A1
        MOVE.L  $F2(A0),4(A1)           Entire console including margins
        BRA.S   setkeys
plainkeys
        SUB.L   A1,A1                   Restore pointer keyboard controls
setkeys MOVE.L  channel(A5),A0
        MOVEQ   #$7D,D0                 IOP.SWDF
        MOVEQ   #-1,D3
        TRAP    #3
noentry RTS
namewin DC.L    0                       No subwindow list
        DC.W    0,0,0,0                 Width, height, origin
        DC.B    1,0                     sw_kflg bit 0, normal keyboard
        DS.B    10                      Other attributes and sprite pointer

* This page owns the keyboard, including the usual M and P shortcuts.
* The letter grid has two rows of thirteen 48-pixel cells.
entername
        MOVE.W  buttons(A5),D3
        MOVE.W  D0,buttons(A5)
        BNE.S   namepress
        CLR.B   nameheld-state(A5)
namepress
        CMP.W   #2,D4                   HIT and DO strokes accompany buttons
        BHI.S   typed
        TST.B   nameheld-state(A5)
        BNE.S   typed
        TST.W   namewait-state(A5)
        BNE.S   typed
        CMP.W   #1,D0
        BNE.S   typed
        CMP.W   D3,D0
        BEQ.S   typed
        CMP.W   #408,D2
        BGE.S   namebutton
        SUB.W   #282,D2
        CMP.W   #96,D2
        BHS.S   noentry
        SUB.W   #88,D1
        CMP.W   #624,D1
        BHS.S   noentry
        AND.L   #$FFFF,D1
        DIVU    #48,D1
        MOVEQ   #65,D4
        ADD.W   D1,D4
        CMP.W   #48,D2
        BLO.S   letter
        ADD.W   #13,D4
        BRA.S   letter
namebutton
        CMP.W   #452,D2
        BHS.S   noentry
        SUB.W   #166,D1
        CMP.W   #228,D1
        BLO.S   rubout
        SUB.W   #240,D1
        CMP.W   #228,D1
        BLO.S   accept
        RTS
typed   CMP.W   #10,D4
        BEQ.S   accept
        CMP.W   #13,D4
        BEQ.S   accept
        CMP.W   #8,D4
        BEQ.S   rubout
        CMP.W   #127,D4
        BEQ.S   rubout
        CMP.W   #194,D4                 QL CTRL-left
        BEQ.S   rubout
        AND.W   #$DF,D4
        CMP.W   #65,D4
        BLO.S   ignored
        CMP.W   #90,D4
        BHI.S   ignored
letter  MOVE.W  namepos-state(A5),D0
        CMP.W   #3,D0
        BHS.S   ignored
        LEA     initials-state(A5),A0
        MOVE.B  D4,0(A0,D0.W)
        ADDQ.W  #1,namepos-state(A5)
ignored RTS
rubout  TST.W   namepos-state(A5)
        BEQ.S   ignored
        SUBQ.W  #1,namepos-state(A5)
        MOVE.W  namepos-state(A5),D0
        LEA     initials-state(A5),A0
        MOVE.B  #45,0(A0,D0.W)
        RTS
accept  BSR     plainkeys
        BSR     savebest
        TST.W   active(A5)
        BPL     backtitle               End round was chosen from pause
        BRA     resume                  Continue to the game-over standings

* Display three initials, substituting a dash for any unknown character.
drawtag MOVEQ   #12,D3
        MOVE.W  #im_tag0,D4
tagtext MOVEM.L D5-D6,-(SP)
        MOVEQ   #2,D5
tagchar MOVEQ   #0,D0
        MOVE.B  (A1)+,D0
        SUB.W   #65,D0
        CMP.W   #26,D0
        BLO.S   validtag
        MOVEQ   #26,D0
validtag
        LSL.W   #2,D0
        ADD.W   D4,D0
        BSR     sprite
        ADD.W   D3,D1
        DBRA    D5,tagchar
        MOVEM.L (SP)+,D5-D6
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        RTS
levelname
        MOVE.W  skill-state(A5),D0
        LSL.W   #2,D0
        ADD.W   #im_level0,D0
        BRA     sprite

namepanel
        MOVE.W  #im_sign,D0
        MOVEQ   #60,D1
        MOVEQ   #90,D2
        BSR     sprite
        MOVE.W  #264,D1
        MOVE.W  #170,D2
        BSR.S   levelname
        MOVE.W  #522,D1
        MOVE.L  points-state(A5),D6
        MOVEQ   #12,D3
        MOVE.W  #im_digit0,D4
        BSR     longnum
        MOVE.W  #342,D1
        MOVE.W  #210,D2
        LEA     initials-state(A5),A1
        MOVEQ   #48,D3
        MOVE.W  #im_big0,D4
        BSR     tagtext
        BRA     arrow

* Read all three tables in order without changing the selected difficulty.
allscores
        MOVE.W  #im_tables,D0
        MOVEQ   #26,D1
        MOVEQ   #94,D2
        BSR     sprite
        LEA     leaders-state(A5),A3
        MOVEQ   #92,D1
        MOVEQ   #2,D6
column  MOVE.W  D6,-(SP)
        MOVE.W  #216,D2
        MOVEQ   #4,D5
scorerow
        MOVE.L  (A3)+,D6
        BEQ.S   emptyrow
        MOVE.W  D1,-(SP)
        MOVE.L  A3,A1
        BSR     drawtag
        ADD.W   #112,D1
        BSR     longnum
        MOVE.W  (SP)+,D1
emptyrow
        ADDQ.L  #4,A3
        ADD.W   #40,D2
        DBRA    D5,scorerow
        ADD.W   #242,D1
        MOVE.W  (SP)+,D6
        DBRA    D6,column
        BRA     showbtn
