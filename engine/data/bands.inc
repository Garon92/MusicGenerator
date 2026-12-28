R"MG(
# The fourth field supplies production defaults. Each pair of openings and returns gives four paths.

@jazz|Jazz|jazz|swing
paths i4 b16 c8 b8 | b16 c8 b8 | s32 s16 c8 b8 e4 | s16 c8 s8 b16 c8 b8 e4
bpm 132 108 158
metre 4:8 3:1
feel s8=.84 hum=.4 lay=7
char en=.47 me=.73 ha=.96 im=.95 va=.48
sig m=1 l=1 c=.97 h=.82 b=.95
kit kit_jazz:5 kit_brush:2
d0 r:x..o..x..o.x p:...x.....x..
d1 k:o.....o..... r:x..X.xx..X.x p:...X.....X.. s:.....o..x...
d2 k:o.....o....x r:x.xx.xX..X.x p:...X.....X.. s:..o..x.....o
d2 k:o....x...o.. r:X..x.xx.xX.. p:...X.....X.. s:.....o..x..x
b bass_upright:8 | walk ; walk ; R--5--3--a--
c piano:6 gtr_jazz:3 rhodes_dark:1 | ..x--X...... ; X----...x--- ; .....X--..x.
c2 gtr_jazz:3 vibes:2 | ......x--..x ; x-----...x--
l sax_tenor:6 trumpet_mute:3 piano:3 gtr_jazz:2 sax_alto:3 vibes:2 | kind=head dens=.5 leap=.44 orn=.59 | swing
h major Imaj7 vi9 ii9 V13 iii7,VI7 ii7,V7 I69 ii7,V7 ; dorian i9 i9 IV13 IV13 i9 i9 bVIImaj7 IV13 ; minor i9 iv7 bVII9 bIIImaj7 bVImaj7 iih7,V7b9 i6 iih7,V7

@smoothjazz|Smooth jazz|jazz|fusion
paths i8 a8 b8 | i4 b8 a8 b8 | s16 c8 a8 b16 o8 | a8 s16 b8 c8 b8 o4
bpm 90 76 108
metre 4:1
feel s16=.09 hum=.24 lay=10
char en=.41 me=.88 de=.43 ha=.83 im=.58 va=.62
mix rev=.45 dec=2.1 dly=.11 bright=.46 glue=.45
sig m=.9 l=1 c=.83 b=.84 h=.55
kit kit_jazz:3 kit_rock:3
d0 k:X.......x....... i:....o.......x... h:x.o.x.o.x.o.x.o.
d1 k:X.....x...x..... i:....X.......X... h:x.xox.x.x.xxx.xo
d2 k:X..x..x...x...x. s:....X....o..X... r:X.x.x.x.X.x.x.x. h:...o...o...o...o
p2 sk:x.o.x.oxx.o.x.ox qh:.....ox.......x.
b bass_flat:5 bass_finger:3 | R-----5-..R-..a- ; R---..3---5----. ; R--.g.R-..7--.5.
c rhodes:5 rhodes_dark:3 fm_piano:2 | X-----....x---.. ; ...x--X------... ; X--...x---....x-
c2 gtr_clean:3 gtr_jazz:5 | ..x--...x----... ; ....T---..x---..
pad strings:2 pad_warm:2 | X---------------
l sax_alto:6 sax_tenor:4 gtr_jazz:3 trumpet_mute:1 | kind=head dens=.41 leap=.4 orn=.45 | sync long
h major IVmaj9 iii7 vi9 vi9 ; minor i9 iv9 bVII13 bIIImaj9 ; major Imaj9 vi9 ii9 V13 ; dorian i9 i9 IV9 IV13

@latinjazz|Latin jazz|jazz|bossa
paths i8 b16 c8 b8 | i4 a8 b16 | s16 a8 s16 c8 b16 e8 | a16 s32 a8 b16 c8 b8 e4
bpm 166 142 184
feel hum=.22 s16=0
char en=.74 da=.85 me=.73 ha=.89 de=.68 im=.79
sig q=1 c=1 b=.98 l=.9 m=.87
kit kit_jazz:5
d0 k:..x...x. i:x..x..x.........|....x...x....... p:..x...x.
d1 k:...x..x. i:x..x..x.........|....x...x....... b:X...x.x.X...x.x. p:..x...x.
d2 k:...x..x. i:x..x..x.........|....x...x....... b:X.x...x.X...x.x.|X...x.x.X.x...x. s:.......o......x.
p0 cv:X..x..x.........|....X...x....... ql:...x...x
p1 cv:X..x..x.........|....X...x....... qm:..o.X.o...o.X... qh:..............xx ql:......xx........
p2 cv:X..x..x.........|....X...x....... qm:x.o.X.o.x.o.X.o. ql:......xx........ qh:..............xx sk:xoxoxoxoxoxoxoxo
b bass_upright:5 bass_flat:3 | R--5--R- ; ...5--R- ; R--5--O-
c piano:6 piano_bright:2 | 1..3..5...3.4.3. ; X..x..T...x.X.x. ; 1.3.4..3..1.3.4.
c2 vibes:3 gtr_nylon:2 | ....x..x..x...x. ; ..3...4...5.4.3.
stab brass_stab:4 brass:2 | X..x..X......... ; ....X...X.......
l trumpet:5 sax_tenor:4 piano:4 flute:2 vibes:2 | kind=head dens=.62 leap=.43 orn=.42 | latin
fx crash=.45 rise=0 fill=latin
h minor i9 iv9 iih7 V7b9 ; dorian i7 IV9 i7 IV13 ; major ii7 V13 Imaj9 VI7b9

