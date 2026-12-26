* Exercise the real update routine at the start, midpoint, cap and well
* beyond the cap. Fast-forward only the pace clock between test formations.
pacetest
        MOVEQ   #0,D0
        BSR     sample
        MOVE.W  #ramp/2,D0
        BSR     sample
        MOVE.W  #ramp,D0
        BSR     sample
        MOVE.W  #ramp*2,D0
        BSR.S   sample
        MOVE.W  #339,D1
        BSR     bombtest
        MOVE.W  #340,D1
        BSR     bombtest
        BSR     stealthtest
        BSR     scoretest
        BSR     wavetest
        BSR     repairtest
        BSR     crashtest
        BSR     flighttest
        BSR     heavytest
        BSR     raidtest
        BSR     skytest
        BSR     loadbest
        BSR     menutest
* Run the original flight and collision regression with a full reserve.
        MOVE.W  #ramp,D0
        MOVE.W  #813,seed(A5)           Moving bombs land on all four guns
        BSR.S   seeded
        MOVE.W  #7,wave-state(A5)
        MOVE.W  #maxraid,airleft-state(A5)
        MOVE.W  #maxraid,raidsize-state(A5)
        RTS
prepare MOVE.W  #383,seed(A5)
seeded  MOVE.W  D0,-(SP)
        BSR     newgame
        CLR.W   buttons(A5)
        MOVE.W  (SP)+,D5
        BRA.S   checktime
advance BSR     airclock
checktime
        DBRA    D5,advance
        RTS

sample  BSR.S   prepare
        MOVEQ   #1,D0
        MOVE.W  #300,D1
        MOVE.W  #360,D2
        BSR     controls
        MOVEQ   #0,D0
        BSR     controls
        MOVEQ   #1,D4
        MOVEQ   #49,D5
runstep BSR     update
        CMP.W   #46,D5
        BNE.S   later
        MOVE.W  shots+12(A5),D4         Shell y after four frames
later   DBRA    D5,runstep
        LEA     readings(PC),A1
        MOVE.W  D4,(A1)+
        MOVE.W  pace(A5),(A1)+
        MOVE.W  planes(A5),(A1)+        Eastbound jet
        MOVE.W  planes+plen(A5),(A1)+   Westbound jet
        MOVE.W  planes+(5*plen)(A5),(A1)+
        MOVE.W  bombs+4(A5),(A1)+       First bomb y
        MOVE.W  drops(A5),(A1)+
        MOVE.W  bombs+2(A5),(A1)+       Drift at each game pace
        LEA     readings(PC),A1
        MOVEQ   #16,D2
        BRA     write
readings DS.W   8

* At full speed the first bomb passes (293,333) on update 36.
* Burst at the edge of the radius, then repeat one pixel farther away.
bombtest
        MOVE.W  D1,-(SP)
        MOVE.W  #ramp,D0
        BSR     prepare
        MOVEQ   #27,D5
before  BSR     update
        DBRA    D5,before
        MOVE.W  (SP)+,D1
        MOVE.W  #333,D2
        MOVEQ   #1,D0
        BSR     controls
        MOVEQ   #7,D5
flight  BSR     update
        DBRA    D5,flight
        LEA     bombs(A5),A1
        MOVEQ   #6,D2                   Age, x, y at burst
        BSR     write
        MOVEQ   #33,D5
after   BSR     update
        DBRA    D5,after
        LEA     damage(A5),A1           Gun 02 would be lost on update 62
        MOVEQ   #2,D2
        BRA     write

* Isolate one returning jet in each direction. Record the actual canopy
* pixel and drop count every frame, independently of the stealth timer.
stealthtest
        MOVEQ   #0,D0
        BSR     prepare
        LEA     planes(A5),A3
        MOVE.W  #845,(A3)
        MOVE.W  #399,D5
        BSR.S   flytrial
        MOVE.W  #ramp,D0
        BSR     prepare
        LEA     planes+plen(A5),A3
        MOVE.W  #-45,(A3)
        MOVE.W  #169,D5
