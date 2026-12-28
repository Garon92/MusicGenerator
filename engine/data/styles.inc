R"MG(
# Styles as data. Every pattern is one bar (bars are parted by |), 16 steps = sixteenths, 12 = triplets, 8 = eighths.
# Drums: X accent, x normal, o ghost, ? maybe.   Bass: R root, r short root, O octave, 5 3 7 chord tones, a approach, s step, g dead note, - hold.
# Chords: X x o whole chord, 1-8 single notes of the chord, B low root, F low fifth, T top notes, m dead strings, - hold.
# A pattern may start with "3:" (3/4) or "6:" (6/8). Harmony: one token per bar, a comma splits the bar in halves.

cells long x-------x------- ; x-----------x--- ; x--------------- ; x-------....x--- ; ....x-----------
cells pop x--.x--.x-x-x--- ; x-x-x---x--.x--- ; ..x-x-x-x---x--- ; x---x-x-x--x---- ; x--x--x-x---.... ; ..x-x-x-x-x-x--- ; x-x-x-x-x------- ; x---..x-x-x-x---
cells dance x..x..x..x..x.x. ; x..x..x.x..x.... ; x.x..x.x..x..x.. ; x--x--x--x--x--- ; ..x..x..x..x..x. ; x..x.x..x..x.x..
cells sync x..x-.x-..x-x--- ; .x-x-.x-x--.x--- ; x-.x-.x-....x-x- ; ..xx-.x-x--..... ; x-x..x-.x---.... ; .x.x-x--..x-x---
cells swing x-.x-xx---x- ; x-xx-xx-xx-- ; ..xx-xx-xx-- ; x-----..xx-x ; x--x-xx-.... ; ...x-xx-xx-x ; x-xx-x...x-- ; ..xx-xx-----
cells blues x-.x-xx----- ; ..xx-xx-.... ; x-xx-x...... ; x--..xx-x--- ; ..xx-x-----. ; x-x..xx-xx--
cells folk x---x-x-x---x--- ; x-x-x-x-x---x--- ; x---x---x-x-x--- ; x-----x-x---x--- ; x-x-x---x-x-x---
cells reel x-x-x-x-x-x-x-x- ; x---x-x-x-x-x-x- ; x-x-x---x-x-x-x- ; x-x-x-x-x---x---
cells rock x---x---x-x-x--- ; x-x-x-x---x-x--- ; ..x-x-x-x------- ; x-----x-x-x-x--- ; x---x-x---x-x---
cells latin x--x--x-..x-x--- ; ..x-x--x--x-x--- ; x-..x-x--x--x--- ; .x-x-x--x--x-... ; x--x--x--x--x---
cells waltz 3:x-------x--- ; 3:x---x---x--- ; 3:x-----x-x--- ; 3:x---x-x-x--- ; 3:x-----------
cells six 6:x-x-x-x---x- ; 6:x---x-x---x- ; 6:x-----x----- ; 6:x-x-x-x-x-x- ; 6:x---x-x-----
cells sixteenth x.xxx.x.x.xxx.x. ; xxx.x.xxx.x.x--- ; x.x.xxx.x-..xxx. ; x..xxx.x..x.x---

# Two-bar drum phrases for the different styles. Within a set the first choice
# is the straightest and the last leans furthest into syncopation. A single
# bar is repeated. Styles without a kicks line keep the feet from d0..d3.
rhythms motor X.......X.......|X.......X.....x. ; X.......X.x.....|X.....x.X....... ; X...X...X...X... ; X..x....X.......|X.....x.X.....x. ; X.....x...x.....|X..x....X.x.....
rhythms backbeat X.......x.......|X.......X.x..... ; X.x.....X.......|X.....x.X....... ; X.......x.x.....|X.x.....x.x...x. ; X..x....X.....x.|X.....x...x.....
rhythms pocket X.......X.....x.|X.....x.X....... ; X.....x...x.....|X.....x.X.....x. ; X..x....X.x.....|X..x..x..x...... ; X..x...x..x.....|X....x.x..x...x.
rhythms loose X.......x.x.....|X.....x.X....... ; X..x......x.....|X......x.x....x. ; X......x..x.....|X.....x....x.... ; X..x...x.X......|X..x....x..x..o. ; X.....x..x......|X..x..x...xx....
rhythms breaks X.........X.....|X.......o.X..... ; X.x.......X.....|X.........X...x. ; X.........X.....|X..x......X..x.. ; X..x......X.....|X.....o...X....o
rhythms half X.........x.....|X.....x......... ; X.....x.........|X.x.......x..... ; X..x.........x..|X.....x...x..... ; X......o..x.....|X..x..x......x..
rhythms slap X.x.....X.x.....|X.....x.X.....x. ; X..x..x...x.....|X..x..x..x....x. ; X.....x..x...x..|X.x....x..x..... ; X..x...x..x.....|X....x.x..x..x..
rhythms train X.......X.......|X.......X.....o. ; X.......X.x.....|X.......X....... ; X.....x.X.......|X.......X.....x.
rhythms double X.x.X.x.X.x.X.x.|X.xxX.x.X.xxX.x. ; X.xxX.xxX.x.X.xx ; X...X.xxX...X.xx|X.xxX.xxX...X.xx ; X..xx..xX..xx..x|X..xx..xX.xxX.xx
rhythms shuffle X.....x.....|X....ox..... ; X.....X.x...|X.x...x..... ; X....xX.....|X....xx....x
rhythms cross x.....x.....x...|....x.....x..... ; x..x..x...x..x..|x..x..x...x...x. ; ....x.....x.....|x.....x.....x... ; x..x..x...x..x..|...x..x...x..x..
rhythms drop ........x.......|........x.....o. ; ........x...o...|........x....... ; .......ox.......|........x.....o.

rhythms floor ..X...X...X...X. ; x.X.o.X.x.X.o.X. ; ..Xo..X...Xo..X.|o.X...Xo..X...Xo ; ..X.x.X...X.x.X.|..X.x.X.o.X...X. ; .oX...Xo.oX...X.|o.Xo..X..oX...Xo
rhythms eighth X...x...X...x...|X...x...X.x.x... ; X.o.x.o.X.o.x.o. ; X.x.x...X.x.x...|X.x.x...X.x.x.x. ; x...X.x.x...X.x.|x...X.x.x.x.X.x. ; X.xox.x.X.xox.x.|X.x.x.xoX.x.x.xo
rhythms wave X...x...X...x... ; x.o.x.o.x.o.x.o. ; x.x...x.x.x...x.|x.x...x.x.x.x.x. ; ..X...X...X...X.|o.X...X.o.X...Xo ; x..ox.x.x..ox.x.|x.xox.x.x.xox.xo
rhythms dusty X.o.x.o.X.o.x.o. ; x...x.o.x...x.o.|x.o.x...x.o.x.o. ; x.x.x..ox.x.x..o|x...x..ox.x.x.o. ; x..ox.x.x..ox...|x..ox...x.o.x..o ; x.ox..x.x..ox.x.|x..ox.xo..x.x..o
rhythms cut X.o.x.o.X.o.x.o. ; x.x...x.x.x...x.|x.x.x.x.x.x...xo ; x..ox.x.x..ox.x.|x.x.x..ox.x.x..o ; x.xox.xox.xox.xo ; x.xxx..ox.x.x..o|x..oxox.x.xxx.xo
rhythms sync x.o.X.o.x.o.X.o. ; x.xox.x.x.xox.x.|x.x.X.xox.x.X.xo ; x.xxx.x.x.xxx.x.|x.xxx..ox.xxx.xo ; x..x..x.x..x..x.|x..x..x..x..x.x. ; x.xoxoxox.xoxoxo
rhythms skank ..X...X...X...X. ; o.x.o.x.o.x.o.x. ; o.xo..x.o.xo..x.|o.x...xo..x...xo ; ..xo..xo..xo..xo|o.x...xo..xo..x.
rhythms ride x..X..x..X.x|x..X.xx..X.. ; x..X.xx..X.x ; x..X.xx..X..|x.xx.xx..X.x ; x.xx..x..X.x|x..X.xx.xx.x
rhythms brushes x..x..x..x..|x..x..x..x.o ; x..x.ox..x.o ; x..x..x.ox..|x.ox..x..x.o
rhythms latin x...x...x...x...|x.x.x.x.x.x.x.x. ; x.o.x.o.x.o.x.o. ; x.x...x.x.x...x.|..x.x...x.x.x.x. ; x.xox.x.x.xox.x.|x.x.x.xox.x.x.xo
rhythms bell x...x.x.x...x.x. ; x...x.x.x...x.x.|x.x.x...x...x.x. ; x...x.x.x.x...x.|x...x.x.x...x.x. ; x.x.x...x.x.x...|x...x.x.x...x.x.
rhythms oom ..o.x.....o.x...|....x.......x... ; ....x.......x... ; ....x.o.....x.o.|....x.......x.o.

# At the peak the hats can keep the eighths going and still change the
# sixteenths around them. In club grooves the open hat owns the offbeats.
rhythms club x.xox.xox.xox.xo ; .oxx.oxx.oxx.oxx ; xox.xox.xox.xox. ; xoxo..xxxoxo..xx|x.xo.oxxx.xo.oxx ; x.xo.oxoxox..oxx|xo.xxx.o.oxoxoxo ; .oxoxox..oxoxox.|.oxxx.xo.oxxx.xo
rhythms rush x.oxx.oxx.oxx.ox ; xoxoX.o.xoxoX.o.|X.o.xoxoX.o.xoxo ; x.xx..xox.xx..xo|x.xxx.xox.xxx.xo ; xo.xoxx.xx.ox.xo|x.oxoxx.xo.xoxx. ; xoxoxoxoxoxoxoxo ; x..xx.xox..xx.xo|x.xxx..ox.xox.xo
rhythms bright X.o.X.o.X.o.X.o. ; X.x.x.xoX.x.x.xo ; X.xox.x.X.xox.x.|X.x.X.xoX.x.X.xo ; X.xx..x.X.xx..x.|X.x.x.x.X.xx..xo ; x..x..x.x..x..x.|x.x.x..ox..xx.x.

# Each style keeps its original form for saved songs. Alternate forms change
# the first arrival, the middle (solo, break or bridge) and how the theme returns.
# i intro / a verse / p pre-chorus / b chorus or head / s solo / c bridge
# k breakdown / u build / d drop / o outro / e ending. Numbers are bars.
# ------------------------------------------------------------------ electronic

@house|House|electronic
bpm 124 119 128
feel s16=.22 hum=.12
char en=.68 da=.95 ac=.12 ha=.5 me=.45 de=.55 va=.58 im=.3
mix rev=.35 dec=1.6 dly=.35 side=.6 kick=1 bass=1 bright=.6 wide=.6 glue=.5
sig k=1 s=.6 h=.9 b=.8 c=1 l=.5 m=.6
kit 909:3 deep:2
hats floor
peak club
d0 k:X...X...X...X... h:..x...x...x...x.
d1 k:X...X...X...X... c:....x.......x... o:..x...x...x...x. h:x.o.x.o.x.o.x.o.
d2 k:X...X...X...X... c:....x.......x... s:...............o o:..X...X...X...X. h:xoxoxoxoxoxoxoxo
d2 k:X...X...X...X... c:....x.......x..o o:..X...X...X...X. h:x.xxx.xxx.xxx.xx
p1 sk:xoXoxoXoxoXoxoXo
p2 sk:xoXoxoXoxoXoxoXo qh:...x......x..... ql:......x.......x.
b bass_saw:2 bass_pluck:2 bass_finger:1 | ..R...R...R...R. ; R..R..R...5.R.a. ; ..R..R.O..R...R. ; R-.r..R-.r..5-7.
c organ_stab:3 piano_bright:3 synth_stab:2 rhodes:1 | X..x..x...x..x.. ; ..x..x....x..x.. ; X-..x..x-...x... ; x..x..x..x..x...
pad strings_synth:2 pad_warm:2 strings:1 | X---------------
arp pluck_soft:2 arp_square:1 | ..1..2..3..2..1. ; 1..3..2..4..3.2.
l voice_ooh:2 lead_soft:2 piano_bright:1 trumpet_mute:1 | kind=hook dens=.45 leap=.3 orn=.2 | dance sync
stab brass_stab:1 strings_spic:1 | X..x............ ; ......x..x......
fx crash=.6 rise=.8 fill=edm
h dorian i9 i9 IV9 IV9 ; minor i7 bVImaj7 bVII v7 ; minor bVImaj7 bVII i7 i7 ; dorian i9 IV9,v7 i9 bIIImaj7,IV9 ; major Imaj7 vi7 ii9 V9sus4 ; major IVmaj7 iii7 ii9 Imaj7
form i8 a16 b16 k8 u4 d16 a16 k8 u8 d16 d8 o8
altform i8 a8 k8 u4 d16 a16 b16 k8 u8 d16 d8 o8
altform i8 a16 b8 u8 d16 k16 a8 b8 u4 d16 d16 o8
altform i8 a8 b16 k8 a8 u8 d16 k8 u4 d16 b8 o8

@deephouse|Deep house|electronic
bpm 120 115 123
feel s16=.3 hum=.18
char en=.5 da=.85 ac=.18 ha=.72 me=.35 de=.48 va=.45 im=.35
mix rev=.5 dec=2.4 dly=.5 side=.45 kick=.9 bass=1.05 bright=.42 wide=.7 glue=.45
sig k=.9 h=.8 b=.9 c=1 m=1 l=.4
kit deep:3 909:1
hats floor
peak club
d0 k:X...X...X...X... h:..o...o...o...o.
d1 k:X...X...X...X... i:....x.......x..o h:..x...x...x...xo
d2 k:X...X...X...X... c:....x.......x... i:.......o..o..... o:..x...x...x...x. h:xooxxooxxooxxoox
p1 sk:oxoxoxoxoxoxoxox
p2 sk:oxoxoxoxoxoxoxox ql:...x..x.......x. qh:..........x.....
b bass_sub:2 bass_moog:3 bass_finger:1 | R-....R...R-..7. ; R--..r.R-...5-a. ; ..R-..R...O-7-5. ; R-..R-....R-R...
c rhodes_dark:3 rhodes:3 synth_stab:1 | X---..x-----..x- ; ...x-----...x--- ; X-----..x--x---- ; ..x-..x-......x-
pad pad_warm:3 pad_glass:1 | X---------------
arp pluck_soft:2 fm_bell:1 vibes:1 | ....3..2....4..3 ; ..2....3..5.....
l voice_ooh:2 sax_tenor:1 trumpet_mute:2 lead_soft:1 flute:1 | kind=hook dens=.32 leap=.3 orn=.3 | sync long
tex vinyl=.25 air=.2
fx crash=.35 rise=.4 fill=soft
h dorian i9 i9 iv9 iv9 ; minor i9 bVImaj7 iv9 v7 ; dorian i11 i11 bIIImaj9 IV9 ; minor bVImaj9 v7 i9 i9 ; dorian ii9 V13,V7alt Imaj9 vi9
form i8 a16 b16 a8 k8 b16 s16 k8 b16 o8
altform i8 a8 b16 k8 a16 b16 s8 b8 k8 b16 o8
altform i8 a16 k8 b16 a8 s16 k8 a8 b16 o8
altform i8 a8 s8 a16 b16 k16 b8 s8 b16 o8