@bebop|Bebop|jazz|swing
paths b16 c8 b8 | i4 b16 c8 b8 | s32 s32 c8 b16 c8 b8 e4 | s16 c8 s16 a8 s16 b16 c8 b8 e4
bpm 204 178 228
metre 4:1
feel s8=.55 hum=.22 lay=1
char en=.77 da=.42 ha=1 de=.72 me=.9 va=.6 im=1
sig l=1 m=1 b=1 c=.83 h=.9
mix kick=.49 rev=.24 dly=0
d0 r:x..x.xx..x.. p:...X.....X..
d1 r:X..x.xx..x.x p:...X.....X.. k:o.....o....x s:..o.....x...
d2 r:x..X.xx..X.x|x.xx.xX..x.x p:...X.....X.. k:o....x...... s:..x.....o..x
d2 r:x.xx.xx..X.. p:...X.....X.. k:o.......X... s:.....x.....x
b bass_upright:6 | walk ; walk ; walk
c piano:6 gtr_jazz:3 vibes:1 | ..x..X...... ; .....x..x... ; X--.....x...
c2 gtr_jazz:3 vibes:1 | x..o..x..o.. ; x-----.....x
l sax_alto:6 trumpet:5 sax_tenor:3 piano:2 gtr_jazz:1 | kind=solo dens=.85 leap=.53 orn=.69 | swing
h major I6,vi7 ii7,V7 iii7,VI7 ii7,V7 I7 IV6,#IVo7 I6,VI7 ii7,V7 ; major Imaj7 iih7,V7b9 iii7,VI7 ii7,V7 Imaj7 VI7alt ii7 V7b9 ; minor i6 iih7,V7b9 i6 iv7,bVII7 bIIImaj7 bVImaj7 iih7 V7alt

@ragtime|Ragtime|orchestral|piano
paths i4 a16 a16 b16 | a16 b16 a16 | b16 a16 c16 c16 e4 | a16 c16 b16 c16 e4
bpm 106 88 122
metre 4:1
rubato 0
feel hum=.15 s8=0 s16=0
char en=.61 da=.7 ha=.64 me=.95 de=.65 va=.83 im=.15
mix rev=.26 dec=1.1 dly=0 bass=1 bright=.62
sig c=1 b=1 l=1 m=.8
b piano:5 piano_soft:2 piano_bright:3 | R...5... ; R...5..a ; R...O...
c piano:4 piano_bright:5 piano_soft:2 | ..X...x. ; ..X...X. ; ..x...T.
l piano_bright:6 piano:4 piano_soft:2 | kind=tune dens=.75 leap=.51 orn=.26 | sync
h major I I V7 I IV #IVo7 I,V7 I ; major I III7 vi VI7 II7 II7 V7 V7 ; major I I7 IV iv I VI7 II7,V7 I

@acidjazz|Acid jazz|jazz|fusion
paths i8 a16 b8 | i4 b8 a16 b8 | s16 c8 a8 b8 s8 o8 | a8 s16 b16 c8 b8 o8
bpm 102 91 116
metre 4:1
feel s16=.43 hum=.25 lay=9
char en=.61 de=.59 da=.84 me=.57 ha=.81 im=.68
mix rev=.25 dec=1.2 dly=.09 bass=1.11 drive=.17
sig b=1 c=1 d=.85 l=.8 h=.87 x=.79
kit kit_rock:4 kit_jazz:3
d0 k:X.....x...x..... i:....x.......x... h:x.o.x.oxx.o.x.ox
d1 k:X..x..x...x..... s:....X..o.o..X..o h:X.xx..xox.xox.xx
d2 k:X..x..x..xx...x. s:..o.X..o....X..o h:x.xxX.x.x.xxX.ox o:......x.......x.
d2 k:X.....x...x..x.. s:....X..o.o..X... r:x.xox.x.x.xox.xo p:....x.......x...
p1 sk:x.oxx.oxx.oxx.ox
p2 qh:..o..x....o..x.. ql:......x.......xx
b bass_finger:6 bass_flat:4 | R-.g..O..7R-.5g. ; R--.g.5-..R-g.7. ; R..O..g.5-R-.3.5
c rhodes_dark:4 rhodes:4 wurli:3 organ:2 | ...X..x---...x.. ; ..x..X-...x--... ; X----.o...X--.x.
c2 gtr_funk:6 clav:3 | .mxm..xm.mxm.xm. ; ..xm.mxm..xm.xmx ; ....x.mx...mx.mx
stab brass_stab:4 brass:2 | ...x..X......... ; ..........X..x..
l sax_tenor:4 sax_alto:3 trumpet_mute:2 organ:3 gtr_jazz:2 | kind=riff dens=.54 leap=.38 orn=.44 | sync
h dorian i9 i9 IV13 IV9 ; minor i11 iv9 v7 iv9 ; dorian i7 i9 bVIImaj7 IV9

@bigband|Big band|jazz|swing
paths i8 b16 c8 b8 | i4 a8 b16 | s16 a8 s16 c8 b16 b8 e4 | c8 s32 b8 a8 b16 e8
bpm 154 126 186
metre 4:1
feel s8=.92 hum=.24 lay=2
char en=.78 de=.71 me=.89 ha=.79 im=.55 va=.81
sig x=1 d=.88 l=.98 b=.92 h=.92
mix wide=.81 glue=.41
d0 k:o.....o..... r:x..x.xx..x.x p:...X.....X..
d1 k:o..o..o..o.. r:X..x.xx..x.x p:...X.....X.. s:.....x.....o
d2 k:x..o..x..o.. r:X..X.xx..X.x p:...X.....X.. s:..o..X..o..x
d3 k:X....xX....x r:X.xx.xX..X.x p:...X.....X.. s:...x.X...X.x y:X...........
b bass_upright:6 | walk ; walk ; R--3--5--6--
c piano:6 gtr_jazz:4 | x..X..x..X.. ; x..o..x..o.. ; X..x..X..x..
c2 brass:4 horns:2 | .....X---x.. ; ...x..X--... ; X----...x---
stab brass_stab:5 brass:2 | ..X..x.....X ; .....X..X..x ; X....xX-----
l trumpet:6 sax_alto:4 sax_tenor:4 clarinet:2 brass:2 | kind=head dens=.55 leap=.42 orn=.41 | swing
fx crash=.56 rise=0 fill=jazz
h major I6 VI7 ii7 V7 iii7,VI7 ii7,V7 I6 II7,V7 ; major I6 I7 IV6 #IVo7 I6,VI7 ii7,V7 I6 V7 ; minor i6 i6 iv7 bVII7 bIIImaj7 bVI7 iih7 V7b9

