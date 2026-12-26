* Anti-Aircraft Gunner. QMAC 68000 / QPC mode 32 or Q60 mode 33.
* A4 = sprite table. A5 = job state. A6 = offscreen drawing surface.
        SECTION CODE
        INCLUDE 'dos1_assets_in'

stride  EQU     1600
bufsize EQU     960000
guny    EQU     490
overwait EQU    15
nplanes EQU     6
njets   EQU     2                       First two slots in formation
lowjety EQU     430                     Below biplanes, above gun barrels
lowgap  EQU     5                       One low flight per five jet returns
reveal  EQU     50                      One second either side of release
reload  EQU     50                      One second at 50 Hz for each gun
repair  EQU     1000                    First repair takes 20 seconds at 50 Hz
extra   EQU     250                     Five seconds per completed repair
wavegap EQU     150                     Three seconds between attacks
maxraid EQU     18                      Six flight lanes plus reinforcements
nshots  EQU     32
plen    EQU     24                      +16 stealth, +18 type, +20 armour, +22 load
bomber  EQU     8                       Right/left heavy bomber IDs 8 and 9
raider  EQU     10                      Right/left dive bomber IDs 10 and 11
stick   EQU     5
spacing EQU     36                      Pixels between bomb releases
slen    EQU     16
nBombs  EQU     maxraid+stick-1
blen    EQU     14
nfalls  EQU     18                      One slot per possible kill in a wave
flen    EQU     64                      Flight state and twelve smoke positions

* Add one unit per combat tick, from one-third to full speed in 180s at 50 Hz.
opening EQU     4500
normal  EQU     13500
ramp    EQU     normal-opening

* Offsets within job state
channel EQU     0
linkage EQU     4
display EQU     8
back    EQU     12
capture EQU     16
ticks   EQU     20
aimx    EQU     22
aimy    EQU     24
buttons EQU     26
active  EQU     28
hits    EQU     30
fired   EQU     32
damage  EQU     34
drops   EQU     36
endtime EQU     38
gunx    EQU     40
seed    EQU     gunx+(2*nguns)
pace    EQU     seed+2
phase   EQU     pace+2
airstep EQU     phase+2
jetwait EQU     airstep+2
gunwait EQU     jetwait+2
fixnext EQU     gunwait+(nguns*4)
planes  EQU     fixnext+(nguns*4)
shots   EQU     planes+(nplanes*plen)
bombs   EQU     shots+(nshots*slen)
falls   EQU     bombs+(nBombs*blen)

base    BRA.S   start
        DS.B    6-(*-base)
        DC.W    $4AFB,20
        DC.B    'Anti-Aircraft Gunner'

start   LEA     state(PC),A5
* The optional command follows the channel list. Q-emuLator passes no
* channel, QPC2 passes a channel for session totals even without music.
        MOVEQ   #0,D0
        MOVE.W  (SP),D0
        LSL.L   #2,D0
        LEA     2(SP,D0.L),A0
        CMP.W   #4,(A0)+
        BNE.S   open
        CMP.L   #$736B6970,(A0)         skip: no usable recording this run
        BNE.S   command
        MOVE.L  #-1,tunech-state(A5)
        CMP.W   #1,(SP)
        BEQ.S   totals
        BRA.S   open
command
        CMP.W   #1,(SP)
        BNE.S   open
        CMP.L   #$6C697665,(A0)         live: report session totals at exit
        BNE.S   testing
totals
        MOVE.L  2(SP),summary-state(A5)
        BRA.S   open
testing
        CMP.L   #$74657374,(A0)
        BEQ.S   testjob
        CMP.L   #$61647074,(A0)         adpt: timed title audio capture
        BNE.S   checksize
        MOVE.W  #1550,adpframes-state(A5)
        BRA.S   testjob
checksize
        CMP.L   #$73697A65,(A0)         size: display and scheduler checks
        BNE.S   open
        ST      sizetest-state(A5)
testjob
        MOVE.L  2(SP),capture(A5)