@techno|Techno|electronic
bpm 132 126 140
feel s16=.05 hum=.05
char en=.8 da=.95 ac=0 ha=.12 me=.15 de=.5 va=.2 im=.25
mix rev=.35 dec=2.2 dly=.5 side=.55 kick=1.2 bass=.95 bright=.5 wide=.5 glue=.65 drive=.35
sig k=1 h=.8 b=.9 a=.9 m=.9 c=.6
kit techno:4 909:1
hats floor
peak club
d0 k:X...X...X...X... h:..o...o...o...o.
d1 k:X...X...X...X... h:..x...x...x...x. c:............x...
d2 k:X...X...X...X... o:..x...x...x...x. h:oooxoooxoooxooox c:....x.......x...
d2 k:X...X...X...X..o o:..X...X...X...X. h:xxxxxxxxxxxxxxxx c:....x.......x... r:x.x.x.x.x.x.x.x.
p1 wl:...x.....x..x...
p2 wl:...x.....x..x... t3:......x..x....x. cw:..........x.....
b bass_saw:2 bass_acid:2 bass_reese:1 | .rrr.rrr.rrr.rrr ; ..R...R...R...R. ; .R.r.R.r.R.r.RrO ; R..R..R..R..R.O.
acid .55
c synth_stab:3 organ_stab:1 | ...x..x......x.. ; X..x..x......... ; ......x..x......
pad pad_dark:3 | X---------------
arp arp_saw:2 arp_square:1 fm_bell:1 | 1.11.1.21.11.1.3 ; 1..1.2..1..1.3.. ; 1121112311211142
l lead_square:1 fm_bell:1 | kind=riff dens=.4 leap=.3 orn=0 | dance
tex air=.3
fx crash=.6 rise=.9 fill=edm
h minor i i i i ; phrygian i i i bII ; minor i i bVI bVI ; dorian i7 i7 i7 i7 ; phrygian i i bIII bII
form i16 a16 b16 k8 u8 d16 d16 k8 u4 d16 o16
altform i16 a16 k8 u8 d16 b16 k8 u4 d16 d16 o16
altform i8 a16 b8 u4 d16 k16 a8 u8 d16 d16 b8 o16
altform i16 a8 u8 d16 a16 b16 k16 u8 d16 d8 o16

@trance|Trance|electronic
bpm 138 132 142
feel hum=.04
char en=.84 da=.9 ac=0 ha=.3 me=.6 de=.7 va=.5 im=.2
mix rev=.6 dec=3.2 dly=.5 side=.75 kick=1.05 bass=.95 bright=.75 wide=.85 glue=.6
sig k=1 b=1 a=1 l=1 m=.9 h=.6
kit trance:3 909:1
hats floor
peak club
d0 k:X...X...X...X... h:..x...x...x...x.
d1 k:X...X...X...X... c:....x.......x... o:..x...x...x...x.
d2 k:X...X...X...X... c:....X.......X... o:..X...X...X...X. h:x.xxx.xxx.xxx.xx
d3 k:X...X...X...X... c:....X.......X... o:..X...X...X...X. h:xxxxxxxxxxxxxxxx r:x...x...x...x...
p1 sk:xoXoxoXoxoXoxoXo
b bass_saw:4 bass_sub:1 | .rrr.rrr.rrr.rrr ; ..R...R...R...R. ; .rrR.rrR.rrR.rrR
c supersaw:3 synth_stab:1 | X-..x-..x-..x-x- ; X..x..x..x..x.x. ; X--x--x--x--x-x-
pad pad_saw:3 choir:1 strings_synth:1 | X---------------
arp saw_pluck:4 arp_saw:2 | 1.23.1.23.1.23.4 ; 1231231231231234 ; 13243213132432.1 ; 1..2..3..4..3.2.
l lead_super:4 lead_saw:2 saw_pluck:1 | kind=hook dens=.55 leap=.45 orn=.05 | dance pop
fx crash=1 rise=1 fill=edm
h minor i bVI bIII bVII ; minor bVI bVII i i ; minor i bVII bVI bVII ; minor bVI bIII bVII i ; major vi IV I V
form i8 a16 k16 u8 d16 d16 a8 k16 u8 d16 d8 o8
altform i8 a8 k8 u8 d16 a16 k16 u8 d16 d16 o8
altform i8 a16 k8 u4 d16 d8 a16 k8 a8 u8 d16 d16 o8
altform i8 a16 k8 a8 k16 u8 d16 d16 k8 u4 d16 o8

@dnb|Drum & bass|electronic
bpm 174 168 178
feel s16=.08 hum=.12
char en=.85 da=.8 ac=.1 ha=.45 me=.4 de=.6 va=.4 im=.3
mix rev=.45 dec=2.2 dly=.4 side=.35 kick=1 bass=1.15 bright=.65 wide=.7 glue=.6 drive=.25
sig k=1 s=1 h=.9 b=1 m=.6 l=.4
kit dnb:3 kit_rock:1
kicks breaks
hats cut
peak rush
d0 h:x.o.x.o.x.o.x.oo k:X...............
d1 k:X.........x..... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X.........X..... s:....X..o.o..X... h:x.xox.xox.xox.xo
d2 k:X..x......X..... s:....X..o.o..X..o h:x.xxx.xxx.xxx.xx|k:x
d3 k:X.x.......xx.... s:....X..o.o..X.oo r:x.x.x.x.x.x.x.x. h:oooooooooooooooo
p2 sk:xoxoxoxoxoxoxoxo tb:....x.......x...
b bass_reese:3 bass_sub:2 bass_wobble:1 | R---------..R--- ; R-----..R-----O- ; R-.R-...5---7-a- ; R-------....r.R-
c rhodes:2 piano_bright:1 synth_stab:1 | X-------..x----- ; ...x------x----- ; X--x--..........
pad pad_warm:2 pad_saw:1 strings:1 | X---------------
arp pluck_soft:2 arp_square:1 piano_bright:1 | 1.3.2.4.3.5.4.2. ; 1..3..5..4..2.3.
l voice_ooh:3 lead_soft:2 sax_alto:1 | kind=hook dens=.35 leap=.35 orn=.2 | long sync pop
tex air=.2
fx crash=.9 rise=.9 fill=break
h minor i7 bVImaj7 bIIImaj7 bVII ; minor bVImaj9 v7 i9 i9 ; dorian i9 IV9 i9 IV9 ; minor i9 iv9 bVImaj7 v7 ; major IVmaj9 iii7 vi9 vi9
form i8 a16 k8 u8 d16 d16 a8 k16 u8 d16 d16 o8
altform i8 a8 u8 d16 d16 a16 k8 u8 d16 d16 a8 o8
altform i8 a16 k8 u4 d16 k8 a16 u8 d16 d16 k8 u4 d16 o8
altform i8 a16 k16 u8 d16 a8 d16 k8 u8 d16 d16 o8

@dubstep|Dubstep|electronic
bpm 142 138 146
feel hum=.05
char en=.85 da=.6 ac=0 ha=.2 me=.3 de=.55 va=.2 im=.3
mix rev=.5 dec=2.6 dly=.4 side=.5 kick=1.15 bass=1.2 bright=.6 wide=.6 glue=.7 drive=.45
sig k=.9 s=1 b=1 m=.6 a=.4
kit dub:4
kicks half
hats cut
peak rush
d0 h:x...o...x...o... k:X...............
d1 k:X.........x..... s:........X....... h:x..xo.x.x..xo.x.
d2 k:X..x......x..... s:........X....... h:x.xxx.x.x.xxx.xx
d2 k:X.....x...x..x.. s:........X.....o. h:xoxxxoxoxoxxxoxx
p2 tb:........x....... wl:......x.....x...
b bass_wobble:4 bass_reese:1 | R-R-R-..R--R--R- ; R---..RrRr--R-O- ; R--R--R-....R-R- ; R-..rrR-..R-..O-
wob .8
c synth_stab:2 supersaw:1 | X--.......x-.... ; X...............
pad pad_dark:2 choir:2 pad_saw:1 | X---------------
arp arp_square:1 fm_bell:2 saw_pluck:1 | 1...3...2...4... ; 1..2..3..2..5...
l lead_square:1 voice_ooh:2 fm_bell:1 | kind=hook dens=.3 leap=.3 orn=.1 | long pop
tex air=.3
fx crash=1 rise=1 fill=edm
h minor i i bVI bVII ; harmonic i i bVI V ; phrygian i i bII i ; minor i bVI iv v
form i8 k8 a8 u8 d16 d16 k16 u8 d16 d16 o8
altform i8 a8 u4 d16 a16 k8 u8 d16 d16 k8 u4 d16 o8
altform i8 a16 k8 u8 d16 d16 a8 k8 u4 d16 d8 o8
altform i8 k8 a16 k8 u8 d16 k8 d16 a8 u8 d16 o8

@futurebass|Future bass|electronic
bpm 150 140 160
feel hum=.08
char en=.75 da=.7 ac=.08 ha=.6 me=.6 de=.65 va=.75 im=.3
mix rev=.55 dec=2.4 dly=.35 side=.85 kick=1.05 bass=1.05 bright=.75 wide=.95 glue=.6
sig c=1 l=.8 m=.8 s=.7 b=.6 a=.6
kit trap:3 dub:1
kicks half
hats wave
peak rush
d0 h:x.x.x.x.x.x.x.x.
d1 k:X.....x......... s:........X....... h:x.x.x.x.x.x.x.x.
d2 k:X.....x..x...... c:........X....... h:x.xxx.x.x.xxxxx.
d2 k:X..x..x...x..x.. c:........X......o h:xxx.x.xxx.x.xxxx o:......x.........
b bass_808:2 bass_sub:2 | R-----R-..R----- ; R--R--R-..R-R-R- ; R-------R-------
c supersaw:5 brass_synth:1 | X-.x-.x-.x-.x-x- ; X--x--x-..x-x-x- ; X-x-..x-x-..x-x- ; X-------X-------
pad pad_glass:2 pad_warm:2 | X---------------
arp fm_bell:2 saw_pluck:2 kalimba:1 | 1.3.5.4.3.5.2.4. ; ..5.3..4..5.3.6.
l voice_ooh:2 lead_soft:2 fm_bell:1 lead_super:1 | kind=hook dens=.5 leap=.45 orn=.3 | pop sync
fx crash=1 rise=1 fill=trap
h major IVmaj7 V iii7 vi7 ; major IVmaj9 V6 vi7 Iadd9 ; major IVmaj7 iii7 vi9 V ; major ii9 V9sus4 Imaj9 vi7
form i8 a16 p8 u8 d16 a8 k8 u8 d16 d8 o4
altform i4 a8 p8 u4 d16 k8 a16 u8 d16 d8 o4
altform i8 a16 k8 p8 u8 d16 a8 u4 d16 k8 d8 o4
altform i8 a8 u8 d16 k8 a16 p8 u8 d16 d16 o4

@synthwave|Synthwave|electronic
bpm 104 84 118
feel hum=.06
char en=.62 da=.6 ac=0 ha=.35 me=.6 de=.6 va=.42 im=.3
mix rev=.55 dec=2.6 dly=.45 side=.4 kick=1 bass=1 bright=.55 wide=.8 glue=.5 drive=.2
sig b=1 s=1 l=1 a=.8 m=.8 k=.5
kit wave:4
kicks motor
hats wave
peak club
d0 k:X.......X....... h:x.x.x.x.x.x.x.x.
d1 k:X.......X....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X...X...X...X... s:....X.......X... h:x.xxx.xxx.xxx.xx
d2 k:X.......X.x..... s:....X.......X... h:x.x.x.x.x.x.x.x. t2:..............x. t3:...............x
b bass_saw:3 bass_moog:2 | r.r.r.r.r.r.r.r. ; r.rrr.rrr.rrr.rr ; r.rOr.rOr.rOr.rO ; r.r.r.r.r.r.5.7.
c brass_synth:2 strings_synth:2 fm_piano:1 | X-----------x--- ; X-------x------- ; X..x..x---------
pad pad_warm:3 strings_synth:2 | X---------------
arp arp_saw:3 arp_square:2 | 1.2.3.4.3.2.3.2. ; 1234123412341234 ; 1323132313231424
l lead_saw:3 lead_square:2 lead_fm:1 sax_alto:1 | kind=hook dens=.45 leap=.45 orn=.35 | pop rock long
fx crash=.8 rise=.5 fill=tom
h minor i bVI bIII bVII ; minor i bVII bVI bVII ; minor bVI bVII i i ; minor i iv bVI v ; major I V vi IV ; dorian i bIII IV bVI
form i8 a16 p8 b16 a16 p8 b16 s8 b16 o8
altform i8 a8 p8 b16 a16 b16 c8 s8 p8 b16 o8
altform i8 a16 b16 a8 p8 b16 s16 a8 b16 o8
altform i8 b8 a16 p8 b16 s8 a8 p8 b16 b8 o8

@ambient|Ambient|electronic
metre 4:5 3:1
bpm 72 56 88
feel hum=.4
char en=.15 da=.03 ac=.3 ha=.6 me=.2 de=.3 va=.5 im=.5
mix rev=1 dec=7 dly=.6 side=0 kick=.4 bass=.7 bright=.4 wide=1 glue=.2
sig p=1 t=1 m=.9 a=.7 f=1 l=.5
kit deep:1
b bass_sub:2 contrabass:1 | R--------------- ; R-------------..
pad pad_warm:3 pad_glass:3 choir:2 pad_dark:2 strings:2 | X---------------
c rhodes_dark:1 piano_soft:3 harp:1 | X--------------- ; ....x-----------
arp pluck_soft:1 kalimba:2 fm_bell:2 harp:2 vibes:1 | 1.....3.....5... ; ..3.....2.....4. ; 1...3...5...6... ; ......4.......3.
l piano_soft:3 flute:1 cello:1 voice_ooh:1 lead_soft:1 | kind=drift dens=.18 leap=.5 orn=.1 | long
tex air=.7
fx crash=0 rise=.15 fill=none
h lydian Imaj7 II Imaj7 II ; major Imaj9 IVmaj9 Imaj9 IVmaj9 ; dorian i9 i9 IVadd9 IVadd9 ; minor i9 bVImaj9 bIIImaj7 bVIIadd9 ; major Iadd9 vi7 IVmaj9 V9sus4 ; lydian Imaj9 vii7 II Imaj9
form i8 a16 b16 c16 b16 a8 o8
altform i8 a8 b16 a8 c16 b16 a8 o8
altform i8 a16 c8 b16 a16 b8 c8 o8
altform i8 a8 c16 a8 b16 c8 b8 a8 o8