@dixieland|Dixieland|jazz|swing
paths i4 b16 a16 | b16 c8 b8 | s16 a16 s16 b16 e4 | s16 s16 c8 b16 a8 b8 e4
bpm 164 138 192
metre 4:1
feel s8=.58 hum=.31 lay=2
char en=.71 da=.76 me=.81 de=.69 ha=.58 im=.87 va=.87
sig d=.91 c=1 l=1 b=.93 m=.76
mix rev=.25 dec=1.15 wide=.72 dly=0
d0 k:x...x... p:..x...x. i:..o...x.
d1 k:X.....x..... s:...x.o...x.. p:...X.....X.. r:x..x.xx..x.x
d2 k:X.....X..... s:..oX.o..oX.x p:...X.....X.. r:x.xx.xX..x.x
d2 k:X.....x..... s:..ox..x..X.o r:X..X.xx..X.x b:...x.....x..
b bass_upright:5 contrabass:2 | R---5--- ; R-..5-.. ; R-----5--a--
c banjo:6 piano_bright:4 gtr_jazz:2 | ..X...X. ; x.X.x.X. ; ..x...x.
c2 piano:4 banjo:2 | B...x...F...x... ; x..X..x..X..
arp clarinet:6 | 3-44-55--4-3 ; ..33-44-55-4 ; 3-4..54--3-4
stab brass:4 horns:1 | X-----..x--- ; ...X----...x
l trumpet:7 clarinet:4 sax_tenor:2 | kind=tune dens=.68 leap=.49 orn=.6 | swing blues
fx crash=.32 rise=0 fill=jazz
h major I I7 IV #IVo7 I VI7 II7,V7 I ; major I I III7 III7 VI7 VI7 II7 V7 ; major I6 I6 V7 I IV6 I6 II7,V7 I6

@hardrock|Hard rock|rock|rock
paths i8 a16 p4 b8 | i4 b8 a16 b16 | a8 p4 b8 s16 c8 b16 e4 | c8 a16 s16 b16 e8
bpm 126 108 146
feel hum=.22 s16=.12 lay=6
char en=.85 de=.67 me=.63 va=.42 im=.55
sig c=1 l=.95 k=.8 b=.88 s=.95
mix rev=.27 dec=1.35 dly=.08 wide=.53 drive=.38 kick=1
d0 k:X.......X..x.... h:X...x...X...x...
d1 k:X.....x.X.x..... s:....X.......X... h:X.x.X.x.X.x.X.x.
d2 k:X..x..x.X.x...x. s:....X.......X..o r:X.x.X.x.X.x.X.x.
d3 k:X.x...x.X..x..x. s:....X.......X... o:X...x...X...x... t3:..............xx
b bass_pick:5 bass_finger:4 | R-..r.r.R-r...5. ; R..5..7.R-r...a. ; r.r.r.r.R-..5-7-
c gtr_crunch:5 gtr_heavy:3 gtr_dist:2 | X---..x-X-x-..x- ; r.r.r.r.X---X--- ; X..x..X-X---..X-
c2 gtr_dist:3 gtr_crunch:4 organ:2 | X-------....X--- ; X---..x-X-------
l gtr_valve:7 gtr_lead:5 | kind=riff dens=.54 leap=.39 orn=.66 | rock blues
h mixolydian I5 bVII5 IV5 I5 ; minpenta i5 bIII5 iv5 i5 ; mixolydian I5 I5 bVII5 IV5 ; minor i5 bVII5 bVI5 i5

@alternativerock|Alternativní rock|rock|indie
paths i4 a16 b8 | i8 a8 c8 b8 | a16 b16 k8 b16 o8 | a8 s8 c8 a8 b16 o8
bpm 122 96 146
metre 4:1
feel hum=.24 lay=5
char en=.73 va=.38 ha=.35 me=.72 de=.61
mix rev=.42 dec=2 dly=.17 drive=.26 wide=.65
sig c=1 d=.85 b=.82 l=.9
d0 k:X.....x......... i:....x.......x... h:x.x.x.x.x.x.x.x.
d1 k:X.....x...x...x. s:....X.......X... h:X.x.x.x.X.x.x.x.
d2 k:X.x...x.X.....x. s:....X.......X..o o:..x...x...x...x. r:X...x...X...x...
d3 k:X..x..x.X.x..... s:....X.......X... r:X.x.X.x.X.x.X.x. t3:..........x...x.
b bass_pick:6 bass_finger:3 | R-----5---7---5- ; r.r.r.5-r.r.r.7- ; R--R--R---5---7-
c gtr_crunch:5 gtr_clean:3 gtr_echo:2 | 1.3.4.3...4.3.1. ; X---..x---x-x-x- ; X--x--X-..m.X---
c2 gtr_dist:4 gtr_heavy:3 gtr_crunch:3 | X-------X---..x- ; X-----X---X-----
arp gtr_echo:3 gtr_clean:3 | 3---4.5-----4.5. ; 1.3.5...3.4.5...
l gtr_valve:4 gtr_echo:4 gtr_lead:2 | kind=hook dens=.53 leap=.45 orn=.28 | rock
h minor iadd9 bVImaj7 bIII bVII ; major I iii vi IVadd9 ; dorian i7 bIII IV i ; minor i bIII iv bVI