flytrial
        MOVE.W  #8,airleft-state(A5)
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D0
park    MOVE.W  #1000,8(A1)
        LEA     plen(A1),A1
        DBRA    D0,park
        CLR.W   8(A3)
        MOVE.W  #lowgap,jetwait(A5)
trial   BSR     update
        MOVEM.L D5/A3,-(SP)
        BSR     paint
        MOVEM.L (SP)+,D5/A3
        MOVEQ   #0,D1
        MOVE.W  (A3),D1
        ADD.W   #12,D1
        TST.W   4(A3)
        BPL.S   canopy
        SUB.W   #26,D1
canopy  LEA     readings(PC),A1
        MOVE.W  drops(A5),(A1)
        CLR.W   2(A1)
        CMP.W   #799,D1
        BHI.S   record
        MOVE.W  2(A3),D0
        SUBQ.W  #6,D0
        MULU    #stride,D0
        ADD.W   D1,D1
        ADD.L   D1,D0
        MOVE.W  0(A6,D0.L),2(A1)
record  MOVEQ   #4,D2
        BSR     write
        DBRA    D5,trial
        RTS

* Two jets, one with a bomb still aboard, and one falling bomb in a burst.
* The already exploding targets must not count a second time.
scoretest
        MOVEQ   #0,D0
        BSR     prepare
        MOVE.W  #300,planes(A5)
        MOVE.W  #600,planes+12(A5)
        MOVE.W  #300,planes+plen(A5)
        MOVE.W  #-1,planes+plen+12(A5)
        MOVE.W  #1,bombs(A5)
        MOVE.W  #300,bombs+2(A5)
        MOVE.W  #120,bombs+4(A5)
        MOVEQ   #1,D5
salvo   LEA     shots(A5),A0
        TST.W   D5
        BNE.S   first
        LEA     slen(A0),A0
first   MOVE.W  #1,(A0)
        MOVE.W  #300,4(A0)
        MOVE.W  #120,6(A0)
        MOVE.W  #1,8(A0)
        ADDQ.W  #1,fired(A5)
        BSR     update
        BSR.S   stats
        DBRA    D5,salvo
        BRA.S   bombchain
stats   LEA     points-state(A5),A1
        MOVEQ   #16,D2
        BRA     write

* Seven isolated bomb interceptions exercise the streak cap. Use synthetic
* shells due to burst this frame so this trial is independent of reloading.
bombchain
        MOVEQ   #0,D0
        BSR     prepare
        MOVEQ   #6,D5
chain   MOVE.W  #1,bombs(A5)
        MOVE.W  #300,bombs+2(A5)
        MOVE.W  #120,bombs+4(A5)
        MOVE.W  #1,shots(A5)
        MOVE.W  #300,shots+4(A5)
        MOVE.W  #120,shots+6(A5)
        MOVE.W  #1,shots+8(A5)
        ADDQ.W  #1,fired(A5)
        BSR     update
        DBRA    D5,chain
        BRA.S   stats

* The last bomb is still falling when all six planes leave. It hits gun 01
* one tick later. Check the full countdown, firing lock and gun selection.
wavetest
        MOVE.W  #ramp,D0
        BSR     prepare
        MOVE.W  #4,damage(A5)
        MOVE.L  #repair,gunwait+8(A5)
        BSR     exitall
        MOVE.W  #1,bombs(A5)
        MOVE.W  #100,bombs+2(A5)
        MOVE.W  #506,bombs+4(A5)
        BSR     update
        BSR.S   waveview
        BSR     update
        BSR.S   waveview
        MOVEQ   #1,D0
        MOVE.W  #300,D1
        MOVE.W  #120,D2
        BSR     controls
        MOVEQ   #2,D0
        BSR     controls
        MOVE.W  #148,D5