open    LEA     device(PC),A0
        LEA     art(PC),A4
        BSR     setup
        BSR     initfiles
        MOVEQ   #$18,D0                 SMS.ACHP, released with job
        MOVE.L  #1920000,D1
        MOVEQ   #-1,D2
        TRAP    #1
        TST.L   D0
        BNE     quit
        MOVE.L  A0,back(A5)
        ADD.L   #bufsize,A0
        MOVE.L  A0,A6
        TST.L   capture(A5)
        BNE.S   begin
        MOVEQ   #$13,D0                 SMS.RRTC: vary live passes by start time
        TRAP    #1
        MOVE.W  D1,seed(A5)
        BSR     loadbest
        MOVE.W  #1,page-state(A5)
        BSR     title                   Show the title before the first pointer event
        BSR     clockon
        BRA.S   loop
begin   TST.B   sizetest-state(A5)
        BNE     probe
        TST.W   adpframes-state(A5)
        BNE     adpprobe
        CMP.L   #$03200258,outw-state(A5)
        BNE     badsize
        BSR     newgame
        BSR     pacetest

loop    TST.L   capture(A5)
        BEQ.S   live
        BSR     script
        BRA.S   play
live    BSR     elapsed
        MOVE.L  channel(A5),A0
        LEA     pointer(PC),A1
        BSR     physical
        MOVEQ   #$71,D0                 IOP.RPTR, nonblocking
        MOVEQ   #$21,D2                 keystroke or in-window
        MOVEQ   #0,D3
        TRAP    #3
        TST.L   D0
        BEQ.S   mouse
        CMP.L   #-1,D0
        BNE     quit
* The nonblocking read may have no new event. Keep the held button
* and last pointer position without dropping the elapsed game time.
        MOVE.W  buttons(A5),D0
        MOVE.W  menux-state(A5),D1
        MOVE.W  menuy-state(A5),D2
        MOVEQ   #0,D4
        BRA.S   play
mouse   CMP.B   #27,10(A1)              pp_kstrk
        BEQ.S   done
        MOVEQ   #0,D4
        MOVE.B  10(A1),D4
        BSR     logical
        MOVEQ   #0,D0
        MOVE.B  11(A1),D0               pp_kpres, HIT=1 and DO=2
play    BSR     frame
        TST.L   capture(A5)
        BEQ.S   loop
        BSR     snapshot
        CMP.W   #320,ticks(A5)
        BLT.S   loop
        BSR     failtests
done    TST.L   capture(A5)
        BNE.S   finish
        CMP.W   #6,page-state(A5)
        BNE.S   exitgame
        BSR     plainkeys
exitgame
        BSR     stoptune
        BSR     hush
        MOVE.W  unsaved-state(A5),-(SP)
        BSR     savebest
        MOVE.W  (SP)+,D0
        BNE.S   exitnow
        TST.W   unsaved-state(A5)
        BEQ.S   exitnow
* A failure first discovered at exit must be visible before abandoning it.
        BSR     backtitle
        BRA     loop
exitnow TST.L   summary-state(A5)
        BEQ.S   finish
        MOVE.L  summary-state(A5),capture(A5)
        LEA     ticks(A5),A1
        MOVEQ   #14,D2
        BSR     write
finish  MOVEQ   #0,D0
quit    MOVE.L  D0,-(SP)
        BSR.S   clockoff
        MOVE.L  (SP)+,D3
        MOVEQ   #-1,D1
        MOVEQ   #5,D0
        TRAP    #1

        INCLUDE 'dos1_clock_in'
        INCLUDE 'dos1_setup_in'
        INCLUDE 'dos1_play_in'
        INCLUDE 'dos1_bombs_in'
        INCLUDE 'dos1_crash_in'
        INCLUDE 'dos1_stealth_in'
        INCLUDE 'dos1_waves_in'
        INCLUDE 'dos1_flight_in'
        INCLUDE 'dos1_heavy_in'
        INCLUDE 'dos1_dive_in'
        INCLUDE 'dos1_score_in'
        INCLUDE 'dos1_storage_in'
        INCLUDE 'dos1_sound_in'
        INCLUDE 'dos1_music_in'
        INCLUDE 'dos1_adpcm_in'
        INCLUDE 'dos1_weather_in'
        INCLUDE 'dos1_tiles_in'
        INCLUDE 'dos1_draw_in'
        INCLUDE 'dos1_hud_in'
        INCLUDE 'dos1_menu_in'
        INCLUDE 'dos1_ranks_in'
        INCLUDE 'dos1_test_in'
        INCLUDE 'dos1_probe_in'
        INCLUDE 'dos1_checks_in'