@grunge|Grunge|rock|rock
paths i8 a16 b16 | i4 a8 p4 b16 | a16 b8 s8 a8 b16 e4 | k8 a16 b16 c8 b8 e8
bpm 99 82 114
feel hum=.33 s16=.14 lay=13
char en=.83 va=.17 de=.6 me=.52 ha=.24 im=.34
sig c=1 b=.95 d=.86 s=.98 l=.79
mix rev=.31 dec=1.55 dly=.07 drive=.41 bright=.41 wide=.45 bass=1.07
d0 k:X.........x..... i:....x.......x... h:x...x...x...x...
d1 k:X.......x.x..... s:....X.......X..o h:X.x.x.x.X.x.x.x.
d2 k:X..x....X.x...x. s:....X.......X... o:X.x.X.x.X.x.X.x.
d3 k:X.....x.X.x..... s:....X.......X..x r:X.x.X.x.X.x.X.x. t3:.........x.x..x.
b bass_pick:5 bass_finger:3 bass_flat:2 | R---..5-R-7----- ; R--r....R-5---a- ; R-.g..R-R---5-7-
c gtr_dist:5 gtr_heavy:3 gtr_crunch:2 | X---m.m.X-x----- ; X--x....X-x---x- ; X---..x-X---m.x.
c2 gtr_clean:4 gtr_echo:2 gtr_crunch:2 | 1---..3-4---3--- ; 1.3...4-3.1-----
l gtr_valve:6 gtr_lead:3 gtr_crunch:2 | kind=riff dens=.41 leap=.44 orn=.38 | rock
fx crash=1 rise=0 fill=rock
h minor i5 bIII5 iv5 bVI5 ; phrygian i5 bII5 i5 bVII5 ; dorian i5 bIII5 IV5 bIII5 ; minpenta i5 i5 bIII5 iv5

@poppunk|Pop punk|rock|punk
paths i4 b8 a16 p4 b8 | i8 a16 p4 b16 | a16 p4 b16 c8 b16 e4 | k8 a16 b16 s8 b16 e4
bpm 171 152 188
feel hum=.14
char en=.88 va=.79 de=.73 me=.86 ha=.12 im=.16
mix dly=.05 rev=.22 bright=.62 wide=.55 drive=.27
sig l=1 c=1 b=.92 s=.91
d0 k:X...x... h:X.x.X.x.
d1 k:X.....x.X.x..... s:....X.......X... h:X.x.X.x.X.x.X.x.
d2 k:X...x..xX...x... s:..X...X...X...X. h:X.x.X.x.X.x.X.x.
d3 k:X.x...x.X.x...x. s:....X.......X..x r:X.x.X.x.X.x.X.x. y:X.......X.......
b bass_pick:6 bass_finger:2 | rrrrrrrr ; R-rrR-r5 ; rrr5rr7a
c gtr_dist:5 gtr_crunch:3 gtr_heavy:1 | rrrrX-x- ; X-xxX-xx ; X-r.X-rr
c2 gtr_crunch:4 gtr_clean:3 gtr_dist:2 | X------- ; 1.3.4.3.1.3.4.3.
l gtr_valve:4 gtr_lead:3 gtr_clean:3 | kind=hook dens=.68 leap=.33 orn=.2 | pop
h major I5 V5 vi5 IV5 ; major vi5 IV5 I5 V5 ; major I5 IV5 ii5 V5 ; major I5 iii5 IV5 V5

@progressiverock|Progresivní rock|rock|rock
paths i8 a16 c16 b8 | i16 a8 s8 c8 b16 | s16 k8 a8 c8 b16 e8 | c8 s16 a16 b8 a8 e4
bpm 126 104 146
metre 7:4 4:5 6:2
feel hum=.18
char en=.73 va=.42 ha=.74 me=.78 de=.7 im=.73
sig f=.95 m=1 b=.95 a=.84 c=.95 l=.94
mix rev=.47 dec=2.3 dly=.2 wide=.67 drive=.18
d0 k:X.....x.....x... h:X.x.x.X.x.x.X.x.
d1 k:X.....x.....x... s:....X.....x...X. h:X.x.x.X.x.x.X.x.
d2 k:X.x...X.x...X... s:....X.....X...x. r:X.x.x.X.x.x.X.x. t2:..........x.....
d3 k:X..x..X..x..X.x. s:....X.....X...X. r:X.x.x.X.x.x.X.x. t3:..............xx
b bass_pick:5 bass_finger:4 | R-5-7-R-3-5-O-5- ; R--5--R--7--5-a- ; R-r.5-R-r.7-R-5-
c gtr_crunch:4 gtr_clean:3 organ:4 | X---..X---..X--- ; 1.3.4.1.3.5.4.3. ; X--x--X--x--X-x-
c2 organ:4 gtr_valve:3 piano:2 | X-----x-----X--- ; 1..3..4..3..5.4.
pad strings:4 strings_synth:2 organ_soft:3 | X---------------
arp gtr_clean:3 organ:3 piano:2 | 1.3.5.2.3.5.4.5. ; 1321432154316431
l gtr_valve:5 organ:4 gtr_lead:3 lead_saw:1 | kind=theme dens=.61 leap=.55 orn=.48 | rock
h lydian Imaj7 II Iadd9 II ; dorian i7 bVII IV6 i7 ; minor iadd9 bVImaj7 iv7 bVII ; mixolydian I bVII IV I

@psychedelicrock|Psychedelický rock|rock|indie
paths i16 a16 b8 | i8 a8 s8 b16 | c16 s16 a8 b16 o8 | a8 s32 k8 b8 o16
bpm 104 82 127
metre 4:7 6:2
feel hum=.32 s16=.19 lay=8
char en=.62 va=.49 ha=.52 me=.55 de=.53 im=.84
mix rev=.77 dec=3.1 dly=.49 wide=.89 drive=.22
sig p=.8 a=.86 d=.85 l=.95 m=.82
d0 k:X.......x....... h:x...x...x...x...
d1 k:X.....x.x....... s:....X.......x... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x...x..... s:....X....o..X... r:X.x.X.x.X.x.X.x. t3:..x...........x.
p2 tb:....x..x....x..x
b bass_finger:4 bass_flat:3 bass_pick:3 | R--5--7-R---5-7- ; R---3-5-7---5-3- ; R-----5-R-..7-5-
c gtr_echo:4 gtr_crunch:3 organ:3 | X-------x-----x- ; 1.3.5.4.3.5.4.3. ; X---..x---x-----
c2 organ:4 gtr_valve:2 gtr_clean:3 | X-----x--------- ; 3-----4-5---4---
pad organ_soft:4 strings:2 | X---------------
arp gtr_echo:4 organ:2 | 5.3.4.3.5.3.4.3. ; 1..3..5..3..4.3.
l gtr_echo:4 gtr_valve:5 organ:3 | kind=solo dens=.46 leap=.43 orn=.61 | long rock
fx crash=.65 rise=0 fill=tom
h dorian i7 i7 IV7 IV7 ; mixolydian I bVII I bVII ; phrygian i bII i i ; dorian i7 bIII IV i7