@downtempo|Trip hop / downtempo|electronic
bpm 88 76 98
feel s16=.3 hum=.25 lay=10
char en=.42 da=.4 ac=.4 ha=.55 me=.4 de=.5 va=.3 im=.4
mix rev=.55 dec=2.6 dly=.5 side=.25 kick=.95 bass=1.1 bright=.4 wide=.7 glue=.5 drive=.3
sig k=.9 s=.9 b=.9 t=.8 c=.8 m=.6
kit lofi:2 kit_rock:2 kit_jazz:1
kicks loose
hats dusty
d0 k:X.........x..... h:x.x.x.x.x.x.x.x.
d1 k:X......x..x..... s:....X.......X..o h:x.x.x.xox.x.x.x.
d2 k:X.x....x..x..... s:....X..o.o..X..o h:x.xox.xxx.xox.xo
p1 tb:....o.......o...
p2 sk:x.oxx.oxx.oxx.ox qh:......x.........
b bass_upright:2 bass_moog:2 bass_flat:2 bass_sub:1 | R--...R-..5-..a. ; R-....r.R-..7-5. ; R---..R.....O-7.
c rhodes_dark:3 gtr_clean:1 piano_soft:1 organ_soft:1 | X-------..x----- ; X---....x---..x- ; ....x-------x---
pad strings:3 pad_warm:2 pad_dark:1 choir:1 | X---------------
arp vibes:2 harp:1 gtr_clean:1 fm_bell:1 | 1..3..2...4..... ; ....5...3...4...
l trumpet_mute:2 voice_ooh:2 cello:1 flute:1 rhodes:1 | kind=hook dens=.3 leap=.35 orn=.35 | sync long
tex vinyl=.6 air=.2
fx crash=.4 rise=.2 fill=soft
h minor i7 i7 bVImaj7 v7 ; minor i9 iv9 i9 bII7 ; harmonic i i bVI V7 ; dorian i9 IV9 i9 IV9 ; minor i7 bIIImaj7 iv7 bVImaj7
form i8 a16 b16 a8 c8 b16 s16 b16 o8
altform i8 a8 b16 a16 c8 s8 b16 a8 o8
altform i8 a16 c8 b16 s8 a16 b16 o8
altform i8 a8 c8 a8 b16 s16 b8 c8 a8 o8

@lofi|Lo-fi beaty|electronic
bpm 78 68 88
feel s16=.55 hum=.35 lay=14
char en=.3 da=.35 ac=.55 ha=.8 me=.3 de=.42 va=.55 im=.4
mix rev=.35 dec=1.6 dly=.2 side=.35 kick=.85 bass=.95 bright=.2 wide=.55 glue=.5 drive=.35
sig t=1 c=1 k=.8 s=.8 m=1 h=.6 l=.5
kit lofi:4
kicks loose
hats dusty
d0 h:x.x.x.x.x.x.x.x. k:X...............
d1 k:X......x.x...... s:....x.......x... h:x.x.x.x.x.x.x.xo
d2 k:X..x...x.xx..... s:....x..o....x..o h:x.xox.x.x.xox.xo
b bass_upright:2 bass_flat:3 bass_sub:1 | R--...r.5-..R-.. ; R-----..R-..7-a. ; R--..R-..R-.....
c rhodes:2 rhodes_dark:3 piano_soft:2 gtr_jazz:2 | X-------..x----- ; X------x-------- ; X---..x---..x--- ; ..x-----..x-----
c2 gtr_jazz:2 gtr_nylon:1 | ......x-....x--- ; ..x-......x-....
pad pad_warm:1 | X---------------
arp vibes:2 kalimba:1 gtr_nylon:1 harp:1 | ....3..5....4... ; ..4...5...3.....
l piano_soft:2 gtr_jazz:1 vibes:1 flute:1 trumpet_mute:1 sax_tenor:1 | kind=hook dens=.3 leap=.35 orn=.35 | sync pop
tex vinyl=1
fx crash=.1 rise=0 fill=soft
h major ii9 V13 Imaj9 vi9 ; major IVmaj9 iii7 vi9 ii9 ; major Imaj9 vi9 ii9 V13 ; major IVmaj7 iv6 iii7 VI7b9 ; minor i9 iv9 bVImaj7 v7 ; major IVmaj9 V13 iii7 vi9
form i4 a16 b16 a8 c8 b16 a8 o4
altform i4 a8 b16 a16 c8 a8 b8 a8 o4
altform i4 a16 c8 b8 a16 b16 o4
altform i4 b8 a16 b8 c8 a8 b16 a8 o4

@electro|Electro|electronic
bpm 126 118 132
feel hum=.05
char en=.72 da=.85 ac=0 ha=.25 me=.4 de=.55 va=.45 im=.25
mix rev=.3 dec=1.5 dly=.4 side=.35 kick=1.1 bass=1.1 bright=.7 wide=.5 glue=.6 drive=.35
sig k=1 s=.8 b=1 a=.8 l=.6 h=.6
kit electro:4 808:1
kicks motor
hats cut
peak rush
d0 k:X.....x......... h:x.x.x.x.x.x.x.x.
d1 k:X.....x...x..... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x...x..x.. s:....X.......X... h:xxxxxxxxxxxxxxxx o:..............x.
p1 cw:..x..x....x..x..
p2 cw:..x..x....x..x.. qh:x.....x....x.... ql:...x.....x....x.
b bass_saw:2 bass_moog:2 bass_acid:1 | R.r.O.r.R.r.7.O. ; r.rr.rr.r.rr.rO. ; R-.R-.R-..O.7.5.
c synth_stab:3 brass_synth:1 | X.....x..x...... ; ..x..x....x..x.. ; X..X..X.........
pad pad_saw:1 strings_synth:2 | X---------------
arp arp_square:3 arp_saw:2 fm_bell:1 | 1212131212121413 ; 1..1..2..1..3.2. ; 1.3.1.4.1.3.1.2.
l lead_square:2 lead_saw:2 talkbox:2 | kind=riff dens=.5 leap=.35 orn=.1 | dance sixteenth
fx crash=.8 rise=.7 fill=edm
h minor i i bVI bVII ; phrygian i bII i bII ; dorian i7 i7 IV7 IV7 ; minor i bIII bVII i
form i8 a16 b16 k8 u4 d16 a8 b16 k8 u4 d16 o8
altform i8 a8 b8 u8 d16 a16 k8 b16 u4 d16 d8 o8
altform i8 a16 k8 u4 d16 b16 a8 b8 k8 u8 d16 o8
altform i8 a8 u8 d16 b16 a16 k8 u4 d16 b8 d8 o8

@garage|UK garage|electronic
bpm 132 128 136
feel s16=.62 hum=.15
char en=.65 da=.9 ac=.1 ha=.65 me=.4 de=.55 va=.55 im=.35
mix rev=.4 dec=1.6 dly=.4 side=.35 kick=.95 bass=1.15 bright=.6 wide=.6 glue=.5
sig k=1 s=.8 h=1 b=.9 c=.8 l=.5
kit garage:4
kicks breaks
hats cut
d0 k:X.........x..... h:..x...x...x...x.
d1 k:X.........x..... c:....x.......x... h:..xo..x.o.x...xo
d2 k:X..x......x..x.. c:....x.......x... i:.......o.o.....o h:.xx..xx.xxx..xxo o:......x.......x.
p1 sk:xoxoxoxoxoxoxoxo
p2 sk:xoxoxoxoxoxoxoxo wh:...x......x.....
b bass_sub:2 bass_fm:2 bass_reese:1 | R-...R-...O-..R. ; ..R-..R-R.....7- ; R-.R-.....5-R-a.
c organ_stab:3 rhodes:2 synth_stab:1 | ..x..x....x..x.. ; X..x......x..x.. ; ...x..x.....x..x
pad pad_warm:2 strings_synth:1 | X---------------
arp pluck_soft:1 fm_bell:1 | ..3..5....2..4..
l voice_ooh:3 talkbox:1 lead_soft:1 | kind=hook dens=.45 leap=.35 orn=.35 | sync dance
fx crash=.6 rise=.6 fill=edm
h minor i9 i9 bVImaj7 v7 ; dorian i9 IV9 i9 IV9 ; major IVmaj7 iii7 vi9 vi9 ; minor iv9 v7 i9 i9
form i8 a16 b16 k8 u4 d16 a8 b16 k8 d16 o8
altform i8 a8 b16 k8 u4 d16 a16 b16 k8 u8 d16 o8
altform i8 a16 k8 u8 d16 b8 a8 k8 b16 u4 d16 o8
altform i8 a8 k8 u4 d16 a16 b16 k8 u8 d16 b8 o8

@chiptune|Chiptune (8bit)|electronic
bpm 150 130 170
feel hum=0
char en=.75 da=.6 ac=0 ha=.25 me=.7 de=.6 va=.8 im=.25
mix rev=.12 dec=.8 dly=.2 side=0 kick=.9 bass=.95 bright=.7 wide=.35 glue=.4
sig l=1 a=1 b=.9 k=.7 s=.7 h=.6
kit chip:5
kicks motor
hats wave
peak rush
d0 h:x.x.x.x.x.x.x.x.
d1 k:X.......X....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x.X..x.... s:....X.......X.xx h:x.xxx.xxx.xxx.xx
b bass_chip:5 | r.r.O.r.r.r.O.r. ; R.R.5.5.R.R.O.O. ; R..R..R.5..5..O.
c chip_arp:4 | 1234123412341234 ; 1231231231231231
arp chip_arp:4 | 1234321234532123 ; 1.3.5.3.1.3.5.6.
l lead_chip:5 | kind=hook dens=.75 leap=.5 orn=.2 | pop dance sixteenth
fx crash=.5 rise=0 fill=tom
h major I V vi IV ; major I IV V I ; minor i bVI bVII i ; major I bVII IV I ; minor i bVII bVI V ; major vi IV V I
form i4 a16 b16 a8 c8 b16 k8 b16 o4
altform i4 a8 b16 a16 c8 b8 s8 b16 o4
altform i4 a16 c8 b16 a8 k8 b16 c8 b8 o4
altform i4 b8 a16 b8 c16 a8 s8 b16 o4

# ------------------------------------------------------------------ groove

@disco|Disco|groove
bpm 117 110 126
feel s16=.12 hum=.22
char en=.75 da=.95 ac=.75 ha=.55 me=.55 de=.75 va=.75 im=.35
mix rev=.35 dec=1.6 dly=.15 side=.2 kick=1 bass=1.05 bright=.68 wide=.65 glue=.55
sig b=1 h=1 c=1 p=.8 k=.7 a=.5 t=0 l=.5
kit kit_rock:3 909:1
hats floor
peak club
d0 k:X...X...X...X... h:x.x.x.x.x.x.x.x.
d1 k:X...X...X...X... s:....X.......X... h:x.x.x.x.x.x.x.x. o:..x...x...x...x.
d2 k:X...X...X...X... s:....X.......X..o c:....x.......x... h:xx.xxx.xxx.xxx.x o:..X...X...X...X.
p1 tb:x.xxx.xxx.xxx.xx
p2 tb:x.xxx.xxx.xxx.xx qh:..x..x....x..x.. ql:x......x.x.....x cw:x...x...x...x...
b bass_finger:4 bass_moog:1 bass_pick:1 | R.O.R.O.R.O.R.O. ; r.O.r.O.5.O.7.O. ; R-.R.O.g.R.O7.5. ; R.rO.rR.5.rO.r7.
c gtr_funk:4 clav:1 piano_bright:2 rhodes:1 | x.xm.xmxx.xm.xmx ; ..x...x...x...x. ; mmxmmxmmmmxmmxmm ; .mxm.mxm.mxm.mxm
c2 piano_bright:3 rhodes:2 | X..x..x...x..x.. ; X...x..x..x.x...
pad strings:4 strings_synth:2 | X---------------
arp strings_spic:1 clav:1 | 1.2.3.4.5.4.3.2.
l strings:2 brass:1 voice_ooh:1 sax_alto:1 flute:1 | kind=hook dens=.55 leap=.4 orn=.3 | dance pop sixteenth
stab brass_stab:4 | ..x..x.......... ; X..x..x......... ; ............x.xx ; x.....x...x.....
fx crash=.9 rise=.3 fill=tom
h minor i7 iv7 bVII9 bIIImaj7 ; dorian i7 IV9 i7 IV9 ; minor bVImaj7 bVII i7 i7 ; major Imaj7 vi7 ii7 V9sus4 ; major IVmaj7 V iii7 vi7 ; minor i7 bVII bVImaj7 V7
form i8 a16 p8 b16 a16 p8 b16 k8 b16 o8
altform i8 a8 p8 b16 a16 b16 k8 s8 b16 b8 o8
altform i8 a16 b16 a8 p8 b16 s16 k8 b16 o8
altform i8 b8 a16 p8 b16 k8 a8 p8 b16 b8 o8

@funk|Funk|groove
bpm 104 94 114
feel s16=.25 hum=.25 lay=4
char en=.74 da=.88 ac=.8 ha=.5 me=.45 de=.65 va=.65 im=.55
mix rev=.18 dec=.9 dly=.1 side=.1 kick=1.02 bass=1.12 bright=.62 wide=.5 glue=.6 drive=.2
sig b=1 c=1 k=.9 s=.9 h=.6 q=.9 l=.5
kit kit_rock:4
kicks slap
hats sync
d0 k:X.....x......... h:x.x.x.x.x.x.x.x. s:....x.......x...
d1 k:X.x....x..x..... s:....X..o.o..X..o h:x.x.x.x.x.x.x.x.
d2 k:X.x....o.xx..... s:....X..o.o.oX..o h:xoxoxoxoxoxoxoxo o:......x.........
d2 k:X..x..x..x...x.. s:....X..o.o..X..o h:x.xxx.x.x.xxx.x. o:..............x.
p1 tb:....x.......x...
p2 cw:x...x...x...x... qh:..x..x....x..x.. ql:.......x.x.....x
b bass_finger:5 bass_moog:1 | R..R.g.O.7.5.gR. ; R-.gR.7O.gR.5.7. ; R.gg.R.O..gR.a.. ; R..O.g7.R-.g5.7O
c gtr_funk:5 clav:3 | m.xm.xm.m.xm.xmx ; x.mx.mxm.x.mxmxm ; ..x.mmxm..x.mmxm ; X..xm..x..xm.x..
c2 organ:2 clav:2 wurli:2 | ..x..x....x..x.. ; X-----..x..x.... ; ...x..x...x..x..
pad organ_soft:1 | X---------------
l sax_alto:2 sax_tenor:2 trumpet:1 organ:1 talkbox:1 gtr_clean:1 | kind=riff dens=.5 leap=.35 orn=.5 | sixteenth sync
stab brass_stab:5 | X..x............ ; ......x..x.x.... ; ..x..x.x........ ; ............xx.x
fx crash=.7 rise=.1 fill=drum
h dorian i7 i7 i7 IV9 ; mixolydian I9 I9 I9 IV9 ; dorian i9 i9 IV13 IV13 ; mixolydian I9 I9 bVII9 IV9 ; blues I7#9 I7#9 IV9 IV9
hc minor bVImaj7 bVII9 bVImaj7 V7#9 ; dorian iv9 bVII13 bIIImaj7 V7alt
form i8 a16 b8 a16 b8 c8 s16 b16 o4
altform i8 a8 b8 a16 b16 s16 c8 b8 s8 b8 o4
altform i8 a16 c8 b8 a8 s16 b8 c8 b16 o4
altform i8 b8 a16 s8 b8 a16 c8 s8 b16 o4