resting BSR     update
        DBRA    D5,resting
        BSR.S   waveview
        BSR     update
        BSR.S   waveview
* Fly seven complete waves. Remove each released bomb before it falls,
* leaving real arrivals, lane turnover and the 18-plane cap under test.
        MOVEQ   #6,D4
testwave
        MOVE.W  D4,-(SP)
        CLR.W   drops(A5)
        MOVE.W  #5000,D5
testair BSR     update
        LEA     bombs(A5),A0
        MOVEQ   #nBombs-1,D0
disarm  CLR.W   (A0)
        LEA     blen(A0),A0
        DBRA    D0,disarm
        TST.W   rest-state(A5)
        DBNE    D5,testair
        LEA     drops(A5),A1
        MOVEQ   #2,D2
        BSR     write
        BSR     stats
        MOVE.W  #149,D5
nextgap BSR     update
        DBRA    D5,nextgap
        MOVE.W  (SP)+,D4
        DBRA    D4,testwave
        BRA.S   finalbomb

waveview
        BSR     paint
        BSR     stats
        LEA     rest-state(A5),A1
        MOVEQ   #6,D2
        BSR     write
        BRA     snapshot

* Put each plane beyond its outgoing edge.
exitall LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D0
flyout  MOVE.W  #900,(A1)
        TST.W   4(A1)
        BPL.S   further
        MOVE.W  #-100,(A1)
further
        LEA     plen(A1),A1
        DBRA    D0,flyout
        RTS

* A shot after the last aircraft exits can still protect all four guns.
finalbomb
        MOVE.W  #ramp,D0
        BSR     prepare
        BSR.S   exitall
        MOVE.W  #1,bombs(A5)
        MOVE.W  #300,bombs+2(A5)
        MOVE.W  #448,bombs+4(A5)
        BSR     update
        MOVEQ   #1,D0
        MOVE.W  #300,D1
        MOVE.W  #460,D2
        BSR     controls
        BSR     update
        BSR     update
        BSR     stats
        MOVE.W  #149,D5
reloadgap
        BSR     update
        DBRA    D5,reloadgap
        BRA     stats

* Stagger two losses by 50 frames. Another hit on the first wreck must
* not delay it. Observe both timers and fire the moment gun 02 returns.
repairtest
        MOVEQ   #0,D0
        BSR     prepare
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D0
holdair MOVE.W  #4000,8(A1)
        LEA     plen(A1),A1
        DBRA    D0,holdair
        MOVE.W  #1,bombs(A5)
        MOVE.W  #300,bombs+2(A5)
        MOVE.W  #510,bombs+4(A5)
        MOVEQ   #49,D5
waitone BSR     update
        DBRA    D5,waitone
        MOVE.W  #1,bombs(A5)
        MOVE.W  #510,bombs+4(A5)
        MOVE.W  #1,bombs+blen(A5)
        MOVE.W  #500,bombs+blen+2(A5)
        MOVE.W  #510,bombs+blen+4(A5)
        MOVE.W  #repair-51,D5
waittwo BSR     update
        DBRA    D5,waittwo
        BSR.S   gunstats
        BSR     update
        BSR.S   gunstats
        BSR     nextgun
        BSR     nextgun
        MOVEQ   #1,D0
        MOVE.W  #300,D1
        MOVE.W  #300,D2
        BSR     controls
        BSR.S   gunstats
        MOVEQ   #49,D5
waitend BSR     update
        DBRA    D5,waitend
        BSR.S   gunstats
* Gun 02's second and third losses, plus a first loss for gun 01.
        BSR.S   again
        BSR.S   gunstats
        MOVE.W  #repair+extra-1,D5
waitmore BSR    update
        DBRA    D5,waitmore
        MOVE.W  #1,bombs+blen(A5)
        MOVE.W  #100,bombs+blen+2(A5)
        MOVE.W  #510,bombs+blen+4(A5)
        BSR.S   again
        BRA.S   gunstats