@newwave|New wave|rock|indie
paths i8 a16 b8 | i4 b8 a8 p8 b8 | a16 s8 b8 c8 b16 o8 | k8 a16 p4 b16 s8 o8
bpm 132 115 148
metre 4:1
feel hum=.12 lay=-3
char en=.73 da=.78 ac=.51 va=.52 de=.57 me=.81 im=.22
mix rev=.39 dec=1.6 dly=.15 wide=.77 drive=.12
sig c=.93 b=1 a=.87 l=.85 k=.84 s=.82
kit kit_rock:5 wave:2
d0 k:X...x...X...x... h:..x...x...x...x.
d1 k:X...x...X.....x. s:....X.......X... h:x.X.x.X.x.X.x.X.
d2 k:X...X...X...X... s:....X.......X... h:x...x...x...x... o:..X...X...X...X.
d2 k:X.x...x.X...x... s:....X.......X..o h:x.X.x.X.x.X.x.X. t2:..........x...x.
p2 tb:....x.......x...
b bass_pick:6 bass_finger:4 | Rr5rOr5r ; R-5-O-57 ; RrR5rr75
c gtr_clean:5 gtr_funk:4 gtr_echo:3 | ..x...X...x...X. ; m.x.m.x.m.x.mmX. ; X.x...x.m.X...x.
c2 organ:3 brass_synth:2 synth_stab:1 | X-------....x--- ; ..x...x.......X.
arp arp_square:3 gtr_clean:3 fm_piano:2 | 1.3.5.3.1.3.4.3. ; 1..3..4..3..4.3.
pad strings_synth:4 organ_soft:2 | X---------------
l gtr_echo:5 lead_square:3 gtr_clean:4 lead_saw:2 | kind=hook dens=.51 leap=.41 orn=.12 | pop
fx crash=.66 rise=0 fill=tom
h minor i bIII bVII iv ; dorian i IV i bVII ; major I iii IV V ; mixolydian I bVII IV bVII

@alternativemetal|Alternativní metal|rock|metal
paths i8 a8 b16 | i4 a16 p8 b8 | a16 b16 k8 c8 b16 e4 | k8 a8 b8 s8 c8 b16 e8
bpm 116 96 138
metre 4:8 7:1
feel hum=.19 lay=6
char en=.87 da=.46 me=.66 de=.61 va=.2 ha=.3 im=.36
mix rev=.33 dec=1.8 dly=.15 drive=.31 wide=.45 kick=1
sig c=1 d=.91 b=.9 l=.85 k=.97 s=.88
d0 k:X.....x......... h:X...x...X...x...
d1 k:X..x..x...x..... s:....X.......X... h:X.x.x.x.X.x.x.x.
d1 k:X.....x.X..x..x. s:....X....o..X... h:X...x...X...x... t3:..x.......x.....
d2 k:X..x..X...x..x.. s:....X.......X... r:X.x.X.x.X.x.X.x.
d3 k:X..x..X..x..X.xx s:........X....... y:X.....X.....X...
b bass_pick:6 bass_finger:4 | R..r..R---5----- ; R-----5-R..r..7. ; R..r..R-..5..7..
c gtr_heavy:6 gtr_dist:4 gtr_crunch:1 | X..r..X---r..... ; r..r..X-..r..X.. ; r..r..X---..X---
c2 gtr_clean:4 gtr_dist:3 gtr_echo:2 | 1---3-4---5-4--- ; X-----X---X-----
l gtr_valve:6 gtr_lead:3 gtr_echo:3 | kind=hook dens=.46 leap=.45 orn=.29 | rock long
h minor i5 bVI5 i5 bIII5 ; phrygian i5 bII5 iv5 i5 ; minor i5 i5 bVII5 iv5 ; phrygian i5 bII5 bVI5 i5

@metalcore|Metalcore|rock|metal
paths i8 a16 b8 | i4 a8 k8 b16 | a16 b16 k16 c8 b16 k8 e4 | a8 c8 a16 k16 b16 e8
bpm 154 136 178
metre 4:1
feel hum=.09
char en=.96 de=.78 va=.18 ha=.21 me=.7 im=.31
sig k=1 s=.96 c=1 d=.86 l=.85 b=.91
mix rev=.25 dec=1.3 dly=.07 kick=1.03 bright=.56 wide=.42 drive=.36
d0 k:X..x..x......... h:X...x...X...x...
d1 k:X..x..x...xx..x. s:........X....... h:X...X...X...X...
d1 k:X.xx..x.X..x..x. s:........X....... h:X.x.x.x.X.x.x.x.
d2 k:X.xxX.xxX.x.X.xx s:....X.......X... r:X.x.x.x.X.x.x.x.
d2 k:X..x..x...xx..x.|X..x..x...xx.xx. s:........X....... y:X...x...X...x...
d3 k:X.xxX.xxXxxxX.xx s:....X.......X... r:X.x.X.x.X.x.X.x. C:X.......X.......
b bass_pick:7 bass_finger:2 | r..r..r...rr..r. ; r.rrr.rrR---5--- ; R-----r...rr..r.
c gtr_heavy:7 gtr_dist:4 | r..r..r...rr..r. ; r.rrr.rrX---X--- ; X-----r...rr..r.
c2 gtr_dist:5 gtr_heavy:5 gtr_crunch:2 | X-------X------- ; X-----X---X-----
arp gtr_valve:5 gtr_lead:3 | 1.341.541.341.54 ; 1.3.4.5.1.3.5.4.
l gtr_valve:5 gtr_lead:4 | kind=riff dens=.64 leap=.44 orn=.33 | rock
fx crash=1 rise=0 fill=rock
h minor i5 bVI5 iv5 bVII5 ; minor i5 i5 bVI5 iv5 ; phrygian i5 bII5 i5 i5 ; harmonic i5 bVI5 iv5 V5