@soul|Soul / Motown|groove
metre 4:7 6:1
bpm 108 84 124
feel s8=.18 hum=.3 lay=6
char en=.6 da=.7 ac=.95 ha=.5 me=.6 de=.65 va=.7 im=.45
mix rev=.35 dec=1.4 dly=.08 side=0 kick=.95 bass=1.08 bright=.5 wide=.55 glue=.6 drive=.25
sig b=1 s=.8 q=.8 c=.9 l=.8 m=.7 p=.6
kit kit_rock:3 kit_jazz:1
kicks pocket
hats eighth
d0 k:X.......x....... h:x.x.x.x.x.x.x.x. i:....x.......x...
d1 k:X.....x.x....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x.x..x..x. s:X...X...X...X... h:x.x.x.x.x.x.x.x.
d2 k:X.....x.x.x..... s:....X..o....X..o r:x.x.x.x.x.x.x.x.
p1 tb:....x.......x...
p2 tb:x.x.X.x.x.x.X.x. qh:..x.....x..x....
b bass_flat:4 bass_finger:2 | R--.R-5-R--.5-7- ; R-.R-.3-5-.5-.a- ; R--5--R-3-5-6-a- ; R-.r5-.rO-.75-a-
c piano:3 wurli:3 gtr_clean:2 organ_soft:1 | X...x...X...x... ; X-..x-..X-..x-.. ; ..x...x...x...x. ; X---..x-x---....
c2 gtr_funk:3 organ:2 | ....x.......x... ; ..x...x...x...x.
pad strings:3 organ_soft:2 | X---------------
l voice_ooh:3 sax_tenor:3 trumpet:1 organ:1 | kind=hook dens=.45 leap=.35 orn=.6 | pop sync rock
stab brass_stab:4 | X.....x......... ; ............x.x. ; ..x...x.........
fx crash=.6 rise=0 fill=drum
h major I vi7 IV V7 ; major Imaj7 iii7 IVmaj7 V9sus4 ; major I I7 IV iv6 ; major IVmaj7 iii7 ii7 V9sus4 ; minor i7 bIIImaj7 IV9 bVImaj7,V7 ; major I iii7,vi7 ii7 V7
form i4 a16 p8 b16 a16 p8 b16 s8 b16 o4
altform i4 a8 p8 b16 a16 b16 s8 p8 b16 o4
altform i4 a16 b16 a8 p8 b16 c8 s8 b16 o4
altform i4 b8 a16 p8 b16 c8 a8 p8 b16 b8 o4

@neosoul|Neo-soul / R&B|groove
bpm 82 70 96
feel s16=.5 hum=.45 lay=22
char en=.42 da=.6 ac=.6 ha=.95 me=.5 de=.5 va=.55 im=.55
mix rev=.4 dec=1.8 dly=.25 side=.15 kick=1 bass=1.12 bright=.4 wide=.65 glue=.5 drive=.2
sig m=1 c=1 k=.9 s=.9 b=.9 l=.7
kit kit_jazz:1 kit_rock:2 lofi:1 trap:1
kicks loose
hats sync
d0 k:X......x........ h:x.x.x.x.x.x.x.x.
d1 k:X......x..x..... i:....x.......x... h:x.xox.x.x.xox.xo
d2 k:X..x...x..x..x.. s:....x..o.o..x..o h:x.xoxox.xoxox.xo o:......o.........
p2 sk:o.x.o.x.o.x.o.x. tr:x......o........
b bass_finger:3 bass_moog:2 bass_sub:1 bass_flat:1 | R--...rR..5-7-a. ; R-.g..R-..g7-.5- ; R---....R-O-7-g.
c rhodes:5 wurli:1 gtr_clean:1 | X------x-------- ; X--x-----..x---- ; ..x-----..x--x-- ; X-----..o-x-----
c2 gtr_clean:3 gtr_jazz:1 | ......x-...x-... ; ..x..x-.......x-
pad pad_warm:2 strings:1 choir:1 | X---------------
arp vibes:1 fm_bell:1 harp:1 | ....5..3...4....
l voice_ooh:4 sax_tenor:1 lead_soft:1 trumpet_mute:1 talkbox:1 flute:1 | kind=hook dens=.4 leap=.4 orn=.75 | sync pop
fx crash=.3 rise=.1 fill=soft
h major IVmaj9 iii7,VI7alt ii9 V13 ; minor i9 iv9 bVImaj9 V7alt ; dorian i11 IV13 i11 IV13 ; major Imaj9 iii7,vi9 ii9 bIImaj7 ; major ii9 iii7 IVmaj9 V9sus4 ; minor bVImaj9 v7 i9 bIIImaj9,IV9
form i4 a16 b16 a16 b16 c8 s8 b16 o4
altform i4 a8 b16 a16 c8 b8 s16 b16 o4
altform i4 a16 c8 b8 s8 a16 b16 b8 o4
altform i4 b8 a16 b16 s16 c8 a8 b16 o4

@hiphop|Hip-hop (boom bap)|groove
bpm 90 82 98
feel s16=.45 hum=.25 lay=10
char en=.58 da=.65 ac=.5 ha=.5 me=.35 de=.45 va=.4 im=.35
mix rev=.25 dec=1.1 dly=.2 side=.2 kick=1.15 bass=1.1 bright=.45 wide=.5 glue=.65 drive=.35
sig k=1 s=1 t=.7 c=.8 b=.7 h=.6
kit lofi:1 kit_rock:3 808:1
kicks loose
hats dusty
d0 k:X......x........ h:x.x.x.x.x.x.x.x.
d1 k:X......x..x..... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X.x....x..xx.... s:....X..o....X..o h:x.x.x.xox.x.x.x. o:..............x.
b bass_upright:2 bass_moog:2 bass_flat:2 bass_sub:1 | R--...R.R-....5. ; R-.R-.....R-7-5- ; R--..r.R-.O-..a.
c piano_soft:1 rhodes:2 piano:2 gtr_jazz:1 strings_pizz:1 vibes:1 | X--.....x--..... ; X...x...X..x.... ; X--x--..x--x---- ; ..x-..x-..x-..x-
pad strings:2 pad_dark:1 choir:1 | X---------------
arp harp:1 vibes:1 piano:2 strings_pizz:1 flute:1 | 1..3..5..3..2.3. ; 1.3.2...1.3.4...
l trumpet_mute:2 flute:1 sax_tenor:1 voice_ooh:1 rhodes:1 | kind=riff dens=.35 leap=.35 orn=.35 | sync pop
stab brass_stab:2 strings_spic:1 | X.............x. ; ......x..x......
tex vinyl=.7
fx crash=.3 rise=0 fill=drum
h minor i7 i7 bVImaj7 v7 ; minor i7 iv7 i7 bVII ; harmonic i bVI iio V7 ; dorian i9 IV9 i9 IV9 ; minor bVImaj7 v7 i7 i7 ; major ii9 V13 Imaj7 vi7
form i4 a16 b8 a16 b8 c8 a16 b16 o4
altform i4 b8 a16 b8 a16 c8 b8 a8 b8 o4
altform i4 a8 b8 a16 c8 b8 a16 b16 o4
altform i4 a16 c8 b8 a16 b8 a8 c8 b8 o4

@trap|Trap|groove
bpm 140 128 152
feel hum=.08
char en=.65 da=.65 ac=.05 ha=.3 me=.45 de=.5 va=.25 im=.3
mix rev=.45 dec=2 dly=.3 side=.35 kick=1.1 bass=1.25 bright=.55 wide=.7 glue=.65 drive=.35
sig h=1 b=1 k=.9 s=.8 a=.7 m=.5
kit trap:5
kicks half
hats cut
d0 h:x.x.x.x.x.x.x.x.
d1 k:X.........x..... c:........X....... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x...x..... c:........X....... h:x.x.x.xxx.x.xxx. o:......x.........
d2 k:X......x..x..x.. c:........X......o h:x.xxx.x.x.x.xxxx i:...x......x.....
hroll .75
b bass_808:6 | R-----....R----- ; R-----R-..R---O- ; R--R--..R----5-- ; R---------r.R-7-
c fm_bell:1 piano:2 strings_pizz:1 synth_stab:1 | X-------x------- ; X...........x... ; X..x..x...x..x..
pad pad_dark:3 choir:3 strings:1 | X---------------
arp fm_bell:3 piano:2 harp:1 flute:2 saw_pluck:1 kalimba:1 | 1..3..2..1..5.3. ; 1.3.5.3.1.3.6.5. ; 1..2..3..2..1...
l flute:2 voice_ooh:2 fm_bell:2 lead_whistle:1 lead_soft:1 | kind=riff dens=.4 leap=.35 orn=.3 | dance pop
tex air=.2
fx crash=.6 rise=.7 fill=trap
h minor i i bVI bVI ; harmonic i i iv V ; phrygian i bII i bII ; minor i bVI bIII bVII ; harmonic i bVI iv V ; minor i i v bVI
form i8 a16 b16 a16 b16 k8 b16 o8
altform i8 b8 a16 b16 k8 a16 b16 b8 o8
altform i8 a8 b16 k8 a16 b8 a8 b16 o8
altform i8 a16 k8 b16 a8 b8 k8 b16 b8 o8

@reggae|Reggae|groove
bpm 76 68 86
feel s16=.4 hum=.28 lay=8
char en=.48 da=.7 ac=.8 ha=.3 me=.45 de=.5 va=.72 im=.4
mix rev=.4 dec=1.6 dly=.4 side=0 kick=1 bass=1.25 bright=.45 wide=.55 glue=.45
sig c=1 b=1 k=1 s=.8 d=1 h=.6 l=.4
kit kit_rock:4
rims drop
hats skank
d0 h:x.x.x.x.x.x.x.x. i:........x.......
d1 k:........X....... i:........x.....o. h:x.xox.x.x.xox.x.
d2 k:........X....... s:........X......o h:x.xox.xox.xox.xo o:......x.........
d2 k:x...X...X...X... s:........X....... h:x.xox.xox.xox.xo
p1 tb:....o.......o...
p2 qh:...x..x....x..x. ql:x.......x....... sk:x.o.x.o.x.o.x.o.
b bass_flat:4 bass_finger:1 bass_sub:1 | R--.5--.R--.3-5- ; ..R-R-5-....R-7- ; R---..R-3-5-.... ; R-R-..5-R-..3-2-
c gtr_clean:2 gtr_funk:2 organ:1 piano_bright:1 | ....x.......x... ; ....x..o....x..o
c2 organ:4 clav:1 | ..x..xx...x..xx. ; ..xxx...x.xxx...
pad organ_soft:1 | X---------------
l voice_ooh:1 organ:1 sax_tenor:1 trumpet:2 lead_square:1 harmonica:2 flute:1 | kind=hook dens=.4 leap=.35 orn=.35 | sync pop
stab brass_stab:3 | X..x..x......... ; ..........x.x...
fx crash=.4 rise=0 fill=reggae
h major I IV I IV ; major I V vi IV ; minor i7 iv7 i7 v7 ; minor i bVII bVI bVII ; major I ii IV V ; major vi IV I V
form i4 a16 b8 a16 b8 s16 b16 o4
altform i4 a8 b8 a16 b8 s16 a8 b16 o4
altform i4 b8 a16 b8 a16 s8 b8 c8 b8 o4
altform i4 a16 s8 b8 a16 b8 s8 b16 o4

@dub|Dub|groove
bpm 74 66 82
feel s16=.35 hum=.28 lay=10
char en=.42 da=.6 ac=.55 ha=.3 me=.25 de=.32 va=.4 im=.55
mix rev=.85 dec=4 dly=.95 side=0 kick=1.05 bass=1.35 bright=.4 wide=.75 glue=.4
sig d=1 b=1 m=1 k=.8 c=.9 t=.4
kit kit_rock:3 lofi:1
rims drop
hats skank
d0 k:........X....... h:x...x...x...x...
d1 k:........X....... i:........x....... h:x.xox.x.x.xox.x.
d2 k:x...x...X...x... s:........X.....o. h:x.xox.xox.xox.xo
p2 ql:...x..x......... wl:..........x..x..
b bass_flat:3 bass_sub:3 | R--.R--.5-7-.... ; R---....R-5-R-.. ; ..R-R-..3-5-R---
c gtr_clean:3 organ:1 synth_stab:1 | ....x........... ; ....x.......x... ; ............x...
c2 organ:3 | ..x..xx.........
pad pad_dark:1 organ_soft:1 | X---------------
l harmonica:2 trumpet:1 flute:1 vibes:1 | kind=drift dens=.22 leap=.35 orn=.3 | sync long
tex air=.35 vinyl=.2
fx crash=.3 rise=.1 fill=reggae
h minor i i bVII bVII ; minor i7 iv7 i7 iv7 ; dorian i i IV IV ; minor i i i v
form i8 a16 b16 k8 a16 s16 b16 o8
altform i8 a8 b16 k8 s16 a8 b16 o8
altform i8 a16 k8 b8 s16 k8 a8 b16 o8
altform i8 a8 k8 a8 b16 a8 s8 b8 k8 b8 o8

