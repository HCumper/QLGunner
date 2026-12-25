* Star Skipper. Native QPC pixels are RGB565 in little-endian order.
* Each printed letter represents one 4 x 4 tile. Dots are transparent.
        SECTION CODE
        XDEF    scenery,rocket

* Paint the static sky once. Each gradient band has 30 rows of 800 pixels.
scenery MOVE.L  A6,A0
        LEA     sky(PC),A1
        MOVEQ   #19,D2
band    MOVE.W  (A1)+,D0
        SWAP    D0
        MOVE.W  -2(A1),D0
        MOVE.W  #11999,D1
fill    MOVE.L  D0,(A0)+
        DBRA    D1,fill
        DBRA    D2,band

* Deterministic stars, with a two-pixel margin for the larger ones.
        MOVE.W  #1313,D3
        MOVE.W  #409,D4
star    BSR     random
        MULU    #796,D0
        SWAP    D0
        MOVEQ   #0,D1
        MOVE.W  D0,D1
        BSR.S   random
        MULU    #596,D0
        SWAP    D0
        MULU    #1600,D0
        ADD.W   D1,D1
        ADD.L   D1,D0
        LEA     3204(A6),A0
        ADD.L   D0,A0
        MOVE.W  #$AE62,(A0)
        CMP.W   #135,D4
        BGT.S   next
        MOVE.W  #$17AD,(A0)
        CMP.W   #35,D4
        BGT.S   next
        MOVE.W  #$9DDF,(A0)
        MOVE.W  #$9DDF,2(A0)
        MOVE.W  #$9DDF,1600(A0)
        MOVE.W  #$9DDF,1602(A0)
        CMP.W   #11,D4
        BGT.S   next
        MOVE.W  #$FFFF,(A0)
        MOVE.W  #$1FAD,-2(A0)
        MOVE.W  #$1FAD,-1600(A0)
        MOVE.W  #$1FAD,-3200(A0)
        MOVE.W  #$1FAD,3200(A0)
next    DBRA    D4,star
        MOVE.L  A6,A0
        ADD.L   #103488,A0              Planet at (544,64)
        LEA     planet(PC),A1
        MOVEQ   #48,D4
        MOVEQ   #25,D5
        MOVEQ   #8,D6
        BRA.S   blit
random  MULU    #25173,D3
        ADD.W   #13849,D3
        MOVE.W  D3,D0
        RTS

* A0 = top left. D0 = horizontal velocity, D1 = animation tick.
* The flame changes colour every four ticks. Flip by reversing the
* destination step, leaving the source data and its traversal unchanged.
rocket  LEA     ship(PC),A1
        LEA     palette(PC),A2
        MOVE.W  #$21FB,16(A2)
        BTST    #2,D1
        BEQ.S   facing
        MOVE.W  #$B9FD,16(A2)
facing  MOVEQ   #28,D4
        MOVEQ   #15,D5
        MOVEQ   #8,D6
        TST.W   D0
        BPL.S   blit
        LEA     216(A0),A0
        NEG.W   D6

* A1 = tile map. D4 = columns, D5 = rows minus one, D6 = byte step.
blit    LEA     palette(PC),A2
row     MOVE.L  A0,A3
        MOVE.W  D4,D2
        SUBQ.W  #1,D2
tile    MOVEQ   #0,D0
        MOVE.B  (A1)+,D0
        SUB.W   #65,D0
        BMI.S   skip
        ADD.W   D0,D0
        MOVE.W  0(A2,D0.W),D1
        SWAP    D1
        MOVE.W  0(A2,D0.W),D1
        MOVE.L  D1,(A3)
        MOVE.L  D1,4(A3)
        MOVE.L  D1,1600(A3)
        MOVE.L  D1,1604(A3)
        MOVE.L  D1,3200(A3)
        MOVE.L  D1,3204(A3)
        MOVE.L  D1,4800(A3)
        MOVE.L  D1,4804(A3)
skip    ADD.W   D6,A3
        DBRA    D2,tile
        LEA     6400(A0),A0
        DBRA    D5,row
        RTS