@numetal|Nu metal|rock|metal
paths i8 a16 p4 b8 | i4 k8 a16 b8 | a16 b8 k8 a8 b16 e4 | c8 a16 p4 b8 k8 b8 e4
bpm 94 82 109
metre 4:1
feel hum=.13 s16=.24 lay=10
char en=.87 da=.71 me=.44 de=.57 va=.13 ha=.13 im=.27
sig k=1 s=1 b=1 c=1 l=.61 a=.42
mix rev=.18 dec=1.1 dly=.06 kick=1.07 bass=1.14 bright=.44 wide=.4 drive=.39
d0 k:X.....x...x..... i:....x.......x... h:x.x.x.x.x.x.x.x.
d1 k:X..x..x...x..... s:....X..o....X... h:X.x.x.x.X.x.x.x.
d1 k:X.....xx..x...x. s:....X.......X..o h:X.xox.x.X.xox.x.
d2 k:X..x..x..xx...x. s:....X.......X... o:X...x...X...x... t3:......x.......x.
d3 k:X.....xx..x...x. s:....X.......X... r:X.x.X.x.X.x.X.x. y:X.......X.......
b bass_finger:6 bass_pick:4 | R..g..r...O..... ; R..r..g...R-..r. ; R-..g.rr..O...g.
c gtr_heavy:7 gtr_dist:4 | X..r..m...X..... ; r..m..r...X---.. ; X-..m.rr..X...r.
c2 gtr_echo:3 gtr_clean:3 gtr_dist:3 | 1-------....3--- ; X---------x-----
arp gtr_echo:4 gtr_clean:2 | .......4..3----- ; 1---------3...4.
l gtr_valve:4 gtr_lead:2 gtr_echo:3 | kind=riff dens=.34 leap=.33 orn=.13 | sync
fx crash=.84 rise=0 fill=rock
h phrygian i5 i5 bII5 i5 ; phrygian i5 iv5 bII5 i5 ; minpenta i5 bIII5 i5 i5 ; minor i5 i5 iv5 i5

@deathmetal|Death metal|rock|metal
paths i4 a16 c8 b16 | i8 a8 b16 a8 | c8 a16 s16 c8 b16 a8 e4 | s16 k8 c16 a16 b16 e8
bpm 198 174 222
metre 4:1
feel hum=.1
char en=1 da=.17 de=.94 me=.38 ha=.15 va=.04 im=.48
sig c=1 k=1 s=1 b=.93 h=.89 l=.69
mix rev=.17 dec=1.1 dly=.03 kick=1 bass=1.04 bright=.47 wide=.4 drive=.35
d0 k:X.xx..x.X.xx..x. h:X...X...X...X...
d1 k:X.xxX.xxXxxxX.xx s:....X.......X... h:X...x...X...x...
d1 k:X.x.X.x.X.x.X.x. s:.x.x.x.x.x.x.x.x r:X.x.X.x.X.x.X.x.
d2 k:XxxxXxxxXxxxXxxx s:X.x.X.x.X.x.X.x. r:X.x.X.x.X.x.X.x.
d2 k:X.xxXxxxX.xxXxxx s:..X...X...X...X. r:X.x.X.x.X.x.X.x.
d3 k:XxxxXxxxXxxxXxxx s:.x.x.x.x.x.x.x.x r:X.x.X.x.X.x.X.x. C:X...............
b bass_pick:5 bass_finger:4 | r.rrr.rrrrrrr.rr ; rrrr5555rrrr3333 ; r.rr..r.r.rr..5.
c gtr_heavy:5 gtr_dist:4 | r.rrr.rrrrrrX-rr ; 1111222211113333 ; r.rr..X-r.rr..X-
c2 gtr_dist:5 gtr_heavy:4 gtr_crunch:2 | X---r.rrX---r.rr ; 1.1.2.2.1.1.3.3.
l gtr_valve:4 gtr_lead:5 gtr_dist:2 | kind=riff dens=.75 leap=.59 orn=.56 | sixteenth
fx crash=.91 rise=0 fill=rock
h phrygian i5 bII5,i5 iv5 bII5 ; minor i5 i5,bV5 i5 iv5 ; phrygian i5 i5,bII5 bIII5 bII5,i5 ; harmonic i5 bVI5 i5 V5

@blackmetal|Black metal|rock|metal
paths i16 a16 b16 | i8 a16 c16 b16 | a16 c16 b16 a16 o8 | c16 s16 a16 b16 o16
bpm 184 162 212
metre 4:1
feel hum=.16
char en=.96 da=.14 de=.88 me=.74 ha=.36 va=.04 im=.25
sig c=1 d=.9 k=.92 s=1 l=.86 h=.94
mix rev=.51 dec=2.3 dly=.12 kick=.81 bass=.84 bright=.69 wide=.63 drive=.28
d0 k:X.......X....... h:X.x.x.x.X.x.x.x.
d1 k:X.x.X.x.X.x.X.x. s:..X...X...X...X. h:X.x.X.x.X.x.X.x.
d2 k:X.x.X.x.X.x.X.x. s:.x.x.x.x.x.x.x.x r:X.x.X.x.X.x.X.x.
d2 k:XxxxXxxxXxxxXxxx s:X.x.X.x.X.x.X.x. r:x.x.x.x.x.x.x.x.
d3 k:X.x.X.x.X.x.X.x. s:.x.x.x.x.x.x.x.x o:X.x.X.x.X.x.X.x. y:X.......X.......
b bass_pick:6 bass_finger:3 | rrrrrrrr ; rrrr5555 ; R-------R-------
c gtr_dist:6 gtr_crunch:3 gtr_heavy:2 | 1111333311113333 ; 1111111122223333 ; 3333444433332222
c2 gtr_dist:5 gtr_heavy:3 gtr_crunch:2 | X--------------- ; X-------X------- ; x.x.x.x.x.x.x.x.
l gtr_valve:5 gtr_lead:4 gtr_dist:2 | kind=theme dens=.61 leap=.36 orn=.15 | rock long
fx crash=.85 rise=0 fill=rock
h minor i i bVI iv ; minor i iv bVII v ; phrygian i bII i iv ; harmonic i iv bVI V