@afrobeat|Afrobeat|groove
bpm 112 100 122
feel s16=.15 hum=.28
char en=.68 da=.9 ac=.9 ha=.35 me=.45 de=.78 va=.65 im=.6
mix rev=.3 dec=1.2 dly=.12 side=0 kick=.95 bass=1.08 bright=.55 wide=.7 glue=.5
sig q=1 c=1 k=.8 h=.8 b=.9 d=1 l=.6
kit kit_jazz:2 kit_rock:2
kicks slap
hats sync
d0 k:X.....x......... h:x.xxx.xxx.xxx.xx
d1 k:X.....x..x...... i:....x..x....x... h:x.xxx.xxx.xxx.xx
d2 k:X..x..x..x..x... s:....x..o.x..x..o r:x.xxx.xxx.xxx.xx o:......x.......x.
p1 sk:X.xxX.xxX.xxX.xx cv:x..x..x...x.x...
p2 sk:X.xxX.xxX.xxX.xx ah:x..x..x...x..x.. al:.........x.....x qh:..x..xx...x..xx. ql:x......x.x......
b bass_finger:4 | R..R..5.7...5.R. ; R.R...7.5.7.R... ; ..R.R.7.O..7.5a. ; R..5..7.R..5.7..
c gtr_funk:3 gtr_clean:3 wurli:1 | 1.3.4.3.1.3.5.3. ; x..x..x..x..x.x. ; ..1.3..4..3.1..3
c2 rhodes:2 organ:2 clav:2 wurli:1 | ..x..x....x..x.. ; X-----..x.......
l sax_tenor:3 trumpet:2 sax_alto:2 organ:1 flute:1 | kind=riff dens=.45 leap=.35 orn=.45 | latin sync
stab brass_stab:4 brass:1 | X..x..x...x..... ; ..x.x.x......... ; ........x..x..x.
fx crash=.5 rise=0 fill=drum
h dorian i7 i7 i7 i7 ; dorian i7 i7 IV9 IV9 ; mixolydian I9 I9 bVII bVII ; minor i7 bVII i7 bVII ; dorian i9 v7 i9 IV9
form i8 a16 b16 a8 s16 b16 s16 b8 o8
altform i8 a8 b16 a16 s16 b8 s8 a8 b16 o8
altform i8 a16 s8 b8 a16 b16 s16 b16 o8
altform i8 a8 s8 a16 b16 s8 b8 c8 s16 b8 o8

# ------------------------------------------------------------------ jazz, blues

@swing|Swing / jazz|jazz
metre 4:9 3:1
bpm 148 120 200
feel s8=1 hum=.35
char en=.58 da=.55 ac=1 ha=.92 me=.8 de=.55 va=.68 im=.85
mix rev=.35 dec=1.5 dly=0 side=0 kick=.62 bass=1 bright=.5 wide=.55 glue=.25
sig b=1 h=1 l=1 m=1 c=.9 f=.7 k=.4
kit kit_jazz:4
hats ride
d0 r:x..x.xx..x.x p:...x.....x.. k:o..o..o..o..
d1 r:x..X.xx..X.x p:...x.....x.. k:o..o..o..o.. s:.....o......
d2 r:X..X.xX..X.x p:...x.....x.. k:o..o..o..o.x s:..o..x..o... b:............
d2 r:X..X.xX..X.x p:...x.....x.. k:o..o..o..o.. s:.....o..x..o
b bass_upright:5 | walk ; walk ; walk
c piano:4 gtr_jazz:3 vibes:1 organ:1 | x....x...... ; ..x-....x... ; .....x-....x ; x-....x-.... ; ..x..x......
c2 gtr_jazz:1 | x..x..x..x..
l sax_tenor:4 trumpet:3 sax_alto:2 clarinet:1 vibes:1 piano:1 trumpet_mute:2 | kind=head dens=.55 leap=.4 orn=.55 | swing
stab brass:2 brass_stab:2 | .....x-..... ; ..x..x...... ; ........x-.x
fx crash=.25 rise=0 fill=jazz
h major ii7 V7 Imaj7 vi7 ii7 V7 Imaj7 VI7b9 ; major Imaj7 VI7b9 ii7 V7 iii7 VI7b9 ii7,V7 Imaj7 ; minor iih7 V7b9 i6 i6 iv7 bVII7 bIIImaj7 V7alt ; major Imaj7 Imaj7 ii7 V7 iii7,VI7 ii7,V7 Imaj7 ii7,V7 ; major IVmaj7 iv7,bVII9 iii7 VI7b9 ii7 V7 Imaj7 ii7,V7
hc major iii7 iii7 VI7 VI7 ii7 ii7 V7 V7alt ; major iv7 bVII7 bIIImaj7 bIIImaj7 iih7 V7b9 ii7 V7
form i4 b16 c8 b8 s32 s16 b8 c8 b8 e4
altform i4 b16 c8 b8 s16 b8 s16 b16 c8 b8 e4
altform i4 b8 c8 b8 s16 s16 c8 s8 b8 c8 b8 e4
altform i4 b16 c8 b8 s16 s16 s16 b16 c8 b8 e4

@jazzballad|Jazzová balada|jazz
metre 4:9 3:1
bpm 64 54 76
feel s8=.75 hum=.5 lay=12
char en=.25 da=.1 ac=1 ha=.95 me=.6 de=.38 va=.45 im=.7
mix rev=.6 dec=2.4 dly=.05 side=0 kick=.5 bass=.95 bright=.38 wide=.6 glue=.2
sig l=1 m=1 s=.9 c=.9 b=.7 f=.5
kit kit_brush:5
hats brushes
d0 st:x..x..x..x.. p:...o.....o..
d1 st:x..x..x..x.. p:...o.....o.. k:o.....o..... s:...o.....o..
d2 st:x..x.ox..x.o p:...x.....x.. k:o..o..o..o.. s:.....o.....o r:x..x.xx..x.x
b bass_upright:5 | R-----5---a- ; R-----R---.. ; walk
c piano:4 gtr_jazz:2 rhodes:1 | X-----..x--- ; X----------- ; ..x---..x--- ; X-----x-----
pad strings:3 | X-----------
arp piano_soft:1 harp:1 vibes:1 | ......1.3.5. ; ...3.5......
l sax_tenor:4 trumpet_mute:3 piano:2 clarinet:1 trumpet:1 | kind=head dens=.38 leap=.45 orn=.6 | swing long
fx crash=.1 rise=0 fill=none
h major Imaj9 vi9 ii9 V13 iii7 VI7alt ii9 V13 ; major IVmaj9 iv9,bVII13 Imaj9 vi9 ii9 V13 Imaj9 V7alt ; minor i9 iih7,V7alt i9 iv9 bIIImaj9 bVImaj7 iih7 V7alt ; major Imaj9 iih7,V7b9 vi9 ii9 V13 iii7 VI7alt ii9,V13
hc major iv9 bVII13 bIIImaj9 bIIImaj9 iih7 V7alt ii9 V13
form i4 b16 c8 b8 s16 c8 b8 e4
altform i4 b8 c8 b8 s16 b8 c8 b8 e4
altform i4 b16 c8 b8 s8 s8 b16 c8 b8 e4
altform i4 b8 c8 b8 s8 c8 s8 b16 e4

@bossa|Bossa nova|jazz
bpm 132 116 148
feel hum=.25
char en=.38 da=.5 ac=1 ha=.88 me=.55 de=.48 va=.62 im=.55
mix rev=.45 dec=1.8 dly=.05 side=0 kick=.6 bass=.95 bright=.48 wide=.6 glue=.25
sig c=1 s=.9 b=.9 m=.9 l=.8 k=.6 q=.6
kit kit_jazz:3 kit_brush:2
rims cross
hats latin
d0 h:x.x.x.x.x.x.x.x. k:x.....x.x.....x.
d1 k:x.....x.x.....x. i:x.....x.....x...|..x..... h:x.x.x.x.x.x.x.x.
d1 k:x.....x.x.....x. i:x..x..x...x..x.. h:x.x.x.x.x.x.x.x.
d2 k:x.....x.x.....x. i:x..x..x...x..x.. r:x.x.x.x.x.x.x.x. p:....x.......x...
p1 sk:x.xxx.xxx.xxx.xx
p2 sk:x.xxx.xxx.xxx.xx tr:x...o.x.x...o.x.
b bass_upright:4 bass_flat:1 | R-----5-5-----R- ; R-----R-5-----5- ; R--..-5-5---..a-
c gtr_nylon:6 piano:1 rhodes:1 | x..x..x...x..x.. ; x.x..x..x..x..x. ; X..x--x-..x--x--
c2 piano:2 rhodes:2 vibes:1 | ....x-....x----- ; X-----......x---
pad strings:2 pad_warm:1 | X---------------
l flute:3 gtr_nylon:2 sax_tenor:3 voice_ooh:2 piano:1 clarinet:1 | kind=head dens=.45 leap=.35 orn=.35 | latin sync long
fx crash=.1 rise=0 fill=soft
h major Imaj9 Imaj9 II9 II9 ii9 V13 Imaj9 bII7 ; major Imaj7 vi7 ii9 V7b9 iii7 VI7b9 ii9 V13 ; minor i69 i69 iih7 V7b9 i69 iv9 bII7 i69 ; major ii9 V13 Imaj9 IVmaj7 iih7 V7b9 i69 VI7
hc major bIImaj7 bIImaj7 bV7 bV7 i7 i7 II7 V7b9 ; major iv9 bVII13 bIIImaj9 bVImaj7 ii9 V7b9 Imaj9 V7b9
form i4 b16 c8 b8 s16 c8 b16 e4
altform i4 b8 c8 b8 s16 b8 c8 b16 e4
altform i4 b16 c8 b8 s8 c8 s16 b8 c8 b8 e4
altform i4 b16 c8 b8 s8 s8 b16 c8 b8 e4

@blues|Blues|jazz
bpm 92 66 124
feel s8=1 hum=.35 lay=8
char en=.55 da=.5 ac=.9 ha=.4 me=.6 de=.5 va=.42 im=.85
mix rev=.3 dec=1.2 dly=.08 side=0 kick=.9 bass=1.05 bright=.52 wide=.5 glue=.45 drive=.2
sig m=1 l=1 b=.9 c=.8 h=.7 k=.5
kit kit_rock:3 kit_jazz:1
kicks shuffle
hats ride
d0 k:X.....x..... h:x.xx.xx.xx.x i:...x.....x..
d1 k:X.....x.x... s:...X.....X.. h:x.xx.xx.xx.x
d2 k:X.x...x.x... s:...X..o..X.o r:x.xx.xx.xx.x
b bass_finger:3 bass_flat:2 bass_upright:1 | R.R3.35.56.5 ; R-.R-.5-.7-. ; walk ; R-r3-r5-r6-r
c gtr_crunch:3 piano:3 gtr_clean:2 | x.xx.xx.xx.x ; X.....x..... ; ..x..x..x..x ; X-----..x-..
c2 organ:3 piano:2 | X---------.. ; ..x..x......
l gtr_lead:4 harmonica:4 gtr_clean:1 piano:1 sax_tenor:1 organ:1 | kind=solo dens=.5 leap=.35 orn=.8 | blues
fx crash=.4 rise=0 fill=drum
h blues I7 IV7 I7 I7 IV7 IV7 I7 VI7 ii7 V7 I7 V7 ; blues I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7 ; minpenta i7 i7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7 ; blues I7 IV7 I7 I7 IV9 #IVo7 I7 VI7 II9 V9 I7,VI7 II9,V9
form i4 b12 b12 s12 s12 s12 b12 s12 b12 e4
altform i4 b12 s12 s12 b12 s12 s12 b12 e4
altform i4 b12 b12 s12 s12 b12 s12 b12 b12 e4
altform i4 b12 s12 b12 s12 s12 s12 b12 b12 e4

@fusion|Fusion / acid jazz|jazz
metre 4:9 7:1
bpm 108 96 122
feel s16=.3 hum=.25 lay=4
char en=.65 da=.7 ac=.65 ha=.9 me=.8 de=.65 va=.6 im=.75
mix rev=.35 dec=1.5 dly=.18 side=.05 kick=.95 bass=1.08 bright=.6 wide=.65 glue=.45
sig m=1 c=.9 b=.9 l=1 k=.7 s=.7 h=.6
kit kit_rock:3 kit_jazz:2
kicks slap
hats sync
d0 k:X.........x..... h:x.xox.xox.xox.xo i:....x.......x...
d1 k:X.x....x..x..... s:....X..o.o..X..o h:x.xxx.xxx.xxx.xx
d2 k:X..x..x..xx..... s:....X..o.o.oX..o r:x.xxx.xxx.xxx.xx p:....x.......x...
p2 qh:..x..xx...x..xx. ql:x......x.x...... sk:xoXoxoXoxoXoxoXo
b bass_finger:4 bass_moog:1 | R..R..g7..R.5.7. ; R-.g.R.O.7.5.gR. ; R...R-7.5.gg3.5a
c rhodes:5 gtr_clean:1 organ:1 | X..x--..x..x---- ; ..x..x-...x..x-. ; X-----.x-....x-- ; ...x..x-...x....
c2 gtr_funk:3 clav:1 | .mxm.xmx.mxm.xmx ; ..x..x....x..x..
pad pad_warm:1 strings_synth:1 | X---------------
l sax_alto:3 sax_tenor:2 lead_saw:2 trumpet:1 gtr_clean:1 flute:1 rhodes:1 | kind=head dens=.6 leap=.5 orn=.5 | sixteenth sync
stab brass_stab:3 | X..x............ ; ......x..x..x...
fx crash=.6 rise=.1 fill=drum
h dorian i9 i9 IV13 IV13 ; dorian i11 bIIImaj9 IV13 bVImaj7 ; major IVmaj9 iii7 ii9 bIImaj7 ; major Imaj9 bIIImaj9 bVImaj9 bIImaj7 ; dorian i9 bVII13 bVImaj9 V7alt ; major ii9 V13 iii7 VI7alt
form i8 b16 c8 b8 s32 c8 s8 b16 o4
altform i8 b8 c8 b8 s16 s16 b8 s16 c8 b8 o4
altform i8 b16 c8 b8 s16 c8 s16 b8 c8 b8 o4
altform i8 b8 c8 b16 s16 b8 c8 s16 b16 o4

# ------------------------------------------------------------------ rock and strings