formation
* Plane: x, y, horizontal speed, sprite ID, respawn timer, base altitude
        DC.W    100,96,6,im_jetr,0,96
        DC.W    688,150,-5,im_jetl,0,150
        DC.W    230,210,3,im_monor,0,210
        DC.W    548,266,-4,im_monol,0,266
        DC.W    90,324,2,im_bir,0,324
        DC.W    676,386,-1,im_bil,0,386
state   DC.L    0,0,0,0,0
        DC.W    0,400,230,0,1,0,0,0,0,0
        DC.W    gun0x,gun1x,gun2x,gun3x
        DC.W    383                     Repeatable release sequence for --test
        DS.W    4                       Pace, fractional clock, air tick, jet countdown
        DS.L    nguns                   Frames until reloaded or repaired
        DS.L    nguns                   Length of the next repair for each gun
        DS.B    nplanes*plen
        DS.B    nshots*slen
        DS.B    nBombs*blen
        DS.B    nfalls*flen
landing DC.W    0                       Only wreckage remains in the sky
points  DC.L    0
good    DC.W    0                       Shells that hit at least one target
streak  DC.W    0
peak    DC.W    0
wave    DC.W    1
airleft DC.W    nplanes                 Includes aircraft yet to enter
award   DC.W    0
notice  DC.W    0
banner  DC.W    0
rest    DC.W    0                       Zero during combat
raidsize DC.W   nplanes
safe    DC.W    0
vtype   DC.W    -1                      Special flight for the incoming wave
divex   DC.W    0                       Gun targeted by this wave's dive bomber
light   DC.W    -1                      Current palette in the 100-step cycle
palptr  DC.L    0
gunaim  DS.L    nguns                   Aim at discharge, independent of gun changes
page    DC.W    0                       1 title, 2 pause, 3/4 help, 5 scores, 6 initials
skill   DC.W    1                       Easy, normal, hard
muted   DC.W    0
menux   DC.W    400
menuy   DC.W    360
hover   DC.W    -1
toppace DC.W    normal
fxgun   DC.W    0                       Samples left on each of three voices
fxair   DC.W    0
fxland  DC.W    0
airclip DC.W    snd_burst
fxsent  DC.W    0
fxbuf   DS.W    400
tunech  DC.L    0                       Optional title stream, -1 if unavailable
fileerr DC.W    0                       1 pending, 2 recovered, 3 invalid, 4 unreadable
unsaved DC.W    0
retryin DC.W    0
namewait DC.W   0
nameheld DC.W   0
diskbuf DS.B    124
primary DS.B    24
backup  DS.B    24
staging DS.B    24
badfile DS.B    24
oldpath DS.B    24

namepos DC.W    0
initials DC.L   $2D2D2D00               Unnamed until a qualifying player types
legacy  DS.B    24
scores  DC.L    $41414732               AAG2, then Easy, Normal, Hard
leaders DS.B    120                     Fifteen scores with padded initials
summary DC.L    0
pointer DS.B    24
* Job-owned scheduler link, display layout and dirty region maps.
sizetest DC.W   0
clockdrv DS.L   4
shdlink DC.L    0,0
pulse   DC.W    0
sampled DC.W    0
steps   DC.W    1
qmode   DC.W    0
rowbytes DC.W   0
outw    DC.W    0
outh    DC.W    0
origin  DC.W    0,0                     Playfield offset, x then y
repaint DC.W    0
touched DS.W    75
erased  DS.W    75
* Mode 32 defaults. Setup replaces these for mode 33.
raymask DC.L    $6F7B6F7B
rayadd  DC.L    $70637063
fxlimit DC.L    600                     Pending stereo pairs before refill
mulimit DC.L    4000
fxloops DC.W    1                       DBRA counts are blocks minus one
muloops DC.W    3
adpmode DC.W    0                       Nonzero for raw IMA WAV blocks
adpleft DC.W    0                       Nibbles left in this block
adplast DC.W    0                       Previous signed 10 kHz sample
adprow  DC.W    0                       Byte offset into the IMA table
adpframes DC.W  0                       Timed playback probe only
adpbuf  DS.B    1024
art
        INCBIN  'dos1_pixels'
        END