@symphonicmetal|Symfonický metal|rock|metal
paths i16 a16 b16 | i8 a8 p8 b16 | c16 s16 a8 b16 b8 e8 | a16 k8 c16 p8 b16 e4
bpm 148 126 170
metre 4:7 6:2
feel hum=.15
char en=.92 da=.24 me=.92 de=.82 ha=.6 va=.32 im=.33
sig c=1 d=.87 p=1 a=.86 x=.83 l=1 m=.93 k=.92
mix rev=.53 dec=2.35 dly=.11 kick=.93 bass=.98 wide=.7 drive=.25
d0 k:X.......X....... r:x...x...x...x...
d1 k:X.xxX.xxX.xxX.xx s:....X.......X... h:X...X...X...X...
d2 k:XxxxXxxxXxxxXxxx s:....X.......X... r:X.x.X.x.X.x.X.x.
d3 k:X.xxXxxxX.xxXxxx s:....X.......X..x y:X.......X....... r:X.x.X.x.X.x.X.x.
b bass_pick:5 bass_finger:3 | r.rrr.rrr.rrr.rr ; R-5-R-5-R-5-R-5- ; r.r.r.r.5.5.7.7.
c gtr_heavy:5 gtr_dist:5 | r.rrr.rrX---X--- ; X-------X------- ; X-r-X-r-X-r-X-r-
c2 strings:5 horns:4 | X-------X------- ; 3-------4---5---
arp strings_spic:5 violin:1 | 1.3.5.3.1.3.5.3. ; 1323132413231423
pad strings:5 choir:4 | X---------------
stab brass:3 horns:4 | X-------....X--- ; X---..x-X-------
l violin:4 gtr_valve:5 gtr_lead:3 strings:3 | kind=theme dens=.57 leap=.47 orn=.42 | rock long
fx crash=.87 rise=.06 fill=rock
h harmonic i iv bVI V ; minor i bIII bVI bVII ; harmonic i bVI i V7 ; minor i bVII iv bVI

@bluegrass|Bluegrass|rock|country
paths i4 a16 b16 | i4 b8 a16 b8 | s16 a8 s16 b16 a8 e4 | a16 s16 c8 s16 b16 e4
bpm 156 136 180
metre 4:1
feel s8=.04 hum=.21 lay=-4
char en=.76 da=.76 ac=1 de=.66 me=.9 va=.89 im=.8
sig c=1 d=.95 a=1 b=.97 l=1 m=.74
mix rev=.26 dec=1.3 dly=0 bright=.63 bass=.93
b bass_upright:6 contrabass:4 | R-..5-.. ; R...5... ; R-..5-a.
c gtr_steel:6 gtr_nylon:2 | B...x...F...x... ; B...x.x.F...x.x. ; B...X.xoF...X.xo
c2 banjo:4 gtr_steel:5 gtr_nylon:3 | ..T...T. ; ..x...x.
arp banjo:6 gtr_steel:3 | 1.3.4.1.3.4.1.4. ; 1.3.4.3.1.3.4.3. ; 1.3.4.1.3.4.3.1.
l violin:6 banjo:5 gtr_steel:4 | kind=tune dens=.85 leap=.39 orn=.55 | reel
fx crash=0 rise=0 fill=none
h major I I IV I I I V V ; major I IV I I I V I I ; majpenta I I I V I IV V I

@folkrock|Folk rock|rock|rock
paths i8 a16 b8 | i4 a8 p8 b16 | a16 b8 s16 c8 b8 e4 | c8 a16 b8 a8 b16 e4
bpm 115 94 137
metre 4:7 6:2
feel hum=.25 s16=.09 lay=4
char en=.71 da=.57 ac=.87 me=.82 de=.59 va=.61 im=.47
sig c=1 d=.96 b=.82 l=.91 q=.74
mix rev=.38 dec=1.7 dly=.11 drive=.14 bass=.98 wide=.7
kit kit_rock:6 kit_brush:1
d0 k:X.......x....... h:..x...x...x...x.
d1 k:X.....x.X....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X.....x.X.x..... s:....X.......X..o r:X.x.X.x.X.x.X.x.
d2 k:X.x...x.X....... s:....X..o....X... h:X.x.X.x.X.x.X.x.
p1 tb:....x.......x...
p2 tb:..x.X.x...x.X.x.
b bass_flat:4 bass_finger:5 bass_pick:2 | R-..5-.. ; R---5-7- ; R-3-5-a-
c gtr_steel:7 gtr_clean:2 | X---x.xo.xx.x.xo ; B...x.x.F.x.x.x. ; X-x.X-x-..x.X-x-
c2 gtr_crunch:4 gtr_clean:5 organ:2 | X-------X------- ; ..3-4---5---4---
arp gtr_clean:4 gtr_echo:2 | 1.3.5.3.4.3.5.3. ; 1...3.4.5...3.4.
l harmonica:4 gtr_clean:4 gtr_twang:3 violin:3 | kind=hook dens=.5 leap=.34 orn=.45 | folk
fx crash=.7 rise=0 fill=drum
h mixolydian I bVII IV I ; major I IVadd9 vi V ; major I V IV I ; dorian i bVII IV i