@rock|Rock|rock
bpm 124 104 144
feel hum=.22
char en=.78 da=.55 ac=.75 ha=.2 me=.5 de=.7 va=.55 im=.45
mix rev=.35 dec=1.5 dly=.1 side=0 kick=1.05 bass=1 bright=.6 wide=.8 glue=.65 drive=.3
sig c=1 k=.8 s=.9 l=.9 b=.7 m=.7 h=.5
kit kit_rock:5
kicks backbeat
hats eighth
d0 h:x.x.x.x.x.x.x.x. k:X.......x.......
d1 k:X.......x.x..... s:....X.......X... h:X.x.X.x.X.x.X.x.
d2 k:X.x.....x.x..... s:....X.......X... r:X.x.X.x.X.x.X.x.
d3 k:X..x..x.x.x..... s:....X.......X..o o:X.x.X.x.X.x.X.x.
p2 tb:....x.......x...
b bass_pick:4 bass_finger:2 | r.r.r.r.r.r.r.r. ; R--.R-r.R--.5-7- ; R.r.r.R.r.r.5.a.
c gtr_crunch:5 gtr_dist:2 | X-x-..x-x-x-..x- ; X---x-x---x-x--- ; X-x-x-x-X-x-x-x- ; X--x--x-X--x--x-
c2 gtr_clean:2 organ:3 piano_bright:1 gtr_dist:2 | X--------------- ; X-------X------- ; 1.3.5.3.1.3.5.3.
pad organ_soft:1 strings:1 | X---------------
l gtr_lead:6 voice_ooh:1 organ:1 | kind=hook dens=.45 leap=.4 orn=.6 | rock pop
fx crash=1 rise=.1 fill=rock
h mixolydian I bVII IV I ; major I V vi IV ; minor i bVII bVI bVII ; mixolydian I IV bVII IV ; minor i bIII bVII IV ; major I IV vi V
hb major IV V I vi ; minor bVI bVII i i ; minor bIII bVII i bVI ; major I V ii IV
form i8 a16 p8 b16 a16 b16 c8 s16 b16 e4
altform i8 a8 p8 b16 a16 b16 s16 c8 p8 b16 e4
altform i8 a16 b16 a8 p8 b16 c8 s16 b16 b8 e4
altform i8 b8 a16 p8 b16 a16 c8 s16 b16 e4

@indie|Indie / alternativa|rock
metre 4:9 3:1
bpm 118 98 138
feel hum=.2
char en=.62 da=.55 ac=.7 ha=.4 me=.55 de=.6 va=.6 im=.35
mix rev=.55 dec=2.4 dly=.3 side=.05 kick=.95 bass=1.02 bright=.6 wide=.8 glue=.5 drive=.15
sig c=1 a=.8 l=.7 m=.7 k=.6 s=.6 b=.6
kit kit_rock:5
kicks backbeat
hats sync
d0 k:X.......X....... h:x.x.x.x.x.x.x.x.
d1 k:X.....x.x....... s:....X.......X... h:x.xxx.xxx.xxx.xx
d2 k:X...X...X...X... s:....X.......X... h:x.x.x.x.x.x.x.x. o:..x...x...x...x.
d2 k:X.x...x.x.x..... t3:x.x.x.x.x.x.x.x. s:....X.......X...
p1 tb:x.x.x.x.x.x.x.x.
p2 tb:x.xxx.xxx.xxx.xx sk:x.x.x.x.x.x.x.x.
b bass_pick:3 bass_finger:3 | r.r.r.r.r.r.r.r. ; R--R--R-5--5--a- ; R-.R-.r.R-.5-.7.
c gtr_clean:5 gtr_steel:2 gtr_crunch:2 | 1.3.4.3.2.3.4.3. ; X-x-x-xx.xx-x-x- ; X--x--x--x--x-x- ; 1.35.31.35.31.35
c2 gtr_crunch:2 piano_bright:2 strings_synth:1 | X-------X------- ; X---x---X---x---
pad strings_synth:2 pad_warm:2 organ_soft:1 | X---------------
arp glock:1 gtr_clean:2 pluck_soft:1 | 1..3..5..3..4.3. ; 5.3.4.3.5.3.6.5.
l voice_ooh:2 gtr_clean:3 lead_square:1 gtr_lead:1 glock:1 | kind=hook dens=.45 leap=.4 orn=.25 | pop rock
fx crash=.9 rise=.2 fill=rock
h major I iii vi IV ; major IV I V vi ; major vi IV I V ; major Iadd9 IVmaj7 vi7 V ; minor bVI bIII bVII i ; major IVmaj7 V vi7 iii7
form i8 a16 p8 b16 a16 b16 c16 b16 o8
altform i8 a8 p8 b16 a16 c8 a8 b16 s8 b8 o8
altform i8 a16 b16 a16 p8 b16 c8 a8 b16 o8
altform i8 b8 a16 p8 b16 a8 c16 b16 b8 o8

@metal|Metal|rock
metre 4:12 7:1
bpm 156 128 184
feel hum=.12
char en=.96 da=.35 ac=.7 ha=.2 me=.6 de=.8 va=.12 im=.45
mix rev=.3 dec=1.6 dly=.1 side=0 kick=1.15 bass=.95 bright=.62 wide=.9 glue=.8 drive=.4
sig c=1 k=1 s=.8 l=.9 m=.8 b=.6
kit kit_rock:5
kicks double
hats eighth
peak bright
d0 h:X...X...X...X... k:X...............
d1 k:X.xxX.xxX.xxX.xx s:....X.......X... h:X...X...X...X...
d2 k:XxxxXxxxXxxxXxxx s:....X.......X... r:X.x.X.x.X.x.X.x.
d2 k:X..xx..xX..xx.xx s:....X.......X... y:X...X...X...X...
d3 k:X.x.X.x.X.x.X.x. s:..X...X...X...X. r:X.x.X.x.X.x.X.x.
b bass_pick:5 | r.rrr.rrr.rrr.rr ; rrrrrrrrrrrrrrrr ; r..rr..rr..rr.rr
c gtr_dist:6 | r.rrr.rrX-..X-.. ; rrrrrrrrX---X--- ; X---rrrrX---rrrr ; r..rr..rX--X--X- ; X-------X-------
c2 gtr_dist:4 | X--------------- ; X-------X-------
pad choir:2 strings:2 | X---------------
arp gtr_lead:1 strings_spic:1 | 1323142313231424
l gtr_lead:6 | kind=hook dens=.65 leap=.45 orn=.5 | rock sixteenth pop
fx crash=1 rise=.1 fill=rock
h minor i5 bVI5 bIII5 bVII5 ; phrygian i5 bII5 i5 bII5 ; minor i5 i5 bVI5 bVII5 ; harmonic i5 bVI5 iv5 V5 ; phrygian i5 bIII5 bII5 i5
hb minor bVI bVII i i ; minor i bVII bVI V ; harmonic i bVI bIII V
form i8 a16 p8 b16 a16 b16 c8 s16 b16 e4
altform i8 a8 p8 b16 a16 b16 c8 s16 k8 b16 e4
altform i8 a16 b16 a8 p8 b16 s16 c8 a8 b16 e4
altform i8 a8 c8 a16 p8 b16 s16 a8 b16 b8 e4

@punk|Punk rock|rock
bpm 176 160 192
feel hum=.2
char en=.92 da=.55 ac=.7 ha=.05 me=.45 de=.7 va=.72 im=.25
mix rev=.2 dec=1 dly=0 side=0 kick=1 bass=1.05 bright=.66 wide=.85 glue=.75 drive=.4
sig k=1 s=1 c=1 b=.8 m=.8 l=.6
kit kit_rock:5
kicks backbeat
hats eighth
d0 h:X.x.X.x.X.x.X.x.
d1 k:X.....x.X....... s:....X.......X... h:X.x.X.x.X.x.X.x.
d2 k:X...X...X...X... s:..X...X...X...X. h:X.x.X.x.X.x.X.x.
d2 k:X.....x.X.x..... s:....X.......X... o:X.x.X.x.X.x.X.x.
b bass_pick:5 | r.r.r.r.r.r.r.r. ; r.r.r.r.r.r.5.7.
c gtr_dist:4 gtr_crunch:2 | x.x.x.x.x.x.x.x. ; X---x.x.X---x.x. ; X-------X-------
c2 gtr_dist:3 gtr_crunch:3 organ:1 gtr_clean:1 | X-------X------- ; X---X---X---X---
l gtr_lead:5 gtr_clean:2 organ:1 harmonica:1 | kind=hook dens=.55 leap=.3 orn=.15 | rock pop
fx crash=1 rise=0 fill=rock
h major I IV V V ; major I V vi IV ; major I vi IV V ; major I iii IV V ; mixolydian I bVII IV I
form i4 a16 b16 a16 b16 c8 b16 e4
altform i4 a8 b16 a16 b8 c8 a8 b16 b8 e4
altform i4 b8 a16 b16 a16 c8 b16 b8 e4
altform i4 a16 c8 b16 a16 b16 a8 b16 e4

@postrock|Post-rock|rock
metre 4:6 6:2
bpm 116 92 138
feel hum=.25
char en=.55 da=.2 ac=.7 ha=.45 me=.4 de=.6 va=.45 im=.3
mix rev=.95 dec=4.5 dly=.6 side=0 kick=.95 bass=1 bright=.55 wide=1 glue=.5
sig f=1 a=1 p=.7 c=.8 d=.6 m=.6 l=.6
kit kit_rock:5
kicks train
hats eighth
d0 r:x...x...x...x...
d1 k:X.......x....... i:........x....... r:x.x.x.x.x.x.x.x.
d2 k:X.....x.x....... s:........X....... r:X.x.X.x.X.x.X.x. t3:..x...x....x..x.
d3 k:X..x..x.X..x.... s:........X....... y:X...X...X...X...
b bass_finger:3 bass_pick:2 | R-------R------- ; r.r.r.r.r.r.r.r. ; R-----R-5---7---
c gtr_clean:5 | 1.3.5.3.1.3.5.3. ; X--------------- ; 1..3..5..3..1.3.
c2 gtr_crunch:3 gtr_dist:2 | xxxxxxxxxxxxxxxx ; X-------X-------
pad strings:3 pad_warm:2 choir:1 | X---------------
arp gtr_clean:4 glock:2 piano:1 | 5.3.5.4.5.3.5.6. ; 5555444433335555
l gtr_clean:3 gtr_lead:2 strings:1 glock:1 cello:1 | kind=drift dens=.3 leap=.4 orn=.15 | long pop
tex air=.3
fx crash=1 rise=.4 fill=rock
h major I iii vi IV ; major IVmaj7 I V vi ; minor i bVI bIII bVII ; major vi IV I V ; major Iadd9 Iadd9 vi7 IVmaj7
form i16 a16 c16 p16 b16 k8 a8 p16 b16 b16 o8
altform i8 a16 c8 p8 b16 a16 c8 k8 p8 b16 b16 o8
altform i16 a16 p16 b16 c16 a8 p8 b16 k8 b16 o8
altform i8 a16 c16 a8 p16 b16 k16 c8 p8 b16 o8

@country|Country|rock
metre 4:7 3:1
bpm 112 92 132
feel s8=.15 hum=.28
char en=.58 da=.6 ac=1 ha=.15 me=.6 de=.6 va=.8 im=.5
mix rev=.35 dec=1.4 dly=.08 side=0 kick=.85 bass=1 bright=.6 wide=.65 glue=.45
sig c=1 b=1 l=.9 s=.7 m=.8 a=.6
kit kit_rock:3 kit_brush:2
kicks train
hats eighth
d0 k:X.......X....... h:..x...x...x...x.
d1 k:X.......X....... s:....x.......x... h:x.x.x.x.x.x.x.x.
d2 k:X.....x.X....... s:..x.X.x...x.X.xx h:x.x.x.x.x.x.x.x.
p1 tb:....x.......x...
b bass_finger:2 bass_upright:3 | R---....5---.... ; R-......5-....a. ; R-..R-..5-..s-a-
c gtr_steel:6 | B...x.xoF...x.xo ; B...x...F...x.x. ; X..xx.xo.xx.x.xo ; B.x.x.x.F.x.x.x.
c2 gtr_clean:2 piano:2 banjo:2 | ....x.......x... ; 1.3.4.3.1.3.5.3. ; ..x...x...x...x.
pad strings:1 organ_soft:1 | X---------------
arp banjo:4 | 1343134313431343 ; 3.143143.1431431
l violin:3 harmonica:2 gtr_clean:3 banjo:1 voice_ooh:1 | kind=hook dens=.5 leap=.35 orn=.6 | folk pop
fx crash=.6 rise=0 fill=drum
h major I IV I V ; major I I IV V ; major I V vi IV ; major vi IV I V ; major I IV V I
hb major IV I V I ; major IV V I vi ; major I IV I V
form i8 a16 b16 a16 b16 s16 c8 b16 e4
altform i8 a8 b16 a16 b16 s16 a8 c8 b16 e4
altform i8 a16 c8 b16 a8 s16 b16 c8 b16 e4
altform i8 b8 a16 b16 a16 s8 c8 b16 b8 e4

@folk|Folk / akustika|rock
metre 4:5 6:2 3:1
bpm 100 78 124
feel s16=.1 hum=.35
char en=.38 da=.3 ac=1 ha=.35 me=.6 de=.45 va=.6 im=.35
mix rev=.5 dec=1.8 dly=.08 side=0 kick=.7 bass=.9 bright=.55 wide=.65 glue=.3
sig c=1 l=.8 q=.5 m=.7 p=.4 b=.5
kit kit_brush:3
kicks train
hats eighth
d0 h:....o.......o...
d1 k:X.......x....... s:....o.......o...
d2 k:X.....x.x....... s:....x..o....x..o h:x.x.x.x.x.x.x.x.
p1 jb:x.....x.x....... js:....o.......o... sk:x.x.x.x.x.x.x.x.
p2 jb:X.....x.x..x.... js:....x..o....x..o sk:xoxoxoxoxoxoxoxo tb:....x.......x...
b bass_upright:4 contrabass:1 | R-------5---..a- ; R-----R-5------- ; R-------R-------
c gtr_steel:5 gtr_nylon:3 | B.3.4.3.F.3.4.3. ; B.34.3.4F.34.3.4 ; X...x.xo.xx.x.xo ; B.3.5.4.3.4.5.4.
c2 gtr_nylon:2 piano_soft:1 harp:1 | X-------x------- ; 3...5...4...3...
pad strings:2 accordion:1 | X---------------
arp banjo:1 harp:1 glock:1 | 1.3.5.3.4.3.5.3.
l violin:2 flute:2 voice_ooh:3 harmonica:2 cello:1 gtr_steel:1 accordion:1 | kind=hook dens=.42 leap=.35 orn=.4 | folk pop
fx crash=.15 rise=0 fill=soft
h major I V vi IV ; major I IV I V ; dorian i bVII IV i ; major vi IV I V ; major Iadd9 V6 vi7 IVadd9 ; minor i bVI bIII bVII
form i8 a16 b16 a16 b16 c8 b16 e4
altform i8 a8 b16 a16 c8 a8 b16 a8 e4
altform i8 a16 c8 b16 a16 b16 c8 b8 e4
altform i8 b8 a16 b16 a8 c16 b16 a8 e4

# ------------------------------------------------------------------ world