again   MOVE.W  #1,bombs(A5)
        MOVE.W  #300,bombs+2(A5)
        MOVE.W  #510,bombs+4(A5)
        BRA     update
gunstats
        LEA     active(A5),A1
        MOVEQ   #8,D2
        BSR     write
        LEA     gunwait(A5),A1
        MOVEQ   #16,D2
        BRA     write

* Last aircraft of a wave. A hit must cancel the planned release and
* keep the clear screen back until the wreck has actually crashed.
crashtest
        MOVE.W  #ramp,D0
        BSR     prepare
        MOVE.W  #1,airleft-state(A5)
        LEA     planes+plen(A5),A1
        MOVEQ   #nplanes-2,D0
retired MOVE.W  #-1,8(A1)
        LEA     plen(A1),A1
        DBRA    D0,retired
        MOVE.W  #300,planes(A5)
        MOVE.W  #360,planes+12(A5)
        MOVE.W  #1,fired(A5)
        MOVE.W  #1,shots(A5)
        MOVE.W  #1,shots+8(A5)
        MOVE.W  #306,shots+4(A5)
        MOVE.W  #96,shots+6(A5)
        MOVEQ   #62,D5
descent BSR     update
        DBRA    D5,descent
        BSR.S   diveinfo
        BSR     update
        BSR.S   diveinfo
        MOVEQ   #5,D5
impact  BSR     update
        DBRA    D5,impact