@indiefolk|Indie folk|rock|folk
paths i8 a16 b8 | i4 a8 c8 b8 | a16 b8 c8 b16 o8 | s8 a8 p8 b16 b8 o8
bpm 91 74 114
metre 4:5 6:4 3:1
feel hum=.4 s16=.06 lay=6
char en=.41 ac=.98 me=.69 de=.47 va=.46 im=.28
sig c=1 d=.66 a=.87 l=.87 b=.65 p=.63
mix rev=.56 dec=2.3 dly=.08 bass=.88 bright=.48 glue=.24
d0 h:....o.......o...
d1 k:x.......x....... i:....o.......x... h:..o...o...o...o.
d2 k:X.....x.X....... s:....x.......x... h:x.o.x.o.x.o.x.o.
p2 tb:....x.......x... sk:x.xox.x.x.xox.x.
b bass_upright:6 contrabass:4 | R-------5------- ; R---------5---a- ; 6:R-----5-----
c gtr_steel:6 gtr_nylon:3 | B.3.4.3.F.3.5.3. ; B..3..4.F..3..4. ; 6:B.3.4.F.3.5.
c2 piano_soft:4 gtr_nylon:3 | 3-------5---4--- ; 6:1-----3-----
arp banjo:4 gtr_steel:4 | 1.3.4.3.4.3.5.3. ; 6:1.3.4.3.5.4.
pad strings:4 cello:3 | X---------------
l violin:3 gtr_steel:4 cello:3 piano_soft:2 | kind=hook dens=.43 leap=.34 orn=.31 | folk long
fx crash=.1 rise=0 fill=none
h major Iadd9 vi7 IVadd9 I ; minor i7 bVImaj7 bIII bVII ; major vi7 IVmaj7 Iadd9 V ; dorian i7 IV i7 bVII

@countrypop|Country pop|rock|country
paths i4 a16 p4 b8 | i4 b8 a8 p4 b8 | a16 b8 s8 c8 b16 e4 | c8 a8 p8 b16 b8 e4
bpm 109 88 130
metre 4:1
feel s8=.04 hum=.18 lay=3
char en=.69 ac=.76 me=.9 va=.73 de=.64 im=.27
sig c=1 d=.85 b=.82 l=1 s=.84 a=.76
mix rev=.38 dec=1.7 dly=.11 bright=.61 bass=1.04 glue=.55
kit kit_rock:6
d0 k:X.......x....... i:....x.......x... h:x...x...x...x...
d1 k:X.....x.X....... s:....X.......X... h:X.x.x.x.X.x.x.x.
d2 k:X.....x.X.x...x. s:....X.......X... r:X.x.X.x.X.x.X.x.
d2 k:X.x.....X.x..... s:....X..o....X..o o:..x...x...x...x. h:X...x...X...x...
p2 tb:....X.......X... sk:x.x.x.x.x.x.x.x.
b bass_finger:5 bass_flat:3 bass_pick:2 | R-----5-R---5--- ; R-..r.R-5---5-a- ; R-r...r.R-r...5.
c gtr_steel:6 gtr_clean:2 | X---x.xo.xx.x.xo ; B...x-x-F...x-xo ; X-x.X-xx..x-X-x-
c2 gtr_twang:4 gtr_clean:3 piano_bright:2 | 3-----4-5---4--- ; X-------X-------
arp banjo:4 gtr_twang:3 | 1.3.4.3.1.3.4.5. ; 1..3..4..3..4.3.
pad organ_soft:4 strings:2 | X---------------
l gtr_twang:6 violin:4 gtr_valve:2 | kind=hook dens=.57 leap=.38 orn=.54 | pop
fx crash=.79 rise=0 fill=drum
h major I V vi7 IVadd9 ; major I IVadd9 I V ; major vi IV I V ; major I V/7 vi IV

@singersongwriter|Písničkářská tvorba|rock|folk
paths i4 a8 a8 b8 | i4 a8 b8 | a16 c8 b8 a8 e4 | c8 a8 b8 a8 b8 e4
bpm 81 66 100
metre 4:6 3:2 6:2
feel s16=.06 hum=.5 lay=11
char en=.31 ac=1 me=.79 de=.33 va=.48 im=.24
sig c=1 l=1 b=.48 d=.59 m=.83
mix rev=.32 dec=1.55 dly=.03 bass=.84 bright=.47 wide=.52
b bass_upright:6 contrabass:2 bass_flat:2 | R--------------- ; R-------5------- ; 3:R-----------
c gtr_steel:6 gtr_nylon:4 piano:3 | B.3.5.3.F.3.4.3. ; B---..3-F.3.4--- ; B...x-x.F...x-x. ; 3:B.3.5.3.4.3. ; 6:B.3.5.F.4.3.
c2 cello:3 gtr_nylon:3 piano_soft:2 | 3-------4------- ; 5-----------4---
l gtr_steel:5 harmonica:3 gtr_nylon:4 piano:3 | kind=hook dens=.47 leap=.31 orn=.38 | folk long
fx crash=0 rise=0 fill=none
h major I V/7 vi7 IVadd9 ; major I V/7 vi iii IV I/3 ii7 V ; minor i bIII iv bVII ; major vi IV I V

@irishfolk|Irský folk|world|celtic
paths i4 a16 b16 | a8 a8 b8 b8 | a16 b16 c16 a8 b8 e4 | c8 a16 b16 a16 b16 e4
bpm 132 112 152
metre 4:6 6:4
feel s16=.1 hum=.23 lay=-2
char en=.7 da=.78 me=.91 de=.6 va=.72 im=.54
sig l=1 q=.95 c=.88 d=.75 m=.89
mix rev=.31 dec=1.35 dly=0 bright=.59 wide=.66
p0 fr:X.....x.X.......
p1 fr:X..ox.x.X..ox.x.
p2 fr:X.xox.xxX.xox.xx
p2 fr:X.oxx.oxX.xox.xx|X.xox.xxX.xox.xo
b bass_upright:6 contrabass:3 | R-..5-.. ; R---5--- ; 6:R-----5-----
c gtr_steel:7 gtr_nylon:2 | B.x.X..xF.x.X..x ; X-x.X-x.X-xxX-x. ; 6:B.x.x.F.x.x.
c2 accordion:5 banjo:3 | ..X...X. ; 1.3.4.3.1.3.5.3. ; 6:..x.x...x.x.
arp banjo:4 gtr_steel:2 | 1.3.4.3.1.3.5.3. ; 6:1.3.4.3.5.4.
l violin:6 flute:4 accordion:3 banjo:2 | kind=tune dens=.92 leap=.31 orn=.82 | reel
h dorian i bVII i i ; major I IV I V ; mixolydian I bVII I IV ; dorian i IV i bVII
)MG"