@salsa|Salsa|world
bpm 184 168 204
feel hum=.22
char en=.75 da=.98 ac=1 ha=.5 me=.6 de=.85 va=.75 im=.6
mix rev=.35 dec=1.4 dly=.05 side=0 kick=.7 bass=1.12 bright=.62 wide=.7 glue=.45
sig q=1 b=1 c=1 d=1 l=.8 m=.5
kit kit_jazz:2
hats bell
d1 b:x...x.x.x...x.x.
d2 b:X...x.x.X...x.x. t1:............x.x.
p0 cv:....x...x.......|x.....x.....x... sk:x.x.x.x.x.x.x.x.
p1 cv:....x...x.......|x.....x.....x... qm:x.x.x...x.x..... ql:............x.x. qh:....X.......X... gh:x.o.x.o.x.o.x.o.
p2 cv:....x...x.......|x.....x.....x... qm:x.x.x...x.x..... ql:............X.X. qh:....X.......X... cw:X...x.x.X...x.x. gu:x-..x.x.x-..x.x. gh:X.o.x.o.x.o.x.o.
b bass_upright:3 bass_finger:3 | ......5-....O-..|......5-....O-.. ; R-....5-....a-.. ; ......R-....5-..
antic 1
c piano:6 | X.x.X..x..x.x.x.|.x.x..x.x..x.x.x ; T.B.TT.B.T.B.T.T|.T.B.T.TB.T.B.T. ; X.T..T.X.T.T..T.|T.X..T.T.X.T.T..
c2 gtr_nylon:1 vibes:1 | ....x.......x...
l trumpet:5 flute:3 sax_alto:1 violin:1 piano:1 | kind=hook dens=.5 leap=.4 orn=.35 | latin dance
stab brass_stab:5 brass:1 | x.....x...x..... ; ..x...x-....x... ; X..x..x.........
fx crash=.5 rise=0 fill=latin
h minor i7 iv7 V7 i7 ; dorian i7 IV7 i7 IV7 ; major I IV V IV ; minor i7 bVII bVI V7 ; major I vi7 ii7 V7 ; harmonic i i iih7 V7b9
form i8 a16 b16 a16 b16 s16 b16 c8 b16 e4
altform i8 a8 b16 a16 s16 b16 c8 s16 b16 b8 e4
altform i8 a16 c8 b16 a8 b16 s16 b8 s16 b16 e4
altform i8 a8 s8 a16 b16 c8 b16 s16 b16 b8 e4

@samba|Samba|world
bpm 104 94 116
feel s16=.1 hum=.25
char en=.75 da=.95 ac=1 ha=.6 me=.6 de=.85 va=.85 im=.5
mix rev=.35 dec=1.3 dly=.05 side=0 kick=.9 bass=1.05 bright=.6 wide=.7 glue=.45
sig q=1 k=1 c=1 b=.7 l=.7 d=1 m=.6
kit kit_jazz:3
hats sync
d0 k:x.......X.......
d1 k:x..xx..xX..xx..x h:x.xxx.xxx.xxx.xx p:....x.......x...
d2 k:x..xx..xX..xx..x s:xoxxoxoxxoxoxxox r:x.xxx.xxx.xxx.xx
p0 sk:XxxXXxxXXxxXXxxX
p1 sk:XxxXXxxXXxxXXxxX tb:x.oxx.oxx.oxx.ox ah:x..x..x..x..x.x. al:.x....x.........
p2 sk:XxxXXxxXXxxXXxxX tb:X.oxX.oxX.oxX.ox ah:x.x..x.x..x..x.. al:....x......x...x qh:..x..xx...x..xx. ql:x......xx......x tr:x.x.x.xox.x.x.xo
b bass_finger:3 bass_upright:2 | R--rR--r5--r5--r ; R--..r5-R--..r5- ; R--rO--r5--r3--a
c gtr_nylon:6 | x.xx.x.xx.x.x.x. ; xx.x.xx.xx.x.x.x ; B.x.x..xF.x.x..x
c2 piano:2 rhodes:1 | ..x..x....x..x.. ; X..x..x...x..x..
l flute:3 clarinet:1 trumpet:2 gtr_nylon:1 sax_alto:1 whistle:0 | kind=hook dens=.6 leap=.4 orn=.4 | latin sixteenth
stab brass_stab:3 | X..x..x......... ; ..x..x..........
fx crash=.4 rise=0 fill=latin
h major I69 VI7 ii7 V7 ; major Imaj7 vi7 ii7 V7 ; minor i7 iv7 V7 i7 ; major I I7 IV iv6 ; major I69 bIIIo7 ii7 V7
form i8 a16 b16 a16 b16 s16 c8 b16 e4
altform i8 a8 b16 a16 s16 b16 c8 b16 e4
altform i8 a16 c8 b16 a16 b8 s16 b16 e4
altform i8 b8 a16 b16 s16 a8 c8 b16 b8 e4

@reggaeton|Reggaeton|world
bpm 94 86 102
feel hum=.08
char en=.68 da=.95 ac=.15 ha=.25 me=.5 de=.5 va=.5 im=.25
mix rev=.35 dec=1.5 dly=.3 side=.4 kick=1.1 bass=1.15 bright=.6 wide=.65 glue=.6
sig s=1 k=.9 b=.7 a=.6 l=.6 m=.4
kit trap:2 808:2 909:1
hats latin
d0 k:X...X...X...X...
d1 k:X...X...X...X... s:...x..x....x..x.
d2 k:X...X...X...X... s:...X..X....X..X. h:x.x.x.x.x.x.x.x.
p1 sk:x.x.x.x.x.x.x.x.
p2 sk:xoxoxoxoxoxoxoxo tb:....x.......x... qh:...x..x....x..x.
b bass_808:3 bass_sub:2 | R-----R-R-----R- ; R--R--R-R--R--R- ; R-------R-----5-
c pluck_soft:2 gtr_nylon:2 synth_stab:2 piano_bright:1 | X..x..x...x..x.. ; ..x...x...x...x. ; X..x..x.X..x..x.
pad pad_warm:2 pad_glass:1 | X---------------
arp pluck_soft:2 fm_bell:1 marimba:2 kalimba:1 gtr_nylon:1 | 1..3..5..3..4.3. ; 1..2..3..1..2.3.
l voice_ooh:2 flute:1 lead_soft:2 trumpet:1 lead_whistle:1 | kind=hook dens=.5 leap=.3 orn=.3 | dance pop
fx crash=.7 rise=.7 fill=edm
h minor i bVI bIII bVII ; minor bVI bVII i i ; minor i iv bVII bIII ; harmonic i iv V i ; major vi IV I V
form i8 a16 p8 b16 a16 p8 b16 k8 b16 o4
altform i8 a8 p8 b16 a16 b16 k8 p8 b16 o4
altform i8 a16 b16 a8 p8 b16 k8 a8 b16 o4
altform i8 b8 a16 p8 b16 k8 a16 b16 b8 o4

@tango|Tango|world
bpm 122 108 134
feel hum=.35
char en=.55 da=.6 ac=1 ha=.55 me=.7 de=.55 va=.22 im=.45
mix rev=.5 dec=1.9 dly=0 side=0 kick=.4 bass=1.05 bright=.5 wide=.65 glue=.35
sig l=1 b=1 c=1 m=1 p=.6
kit kit_brush:1
b contrabass:3 bass_upright:3 | R---5---R---5--- ; R-----R-5---a--- ; R--R--R-R---5---
c accordion:4 piano:4 | X...x...X...x... ; X..X..X.X...x... ; X...x...X...x.x. ; ..x...x...x...x.
c2 piano:3 strings_pizz:1 | X...X...X...X... ; B...x...F...x...
pad strings:3 | X---------------
arp strings_spic:2 piano:1 | 1.3.5.3.1.3.5.3.
l violin:5 accordion:4 clarinet:1 | kind=hook dens=.55 leap=.5 orn=.6 | folk latin long
stab strings_spic:3 | x...x...x...x... ; X..x..x.........
fx crash=0 rise=0 fill=none
h harmonic i i iv V7 ; harmonic i V7 V7 i ; harmonic iv i V7 i ; minor i bVII bVI V7 ; harmonic i iio7 V7 i
hb major I V7 V7 I ; major I vi ii7 V7
form i4 a16 b16 a16 c8 s16 b16 a8 e4
altform i4 a8 b16 a16 c8 b8 s16 a8 b8 e4
altform i4 a16 c8 b16 a8 s16 c8 b16 a8 e4
altform i4 a8 c8 a16 b16 s8 b16 a16 e4

@cumbia|Cumbia|world
bpm 98 88 108
feel s16=.12 hum=.25
char en=.6 da=.92 ac=.9 ha=.25 me=.5 de=.65 va=.72 im=.4
mix rev=.3 dec=1.2 dly=.15 side=0 kick=.9 bass=1.12 bright=.55 wide=.65 glue=.45
sig q=1 c=.9 b=1 l=.8 d=.8
kit kit_rock:2
kicks train
d1 k:X.......X.......
d2 k:X...x...X...x... i:....x.......x...
p0 gu:X-xxX-xxX-xxX-xx
p1 gu:X-xxX-xxX-xxX-xx qh:..x...x...x...xx ql:x.......x.......
p2 gu:X-xxX-xxX-xxX-xx qh:..x.x.x...x.x.xx ql:x.......x....... cw:X...x...X...x... ts:x.x.x.x.x.x.x.x.
b bass_finger:3 bass_flat:2 | R---....3-..5-.. ; R---..R-5---5--- ; R-......5-..5-..
c accordion:3 gtr_clean:2 piano:1 organ:1 | ....x.......x... ; ..x...x...x...x. ; ....x.x.....x.x.
c2 gtr_nylon:2 gtr_funk:1 | ..x...x...x...x.
l accordion:4 clarinet:2 flute:2 trumpet:1 steelpan:1 | kind=hook dens=.55 leap=.35 orn=.45 | latin folk dance
stab brass_stab:2 | ..x..x..x....... ; X..x..x.........
fx crash=.3 rise=0 fill=latin
h minor i i V7 i ; minor i bVII bVI V7 ; major I IV V I ; minor i bIII bVII i
form i8 a16 b16 a16 b16 s16 b16 e4
altform i8 a8 b16 a16 s16 b16 a8 b8 e4
altform i8 a16 s8 b16 a16 b16 c8 b16 e4
altform i8 b8 a16 b16 a8 s16 a8 b16 e4

@celtic|Keltská hudba|world
metre 4:3 6:2
bpm 116 100 132
feel s16=.2 hum=.25
char en=.6 da=.6 ac=1 ha=.12 me=.8 de=.5 va=.7 im=.3
mix rev=.55 dec=2 dly=.05 side=0 kick=.6 bass=.85 bright=.55 wide=.65 glue=.3
sig l=1 q=.9 c=.7 m=.8 f=.5
kit kit_brush:1
p0 fr:X.......x.......
p1 fr:X..xx..xX..xx.xx
p2 fr:X.xxX.xxX.xxX.xx tb:....x.......x...
b contrabass:3 bass_upright:1 | R-------5------- ; R-----------..a- ; R-------R---5---
c gtr_steel:4 harp:3 | X.xoX.xoX.xoX.xo ; B.x.x.xoF.x.x.xo ; 1.3.5.3.4.3.5.3.
c2 harp:2 accordion:2 | X------- X------- ; ..x...x...x...x.
pad strings:3 accordion:1 | X---------------
arp harp:3 | 1.3.5.6.5.3.4.3.
l flute:4 violin:4 accordion:1 oboe:1 | kind=tune dens=.85 leap=.4 orn=.7 | reel folk
fx crash=0 rise=0 fill=none
h dorian i bVII i bVII ; mixolydian I bVII I bVII ; major I V vi IV ; dorian i IV bVII i ; major I IV I V ; minor i bVII bVI bVII
form i8 a16 b16 a16 b16 c8 a8 b16 e4
altform i8 a8 b16 a16 b8 c16 b8 a16 b8 e4
altform i8 a16 c8 b16 a16 b16 c8 b16 e4
altform i8 a8 c8 a8 b16 a8 b16 s16 b16 e4

@polka|Dechovka / polka|world
metre 4:4 3:1
bpm 118 106 128
feel hum=.25
char en=.62 da=.85 ac=1 ha=.12 me=.7 de=.6 va=.92 im=.2
mix rev=.4 dec=1.5 dly=0 side=0 kick=.85 bass=1.1 bright=.55 wide=.65 glue=.4
sig b=1 c=1 l=1 k=.7 s=.7 m=.8 f=.5
kit kit_jazz:2 kit_rock:1
hats oom
d1 k:X.......X....... s:....x.......x... h:....x.......x...
d2 k:X.......X....... s:....x..o....x.xx C:X...............
b horns:0 bass_upright:1 contrabass:2 bassoon:3 | R-......5-...... ; R-......5-..3-a- ; R-......5-......
c brass:2 accordion:4 horns:2 | ....x.......x... ; ....x.x.....x.x.
c2 accordion:2 clarinet:0 | X-------X-------
pad horns:2 | X---------------
l clarinet:4 trumpet:4 accordion:2 | kind=tune dens=.6 leap=.4 orn=.45 | folk reel pop
harm 1
stab brass:2 brass_stab:2 | ............x.x. ; x...x...x.......
fx crash=.6 rise=0 fill=drum
h major I I V7 V7 V7 V7 I I ; major I IV V7 I ; major I V7 V7 I ; major IV I V7 I
hb major I I IV IV V7 V7 I I ; major IV IV I I V7 V7 I I
form i4 a16 b16 a16 c16 b16 a16 e4
altform i4 a8 b16 a16 c16 a8 b16 a8 e4
altform i4 a16 c16 b16 a8 b16 c8 a16 e4
altform i4 a8 c16 b16 a16 c8 b16 a8 e4

# ------------------------------------------------------------------ orchestra, piano

@film|Filmová / epická|orchestral
metre 4:6 6:1 3:1
bpm 98 72 132
feel hum=.25
char en=.7 da=.2 ac=.95 ha=.35 me=.45 de=.75 va=.35 im=.25
mix rev=.9 dec=3.6 dly=.1 side=0 kick=1 bass=1.05 bright=.55 wide=.9 glue=.4
sig a=1 p=.9 q=1 l=.9 f=.9 m=.8 b=.7
kit kit_rock:1
pkit orch_perc
p1 bd:X...............
p2 bd:X..x..x.X..x..x. t3:..xx..xx..xx..xx
p3 bd:X..x..x.X.x.x.x. t3:x.xxx.xxx.xxx.xx t2:....x.......x... rl:................
timp 1
b cellos_bass:5 contrabass:2 | R--------------- ; r.r.r.r.r.r.r.r. ; r.rrr.rrr.rrr.rr ; R-------R-------
c horns:4 brass:3 strings:2 | X--------------- ; X-------X------- ; X-----X-X-------
c2 choir:4 brass:1 | X---------------
pad strings:5 | X---------------
arp strings_spic:6 | 1.11.11.11.11.11 ; 1131113111411131 ; 1.3.1.3.1.4.1.3. ; 1..1..1..1..1.1.
l horns:3 violin:2 strings:3 trumpet:2 cello:2 flute:1 oboe:1 choir:1 | kind=hook dens=.32 leap=.5 orn=.1 | long folk rock
stab brass:3 brass_stab:1 | X--------------- ; X-------........ ; X--x--X---------
fx crash=.8 rise=.6 fill=film
h minor i bVI bIII bVII ; minor i bVII bVI bVII ; minor i i bVI bVI iv iv V V ; major I V vi IV ; harmonic i bVI iv V ; minor bVI bVII i i ; phrygian i bII bVII i
form i8 a16 p8 b16 c8 a8 p8 b16 b16 e8
altform i8 a8 p8 b16 c16 a16 p8 b16 e8
altform i8 a16 c8 p8 b16 a16 c8 b16 b8 e8
altform i8 a16 b8 a8 c16 p8 b16 b16 e8