diveinfo
        LEA     falls(A5),A1
        MOVEQ   #8,D2
        BSR     write
        LEA     drops(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     rest-state(A5),A1
        MOVEQ   #2,D2
        BSR     write
        BRA     stats

* Sample wave 2 while accelerating, then knock down the lower wingman
* (normally a biplane slot) before release. Verify the others fly on.
flighttest
        MOVEQ   #0,D0
        MOVEQ   #1,D1
        MOVE.W  #299,D5
        BSR.S   viewflight
        MOVEQ   #1,D0
        MOVE.W  #206,D1
        MOVE.W  #282,D2
        BSR     controls
        MOVEQ   #10,D5
winghit BSR     update
        DBRA    D5,winghit
        BSR     stats
        LEA     planes+(2*plen)(A5),A1
        MOVEQ   #3*plen,D2
        BSR     write
        MOVE.W  #ramp,D0
        MOVEQ   #4,D1
        MOVEQ   #89,D5
        BSR.S   viewflight
        MOVE.W  #ramp,D0
        MOVEQ   #7,D1
        MOVE.W  #199,D5
viewflight
        MOVEM.L D1/D5,-(SP)
        BSR     prepare
        MOVEM.L (SP)+,D1/D5
        MOVE.W  D1,wave-state(A5)
        ADD.W   D1,D1
        ADDQ.W  #6,D1
        MOVE.W  D1,raidsize-state(A5)
        MOVE.W  D5,-(SP)
        BSR     nextflight
        MOVE.W  #1,rest-state(A5)
        BSR     pausewave
        MOVE.W  (SP)+,D5
vframe  BSR     update
        DBRA    D5,vframe
        BSR     paint
        BRA     snapshot

* Real shells from gun 02. Allow the damaged eastbound bomber to finish,
* stop the westbound one after two drops, then prevent all five releases.
heavytest
        MOVEQ   #2,D1
        BSR.S   heavysetup
        MOVEQ   #79,D5
        BSR     heavywait
        BSR     heavyview
        MOVE.W  #208,D1
        BSR     firehigh
        MOVEQ   #95,D5
        BSR     heavywait
        BSR     heavyview
        MOVEQ   #5,D1
        BSR.S   heavysetup
        MOVEQ   #79,D5
        BSR     heavywait
        MOVE.W  #577,D1
        BSR     firehigh
        MOVEQ   #74,D5
        BSR.S   heavywait
        MOVE.W  #360,D1
        MOVE.W  #188,D2
        BSR.S   takeaim
        MOVEQ   #31,D5
        BSR.S   heavywait
        BSR     heavyview
        MOVEQ   #2,D1
        BSR.S   heavysetup
        MOVEQ   #29,D5
        BSR.S   heavywait
        MOVEQ   #70,D1
        BSR.S   firehigh
        MOVEQ   #49,D5
        BSR.S   heavywait
        MOVE.W  #208,D1
        BSR.S   firehigh
        MOVEQ   #29,D5
        BSR.S   heavywait
        BRA.S   heavyview
heavysetup
        MOVE.W  D1,-(SP)
        MOVE.W  #ramp,D0
        BSR     prepare
        MOVE.W  (SP)+,D1
isolate
        MOVE.W  D1,wave-state(A5)
        ADD.W   D1,D1
        ADDQ.W  #6,D1
        MOVE.W  D1,raidsize-state(A5)
        BSR     nextflight
        MOVE.W  #1,rest-state(A5)
        BSR     pausewave
        LEA     planes(A5),A1
        MOVEQ   #nplanes-1,D0
holdrest
        CMP.W   #bomber,18(A1)
        BGE.S   skiphold
        MOVE.W  #1000,8(A1)
skiphold
        LEA     plen(A1),A1
        DBRA    D0,holdrest
        RTS
heavywait
        BSR     update
        DBRA    D5,heavywait
        RTS
firehigh MOVE.W #208,D2
takeaim MOVEQ   #1,D0
        BSR     controls
        MOVE.W  #240,D1
        MOVE.W  #350,D2
        MOVEQ   #0,D0
        BRA     controls
heavyview
        BSR     stats
        BSR     paint
        BRA     snapshot

* Watch the westbound dive through release and pull-up. With the same
* seed and gun 02 knocked out, the next choice is gun 03 from the west.
raidtest
        MOVEQ   #3,D1
        BSR     heavysetup
        MOVE.W  #400,aimx(A5)
        MOVE.W  #230,aimy(A5)
        MOVEQ   #99,D5
        BSR     heavywait
        BSR.S   raidview
        MOVEQ   #19,D5
        BSR     heavywait
        BSR.S   raidview
        MOVEQ   #15,D5
        BSR     heavywait
        BSR.S   raidview
        MOVEQ   #15,D5
        BSR     heavywait
        BSR.S   raidview
        MOVEQ   #0,D0
        BSR     prepare
        MOVE.W  #2,damage(A5)
        MOVE.L  #repair,gunwait+4(A5)
        MOVE.W  #2,active(A5)
        MOVEQ   #6,D1
        BSR     isolate
        MOVE.W  #439,D5
        BSR     heavywait
        BSR.S   raidview
* Prevent release with a shell, then on a fresh pass intercept only
* the bomb. The raider should keep climbing over the intact gun.
        MOVEQ   #3,D1
        BSR     heavysetup
        MOVEQ   #89,D5
        BSR     heavywait
        MOVE.W  #428,D1
        MOVE.W  #235,D2
        BSR     takeaim
        MOVEQ   #39,D5
        BSR     heavywait
        BSR.S   raidview
        MOVEQ   #3,D1
        BSR     heavysetup
        MOVE.W  #135,D5
        BSR     heavywait
        MOVE.W  #320,D1
        MOVE.W  #444,D2
        BSR     takeaim
        MOVEQ   #31,D5
        BSR     heavywait
raidview
        LEA     planes+(2*plen)(A5),A1
        MOVEQ   #plen,D2
        BSR     write
        LEA     bombs(A5),A1
        MOVEQ   #6,D2
        BSR     write
        BRA     heavyview

* Keep the aircraft still while the light and the cloud positions change.
skytest MOVEQ   #0,D0
        BSR     prepare
        BSR.S   skyview
        MOVE.W  #96,ticks(A5)
        BSR.S   skyview
        MOVE.W  #75,rest-state(A5)
        BSR.S   skyview
        CLR.W   rest-state(A5)
        ADDQ.W  #1,wave-state(A5)
        BSR.S   skyview
        ADDQ.W  #1,wave-state(A5)
        BSR.S   skyview
        ADDQ.W  #1,wave-state(A5)
        BSR.S   skyview
        CLR.W   ticks(A5)
        BSR.S   skyview
        BRA.S   soundtest
skyview BSR     paint
        BRA     snapshot

* Submit only silence to the emulator. Capture the mixer output from
* a real launch, a missed shell, a ground impact and a successful hit.
soundtest
        BSR     mix
        BSR     enqueue
        LEA     fxsent-state(A5),A1
        MOVEQ   #2,D2
        BSR     write
        MOVEQ   #1,D0
        MOVE.W  #300,D1
        MOVE.W  #300,D2
        BSR     controls
        BSR.S   listen
        CLR.W   fxgun-state(A5)
        MOVEQ   #7,D5
        BSR     heavywait
        BSR.S   listen
        CLR.W   fxair-state(A5)
        MOVE.W  #1,bombs(A5)
        MOVE.W  #400,bombs+2(A5)
        MOVE.W  #510,bombs+4(A5)
        BSR     update
        BSR.S   listen
        CLR.W   fxland-state(A5)
        MOVE.W  #1,shots(A5)
        MOVE.W  #1,shots+8(A5)
        MOVE.L  planes(A5),shots+4(A5)
        BSR     update
listen  BSR     mix
        LEA     fxbuf-state(A5),A1
        MOVE.W  #800,D2
        BRA     write

* Drive the real frame dispatcher, including button edges, key events,
* help opened from either page and live shots frozen during pause.
menutest
        MOVE.W  #1,page-state(A5)
* A broken stream must close once and stay disabled on the next title
* frame. Then reset only the stream and exercise the normal menu script.
        LEA     shortpcm(PC),A0
        BSR.S   badstream
        LEA     emptypcm(PC),A0
        BSR.S   badstream
        MOVE.W  #1,adpmode-state(A5)
        LEA     shortpcm(PC),A0
        BSR.S   badstream
        LEA     badindex(PC),A0
        BSR.S   badstream
        LEA     badpad(PC),A0
        BSR.S   badstream
        CLR.W   adpmode-state(A5)
        BRA.S   testmenu
badstream
        BSR     openpcm
        BNE     quit
        MOVE.L  A0,tunech-state(A5)
        BSR     titleaudio
        BSR     titleaudio
        LEA     tunech-state(A5),A1
        MOVEQ   #4,D2
        BSR     write
        CLR.L   tunech-state(A5)
        RTS
shortpcm DC.W   13
        DC.B    'dos1_shortpcm',0
emptypcm DC.W   13
        DC.B    'dos1_emptypcm',0
badindex DC.W   13
        DC.B    'dos1_badindex',0
badpad  DC.W    11
        DC.B    'dos1_badpad',0
testmenu
        CLR.W   buttons(A5)
        LEA     clicks(PC),A0
menustep
        MOVE.W  (A0)+,D0
        BMI.S   menudone
        MOVE.W  (A0)+,D1
        MOVE.W  (A0)+,D2
        MOVE.W  (A0)+,D4
        MOVE.L  A0,-(SP)
        BSR     frame
        LEA     page-state(A5),A1
        MOVEQ   #14,D2
        BSR     write
        LEA     ticks(A5),A1
        MOVEQ   #14,D2
        BSR     write
        LEA     pace(A5),A1
        MOVEQ   #4,D2
        BSR     write
        LEA     gunwait+6(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     planes(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     shots(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     fxgun-state(A5),A1
        MOVEQ   #2,D2
        BSR     write
        LEA     tunech-state(A5),A1
        MOVEQ   #4,D2
        BSR     write
        LEA     fxsent-state(A5),A1
        MOVEQ   #4,D2
        BSR     write
        MOVE.L  (SP)+,A0
        TST.W   (A0)+
        BEQ.S   menustep
        MOVE.L  A0,-(SP)
        BSR     snapraw
        MOVE.L  (SP)+,A0
        BRA.S   menustep
menudone
        BSR     ranktest
        CLR.W   ticks(A5)
        RTS
* Button, x, y, key, capture image.
clicks  DC.W    0,640,354,0,1
        DC.W    1,230,300,0,0
        DC.W    0,520,420,0,0
        DC.W    1,520,420,0,1
        DC.W    0,260,420,0,0
        DC.W    1,260,420,0,1
        DC.W    0,420,470,0,0
        DC.W    1,420,470,0,0
        DC.W    0,400,350,0,0
        DC.W    1,400,350,0,0
        DC.W    1,450,310,0,0
        DC.W    0,300,200,0,0
        DC.W    1,300,200,0,0
        DC.W    0,300,200,112,1
        DC.W    1,250,416,0,0
        DC.W    0,420,470,0,0
        DC.W    1,420,470,0,0
        DC.W    0,530,420,0,0
        DC.W    1,530,420,0,0
        DC.W    0,400,360,0,0
        DC.W    1,400,360,0,0
        DC.W    1,400,360,0,0
        DC.W    0,700,570,0,0
        DC.W    1,700,570,0,0
        DC.W    0,400,290,0,0
        DC.W    1,400,290,0,0
        DC.W    0,550,300,0,0
        DC.W    1,550,300,0,0
        DC.W    0,400,360,0,0
        DC.W    1,400,360,0,0
        DC.W    0,400,310,77,0
        DC.W    0,400,310,80,0
        DC.W    0,400,310,112,0
        DC.W    0,400,310,109,0
        DC.W    0,400,310,80,0
        DC.W    1,400,290,0,0
        DC.W    0,400,300,0,0
        DC.W    1,400,300,0,0
        DC.W    0,400,350,0,0
        DC.W    1,400,350,0,0
        DC.W    -1

* End an Easy round through pause, enter ABX, delete X and choose C.
* Hard gets the same score, a higher score and a tie. Reload from disk
* before opening the title's standings to test persistence and sorting.
ranktest
        CLR.W   skill-state(A5)
        BSR     newgame
        MOVE.L  #2450,points-state(A5)
        MOVE.W  #2,page-state(A5)
        LEA     nameclick(PC),A0
nextkey MOVE.W  (A0)+,D1
        BMI.S   hardtrial
        MOVE.W  (A0)+,D2
        MOVE.L  A0,-(SP)
        MOVEM.L D1-D2,-(SP)
        MOVEQ   #0,D0
        MOVEQ   #0,D4
        MOVE.W  #14,steps-state(A5)
        BSR     frame                   Release and let guard expire normally
        MOVEM.L (SP)+,D1-D2
        MOVEQ   #1,D0
        MOVEQ   #1,D4                   QPC2 left press includes HIT
        BSR     frame
        MOVE.L  (SP)+,A0
        BRA.S   nextkey
nameclick
        DC.W    400,300,112,306,160,306,592,354
        DC.W    240,428,208,306,510,428,-1
hardtrial
        MOVE.W  #2,skill-state(A5)
        MOVE.L  #2450,points-state(A5)
        MOVE.L  #$58595A00,initials-state(A5)
        BSR     savebest
        MOVE.L  #3500,points-state(A5)
        MOVE.L  #$48495400,initials-state(A5)
        BSR     savebest
        MOVE.L  #$42414400,initials-state(A5)
        BSR     savebest
        CLR.L   points-state(A5)
        BSR     loadbest
        CLR.W   buttons(A5)
        MOVEQ   #1,D0
        MOVE.W  #650,D1
        MOVEQ   #22,D2
        MOVEQ   #0,D4
        BSR     frame
        BSR     snapraw
        CLR.W   page-state(A5)
        MOVE.W  #1,skill-state(A5)
        RTS

* A scripted pointer for repeatable tests. Use exactly the same
* edge detection, shell motion, collision and display code as live play.
script  LEA     events(PC),A0
        MOVE.W  ticks(A5),D3
lookup  CMP.W   8(A0),D3
        BLT.S   event
        ADDQ.L  #8,A0
        BRA.S   lookup
event   MOVEQ   #0,D4
        SUB.W   #258,D3
        CMP.W   #4,D3
        BHI.S   scripted
        LEA     letters(PC),A1
        MOVE.B  0(A1,D3.W),D4
scripted
        MOVE.W  2(A0),D0
        MOVE.W  4(A0),D1
        MOVE.W  6(A0),D2
        RTS
letters DC.B    'qPm',0,10,0
events  DC.W    0,0,220,96
        DC.W    2,1,220,96
        DC.W    8,0,220,96
        DC.W    16,2,478,150
        DC.W    24,0,478,150
        DC.W    26,1,478,150
        DC.W    30,0,478,150
        DC.W    44,2,620,386
        DC.W    46,0,620,386
        DC.W    48,1,620,386
        DC.W    50,0,620,386
        DC.W    62,1,775,230            Gun 04 still reloading
        DC.W    65,0,775,230
        DC.W    78,2,282,324
        DC.W    81,0,282,324
        DC.W    84,1,282,324
        DC.W    86,0,282,324
        DC.W    90,2,100,266
        DC.W    92,0,100,266
        DC.W    96,1,100,266            Gun 02 ready while 01 reloads
        DC.W    103,0,100,266
        DC.W    111,2,636,210
        DC.W    114,0,636,210
        DC.W    122,1,636,210
        DC.W    124,0,636,210
        DC.W    130,2,775,60
        DC.W    131,0,775,60
        DC.W    132,1,775,60            Gun 01 blocked 48 frames after firing
        DC.W    133,0,775,60
        DC.W    134,1,775,60            Exact 50-frame boundary, deliberate miss
        DC.W    140,0,0,0
        DC.W    142,2,799,599
        DC.W    144,0,350,182
        DC.W    145,1,350,182           Gun 02 blocked at 49 frames
        DC.W    146,0,350,182
        DC.W    150,2,350,182
        DC.W    152,0,350,182
        DC.W    160,2,350,182
        DC.W    162,0,350,182
        DC.W    168,2,350,182
        DC.W    170,0,350,182
        DC.W    250,1,504,316
        DC.W    304,0,504,316
        DC.W    308,1,504,316
        DC.W    314,0,504,316
        DC.W    32767

* Every second frame: 10 words of state, followed by native screen bytes.
snapshot
        BTST    #0,ticks+1(A5)
        BNE.S   snapend
snapraw LEA     ticks(A5),A1
        MOVEQ   #20,D2
        BSR.S   write
        MOVE.L  display(A5),A1
        TST.W   qmode-state(A5)
        BNE.S   snapram
        CMP.W   #stride,rowbytes-state(A5)
        BEQ.S   snapflat
* Q-emuLator cannot write from video memory directly to a host file.
* Read the centred playfield back into the finished frame buffer.
snapram MOVE.L  A6,A0
        MOVE.W  #599,D7
snapline
        MOVEQ   #49,D6
snapblk MOVEM.L (A1)+,D0-D5/A2-A3
        MOVEM.L D0-D5/A2-A3,(A0)
        LEA     32(A0),A0
        DBRA    D6,snapblk
        ADD.W   rowbytes-state(A5),A1
        SUB.W   #stride,A1
        DBRA    D7,snapline
        MOVE.L  A6,A1
snapflat
        MOVEQ   #29,D5
snaprow MOVE.W  #32000,D2
        BSR.S   write
        DBRA    D5,snaprow
snapend RTS
write   MOVE.L  capture(A5),A0
        MOVEQ   #7,D0
        MOVEQ   #-1,D3
        TRAP    #3
        TST.L   D0
        BNE     quit
        RTS