sky
        DC.W    $4400,$4400,$4500,$6508,$6508
        DC.W    $6508,$6608,$6608,$6608,$6708
        DC.W    $8708,$8710,$8710,$8810,$8810
        DC.W    $8818,$8918,$A918,$A920,$AA20
palette
        DC.W    $89FD,$C8FA,$8AC9,$BAFF,$DFBE,$DA74
        DC.W    $B04A,$FD95,$21FB,$AD39,$6610,$DF87
        DC.W    $7D26,$D80B,$DAFF,$331A,$66FE,$B151
        DC.W    $B792,$97CB,$D6F4,$F2FD,$96FF,$4C39
        DC.W    $1372,$35EC

ship    DC.B    '.......KKKK.................'
        DC.B    '.......KABCKK...............'
        DC.B    '........KABBCKK.............'
        DC.B    '........KABBBBCKKKKK........'
        DC.B    '......KKKDEEEEEEEEEFKK......'
        DC.B    '.....KGHEDDDDDKKKKDEEFKK....'
        DC.B    '...IQKGHEDDDDJKLMNKDEEBBKK..'
        DC.B    '.IQQOKGHEDDDDJPMLNKDEEBBAKK.'
        DC.B    'IQOODKGHEDDDDJNNPPKDEEBBAKKK'
        DC.B    '.IQQOKGHFEEEEFJJJJFEEEBBCKK.'
        DC.B    '...IQKGHJFFFFEEEEEEFFBCCKK..'
        DC.B    '.....KKKKJJJFFFFFFFJJJKK....'
        DC.B    '........KABBBBCKKKKKKK......'
        DC.B    '........KABBCKK.............'
        DC.B    '.......KABCKK...............'
        DC.B    '.......KKKK.................'

planet  DC.B    '................................................'
        DC.B    '.....................VVVVVV.....................'
        DC.B    '..................VVWWWWWWWWVV..................'
        DC.B    '.................VWWWWWWVVVVVVV.................'
        DC.B    '................VWWWWVVVVVVVVUUV................'
        DC.B    '...............VWWVVVVVVUUUUUVVVV.SSSSSSSSSSS...'
        DC.B    '..............VWVVVVVUUUVVVVVVVVVVSSSSSSSSSSTT..'
        DC.B    '.............VVVVVUUUVVVVVVVUUUUUUVSSSSSSWWVT...'
        DC.B    '.............VVVUUVVVVVVUUUUUUUUUUR..SZZWWWTT...'
        DC.B    '.............VUUVVVVVUUUUUUUUUUUUYY..ZZWWVT.....'
        DC.B    '............VUVVVVUUUUUUUUUUTTTTSSSRZZWWVT......'
        DC.B    '............VVVVUUUUUUUUTTTUUUYYYYSZWWVT........'
        DC.B    '............VVUUUUUUUTTTUUUTTSSSSZWWWT..........'
        DC.B    '..........SSVUUUUUUTTUUUTTTTSSSZWWVT............'
        DC.B    '........SSSSVUUUUTTUUTTTTTSSSZWWVTYR............'
        DC.B    '......SSSSSSVUUTTUUTTTTTTSZWWWTYYYYR............'
        DC.B    '.....SSSSSS..TTUUTTTTTTZWWWVTYYSSXX.............'
        DC.B    '...SSSSSSSZ..VUTTTTZZWWWVTYSSSSXXXR.............'
        DC.B    '...SSSSWWZZZZZZZWWWWVTYYSSSYYXXXXXR.............'
        DC.B    '..SSVWWWWWWWWWWWVTTYYSSSYYYXXXXXXR..............'
        DC.B    '...TTVVVVVVVTT.RSSYSSYYYYXXXXXXXR...............'
        DC.B    '................RYSYYYYXXXXXXXXR................'
        DC.B    '.................RYYYXXXXXXXXXR.................'
        DC.B    '..................RRXXXXXXXXRR..................'
        DC.B    '.....................RRRRRR.....................'
        DC.B    '................................................'
        END