@classical|Klasická hudba|orchestral
metre 4:3 3:2
bpm 108 72 144
feel hum=.35
char en=.45 da=.15 ac=1 ha=.45 me=.75 de=.5 va=.6 im=.2
mix rev=.7 dec=2.2 dly=0 side=0 kick=.4 bass=.95 bright=.5 wide=.8 glue=.1
sig l=1 c=.9 m=1 f=1 p=.6 b=.6
kit kit_brush:0
pkit orch_perc
timp .5
b cellos_bass:3 contrabass:2 bassoon:2 | R---5---R---5--- ; R-------5------- ; R-..R-..R-..5-.. ; 3:R-..5-..5-..
c strings_spic:2 strings_pizz:2 piano:3 | 1.3.2.3.1.3.2.3. ; ..x.x.x...x.x.x. ; 1.35.31.35.31.35 ; 3:....x...x...
c2 horns:2 clarinet:0 | X-------X------- ; X---------------
pad strings:4 horns:1 | X---------------
arp harp:1 piano:2 strings_pizz:1 | 1.3.5.6.5.3.2.3.
l violin:4 flute:3 oboe:3 clarinet:3 piano:2 strings:2 cello:1 | kind=theme dens=.55 leap=.4 orn=.35 | folk long waltz reel
harm .5
fx crash=.1 rise=0 fill=none
h major I V7 V7 I ; major I IV V7 I ; major I vi ii6 V7 ; major I V6 vi iii IV I ii V7 ; minor i iv V7 i ; harmonic i V7 i V7 ; major I ii7 V7 I ; major I,V6 vi,iii IV,I ii7,V7
hc harmonic i iv V7 i ; major vi iii IV I ; major II7 V II7 V7
form a16 b8 a8 c16 b8 a8 s16 a8 e4
altform a8 b16 a8 c16 a8 s16 b8 a8 e4
altform a16 c8 a8 b16 s8 c8 b8 a16 e4
altform a8 c16 b8 a8 s16 c8 b8 a16 e4

@baroque|Baroko|orchestral
metre 4:3 3:1
bpm 92 70 116
feel hum=.22
char en=.48 da=.2 ac=1 ha=.45 me=.85 de=.6 va=.5 im=.2
mix rev=.65 dec=2.4 dly=0 side=0 kick=.4 bass=.95 bright=.52 wide=.7 glue=.1
sig l=1 b=1 c=1 m=1 a=.6
kit kit_brush:0
b cello:3 cellos_bass:2 bassoon:2 | walk8 ; R---R---5---3--- ; walk8
c harpsi:5 pipeorgan:2 | X---x---X---x--- ; 1.3.5.3.1.3.5.3. ; X-------x---x---
pad strings:2 pipeorgan:2 | X---------------
arp harpsi:3 strings_spic:1 | 1353135313531353 ; 1.3.5.3.6.5.3.5.
l violin:5 oboe:3 flute:2 trumpet:1 pipeorgan:1 | kind=sequence dens=.8 leap=.35 orn=.4 | reel sixteenth folk
harm .6
fx crash=0 rise=0 fill=none
h minor i iv7 bVII7 bIIImaj7 bVImaj7 iio7 V7 i ; major I V vi iii IV I IV V ; harmonic i V7 i V7 iv i iio7 V7 ; major I IV7M viio iii7 vi7 ii7 V7 I ; major I,V6 vi,iii6 IV,I6 ii7,V7
form a16 b16 a8 c16 b16 a16 e4
altform a8 b16 a16 c16 a8 b16 a8 e4
altform a16 c8 b16 a8 c8 b8 a16 e4
altform a8 c8 a8 b16 c16 b8 a16 e4

@minimal|Minimalismus|orchestral
metre 4:5 6:1 7:1
bpm 124 100 144
feel hum=.12
char en=.45 da=.25 ac=.9 ha=.4 me=.3 de=.6 va=.55 im=.15
mix rev=.65 dec=2.6 dly=.2 side=0 kick=.4 bass=.9 bright=.5 wide=.85 glue=.2
sig a=1 f=1 c=1 m=.7 p=.6 d=.4
kit kit_brush:0
b cellos_bass:3 bass_sub:1 contrabass:2 | R--------------- ; R-----R-----R---
c piano:6 marimba:3 | 1.2.3.1.2.3.1.2. ; 1231231212312312 ; 1.3.2.4.3.2.4.3. ; 12.312.312.312.3
c2 marimba:3 vibes:2 strings_pizz:1 clarinet:0 | 3.21.3.21.3.21.3 ; 1..2..3..1..2.3. ; 5.3.4.5.3.4.5.3.
pad strings:4 organ_soft:1 | X---------------
arp marimba:3 glock:1 piano:2 harp:1 strings_spic:1 | 1234123412341234 ; 5.4.3.5.4.3.5.4. ; 1.4.2.5.3.4.2.5.
l cello:2 violin:2 clarinet:2 strings:2 flute:1 | kind=drift dens=.25 leap=.3 orn=0 | long
fx crash=0 rise=0 fill=none
h minor i bVI bIII bVII ; major I iii vi IV ; major Iadd9 Iadd9 vi7 vi7 IVmaj7 IVmaj7 V V ; minor i i bVI bVI bIII bIII bVII bVII ; major IVmaj7 I V6 vi ; dorian i i IV IV
form i8 a16 b16 c16 b16 a16 c8 b16 o8
altform i8 a8 b16 c16 a16 b16 c8 a8 b8 o8
altform i8 a16 c8 b16 a8 c16 b16 a16 o8
altform i8 a8 c8 a16 b16 c8 b16 a8 b8 o8

@piano|Sólový klavír|orchestral
metre 4:5 3:1 6:1
bpm 74 58 96
feel hum=.55
char en=.25 da=.05 ac=1 ha=.5 me=.55 de=.35 va=.45 im=.4
mix rev=.65 dec=2.6 dly=.05 side=0 kick=.3 bass=.85 bright=.42 wide=.7 glue=.1
sig c=1 l=1 m=.7 f=.8
kit kit_brush:0
rubato 1
c piano:5 piano_soft:4 | B.F.3.4.5.4.3.4. ; B...3.5.4.5.3.5. ; B.F.4.5.6.5.4.3. ; B-------x---x--- ; B.3.5.3.F.3.5.3.
pad strings:1 pad_warm:0 | X---------------
l piano:6 | kind=theme dens=.42 leap=.45 orn=.25 | pop long folk
fx crash=0 rise=0 fill=none
h major I V vi IV ; minor i bVI bIII bVII ; major Iadd9 iii7 vi7 IVmaj7 ; major vi IV I V ; minor i7 iv7 bVII bIIImaj7 bVImaj7 iio7 V7 i ; major IVmaj7 I V6 vi ; major Imaj7 vi7 IVmaj7 V9sus4
form i4 a16 b16 a8 c8 b16 a8 e4
altform i4 a8 b16 a16 c8 a8 b8 a8 e4
altform i4 a16 c8 b16 a16 b8 a8 e4
altform i4 a8 c8 a8 b16 c8 b8 a16 e4

# ------------------------------------------------------------------ pop

@pop|Pop|pop
bpm 112 92 126
feel hum=.12
char en=.65 da=.75 ac=.45 ha=.35 me=.6 de=.6 va=.72 im=.25
mix rev=.4 dec=1.8 dly=.25 side=.35 kick=1.05 bass=1 bright=.66 wide=.75 glue=.55
sig l=.9 m=.8 f=.7 c=.7 k=.5 s=.5 b=.5
kit 909:1 kit_rock:2 electro:1 trap:1
kicks pocket
hats eighth
d0 k:X.......x....... h:x.x.x.x.x.x.x.x.
d1 k:X.....x.x....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X...X...X...X... c:....X.......X... s:....x.......x... h:x.xxx.xxx.xxx.xx o:..x...x...x...x.
d2 k:X..x..x.X....x.. c:....X.......X... h:x.x.x.x.x.x.x.x. o:......x.........
p1 sk:xoxoxoxoxoxoxoxo
p2 tb:x.xxx.xxx.xxx.xx sk:xoxoxoxoxoxoxoxo
b bass_finger:2 bass_saw:2 bass_moog:1 bass_sub:1 | R--R--R-R--R--R- ; r.r.r.r.r.r.r.r. ; R-----R-..R-..a-
c piano_bright:3 gtr_steel:2 gtr_clean:2 rhodes:1 | X---x---X---x--- ; X..x..x.X..x..x. ; X-x-x-xx.xx-x-x- ; X-----..x-x-....
c2 gtr_funk:2 pluck_soft:2 synth_stab:1 | ..x..x....x..x.. ; 1.3.2.3.1.3.4.3.
pad pad_warm:3 strings:2 pad_saw:1 | X---------------
arp pluck_soft:3 fm_bell:1 arp_square:1 marimba:1 | 1.3.5.3.4.3.5.3. ; 1..3..5..3..4.3.
l voice_ooh:4 lead_soft:2 lead_square:1 piano_bright:1 lead_super:1 | kind=hook dens=.55 leap=.35 orn=.3 | pop dance
fx crash=.9 rise=.5 fill=drum
h major I V vi IV ; major vi IV I V ; major IV V vi I ; major I vi IV V ; minor i bVI bIII bVII ; major IVmaj7 V iii7 vi
hb major IV V I vi ; major I V vi IV ; major vi V IV V ; minor bVI bVII i bIII
form i4 a16 p8 b16 a16 p8 b16 c8 b16 b8 o4
altform i4 a8 p8 b16 a16 b16 c8 p8 b16 b8 o4
altform i4 a16 b16 a8 p8 b16 c8 a8 b16 b8 o4
altform i4 b8 a16 p8 b16 a8 c8 p8 b16 b8 o4

@synthpop|Synth-pop (80s)|pop
bpm 120 108 132
feel hum=.05
char en=.7 da=.82 ac=.05 ha=.35 me=.65 de=.62 va=.68 im=.25
mix rev=.5 dec=2 dly=.3 side=.15 kick=1 bass=1 bright=.7 wide=.75 glue=.5
sig b=1 l=.9 a=1 s=.7 c=.8 k=.5
kit wave:2 electro:2 909:1
kicks motor
hats wave
peak club
d0 k:X...X...X...X...
d1 k:X.......X....... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X...X...X...X... s:....X.......X... h:x.xxx.xxx.xxx.xx o:..x...x...x...x.
p2 cw:..x...x...x..... tb:....x.......x...
b bass_fm:3 bass_saw:2 bass_pluck:2 bass_moog:1 | r.O.r.O.r.O.r.O. ; r.rrr.rrr.rrr.rr ; R..R..R.r.r.5.7.
c fm_piano:2 synth_stab:2 brass_synth:2 strings_synth:1 | X..x..x...x..x.. ; X-------x------- ; ..x..x....x.x...
c2 gtr_clean:2 gtr_funk:1 | x.x...x...x...x. ; ..x...x...x...x.
pad strings_synth:4 pad_warm:1 choir:1 | X---------------
arp arp_square:3 arp_saw:2 fm_bell:1 | 1.2.3.2.4.3.2.3. ; 1323142313231423
l lead_square:3 lead_saw:2 fm_bell:1 lead_fm:2 voice_ooh:2 sax_alto:1 | kind=hook dens=.55 leap=.4 orn=.25 | pop dance
fx crash=.8 rise=.3 fill=tom
h major I V vi IV ; major vi IV V I ; minor i bVI bVII i ; minor bVI bVII i bIII ; major IV V iii vi ; dorian i IV bVII i
hb major IV V vi I ; minor bVI bVII bIII i ; major I bVII IV I
form i8 a16 p8 b16 a16 p8 b16 c8 s8 b16 o8
altform i8 a8 p8 b16 a16 b16 s8 c8 p8 b16 o8
altform i8 a16 b16 a8 p8 b16 c8 s8 b16 b8 o8
altform i8 b8 a16 p8 b16 a16 c8 p8 b16 b8 o8

@industrial|Industrial|electronic
bpm 124 112 134
feel s16=0 hum=.015
char en=.89 da=.82 ac=.05 ha=.08 me=.1 de=.64 va=.08 im=.1
mix rev=.26 dec=1.6 dly=.26 side=.27 kick=1.15 bass=1.22 bright=.42 wide=.45 glue=.7 drive=.69
sig k=.92 h=.72 p=1 b=.98 c=.84 a=.55 m=.46
kit factory:1
hats floor
peak club
d0 k:X.......X..x.... h:x...x...x...x...
d1 k:X..x....X..x.... s:....X.......X... h:x.x.x.x.x.x.x.x.
d2 k:X..x..x.X..x..x. s:....X.......X... h:x.xxx.x.x.xxx.x.
d2 k:X..x....X.x...x. s:....X.......X..o h:x.x.x.x.x.x.x.x. o:......x.......x.
p1 wl:...x..x....x..x.
p2 wl:...x..x....x..x. t3:x.......x....... cw:..........x.....
b bass_roll:3 bass_squelch:2 bass_fm:1 | R..r..r.R..r.r.. ; R.r.O.r.R..r..5. ; R.rR..O.r.rr..O.
c synth_stab:3 gtr_heavy:2 | X..x....X..x.... ; ..x...x....x..x. ; X--...x.X--.....
pad pad_dark:3 | X---------------
arp arp_saw:2 arp_square:1 | 1..1..2.1..1..2. ; 11.1..3.11.1..2.
l synth_stab:3 arp_saw:1 | kind=riff dens=.32 leap=.23 orn=0 | dance
tex air=.18
fx crash=.3 rise=.28 fill=edm
h phrygian i i bII i ; minor i i bVI i ; phrygian i i i bII ; minor i i i iv
form i8 a16 u8 d16 k8 a8 u8 d16 d8 o8
altform i8 a8 b8 k8 u4 d16 a16 u8 d16 o8
altform i4 a16 b8 u4 d16 k8 a16 u4 d16 d8 o8
altform i8 a16 b8 u8 d16 k16 u8 d16 o8
)MG"
