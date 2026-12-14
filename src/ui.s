// Two alpha-only CoreText glyph atlases. UTF-8 Latin-1 and Latin Extended-A.
.bss
.p2align 4
widths: .space 4096
buffer: .space 256
frames: .space 4
fps: .space 4
ms10: .space 4
.p2align 3
lastTime: .space 8
.text
fontInit:
    frame
    mov w19,#0
fontLoop:
    mov w0,#1
    mov w1,#0x400000
    bl _calloc
    mov x20,x0
    mov w1,#2048
    mov w2,#2048
    mov w3,#8
    mov w4,#2048
    mov x5,#0
    mov w6,#7
    bl _CGBitmapContextCreate
    mov x21,x0
    fmov d0,#1
    fmov d1,#1
    bl _CGContextSetGrayFillColor
    cbnz w19,1f
    string "AvenirNext-HeavyItalic"
    b 2f
1:  string "AvenirNext-DemiBold"
2:  dbl d0,46
    mov x1,#0
    bl _CTFontCreateWithName
    mov x22,x0
    mov w23,#32
    sub sp,sp,#64
glyphLoop:
    strh w23,[sp]
    mov x0,x22
    mov x1,sp
    add x2,sp,#8
    mov x3,#1
    bl _CTFontGetGlyphsForCharacters
    mov x0,x22
    mov w1,#0
    add x2,sp,#8
    mov x3,#0
    mov x4,#1
    bl _CTFontGetAdvancesForGlyphs
    fcvt s0,d0
    addr x0,widths
    add x0,x0,x19,lsl #11
    str s0,[x0,x23,lsl #2]
    and w0,w23,#31
    lsl w0,w0,#6
    add w0,w0,#6
    lsr w1,w23,#5
    lsl w1,w1,#6
    mov w2,#2001
    sub w1,w2,w1
    scvtf d0,w0
    scvtf d1,w1
    stp d0,d1,[sp,#16]
    mov x0,x22
    add x1,sp,#8
    add x2,sp,#16
    mov x3,#1
    mov x4,x21
    bl _CTFontDrawGlyphs
    add w23,w23,#1
    cmp w23,#384
    b.lt glyphLoop
    add sp,sp,#64
    mov w0,#3553
    add w1,w19,#1
    bl _glBindTexture
    mov w0,#3553
    mov w1,#0x2801
    mov w2,#0x2601
    bl _glTexParameteri
    mov w0,#3553
    mov w1,#0x2800
    mov w2,#0x2601
    bl _glTexParameteri
    mov w0,#3553
    mov w1,#0
    mov w2,#6406
    mov w3,#2048
    mov w4,#2048
    mov w5,#0
    mov w6,#6406
    mov w7,#5121
    str x20,[sp,#-16]!
    bl _glTexImage2D
    add sp,sp,#16
    mov x0,x22
    bl _CFRelease
    mov x0,x21
    bl _CGContextRelease
    mov x0,x20
    bl _free
    add w19,w19,#1
    cmp w19,#2
    b.lt fontLoop
    unframe
.macro glyphCorner du,dv
    fmov s0,s11
    fmov s1,s12
    .if \du
    fadd s0,s0,s13
    .endif
    .if \dv
    fadd s1,s1,s13
    .endif
    bl _glTexCoord2f
    fmov s0,s8
    fmov s1,s9
    .if \du
    fadd s0,s0,s14
    .endif
    .if \dv
    fadd s1,s1,s14
    .endif
    bl _glVertex2f
.endm
label:
    frame
    mov x19,x0
    mov w20,w1
    fmov s8,s0
    fmov s9,s1
    fl s3,46
    fdiv s10,s2,s3
    fl s3,64
    fmul s14,s10,s3
    fl s13,0.03125
    addr x21,widths
    add x21,x21,x20,lsl #11
    enable 3553
    mov w0,#3553
    add w1,w20,#1
    bl _glBindTexture
    begin 7
nextGlyph:
    ldrb w0,[x19],#1
    cbz w0,textDone
    tbz w0,#7,1f
    and w0,w0,#31
    ldrb w1,[x19],#1
    and w1,w1,#63
    add w0,w1,w0,lsl #6
    cmp w0,#384
    b.hs nextGlyph
1:  ldr s15,[x21,x0,lsl #2]
    and w1,w0,#31
    lsr w0,w0,#5
    scvtf s11,w1
    scvtf s12,w0
    fmul s11,s11,s13
    fmul s12,s12,s13
    glyphCorner 0,0
    glyphCorner 1,0
    glyphCorner 1,1
    glyphCorner 0,1
    fmadd s8,s15,s10,s8
    b nextGlyph
textDone:
    bl _glEnd
    disable 3553
    unframe
.macro txt x,y,size,c,font,text
    tint \c
    literal x0,"\text"
    mov w1,#\font
    xyz \x,\y,\size
    bl label
.endm
.macro show x,y,size,c,font
    tint \c
    addr x0,buffer
    mov w1,#\font
    xyz \x,\y,\size
    bl label
.endm
.macro fmt pattern
    addr x0,buffer
    mov w1,#256
    literal x2,"\pattern"
    bl _snprintf
.endm
.macro rect c,x,y,r,b
    tint \c
    fl s0,\x
    fl s1,\y
    fl s2,\r
    fl s3,\b
    bl _glRectf
.endm
.macro slant c,x,y,r,b
    tint \c
    begin 7
    fl s0,\x
    fl s1,\y
    fmov s2,#15
    fadd s0,s0,s2
    bl _glVertex2f
    fl s0,\r
    fl s1,\y
    fmov s2,#15
    fadd s0,s0,s2
    bl _glVertex2f
    fl s0,\r
    fl s1,\b
    bl _glVertex2f
    fl s0,\x
    fl s1,\b
    bl _glVertex2f
    bl _glEnd
.endm
.macro shade alpha
    mov w0,#19
    mov w1,#14
    mov w2,#48
    mov w3,#\alpha
    bl _glColor4ub
    fl s0,0
    fl s1,0
    fl s2,1280
    fl s3,720
    bl _glRectf
.endm
stats:
    enter
    bl _CACurrentMediaTime
    load d1,lastTime
    fsub d2,d0,d1
    load w0,frames
    add w0,w0,#1
    save w0,frames
    dbl d3,0.5
    fcmp d2,d3
    b.lt 1f
    save d0,lastTime
    save wzr,frames
    scvtf d1,w0
    fdiv d1,d1,d2
    fcvtnu w0,d1
    save w0,fps
    dbl d2,10000
    fdiv d1,d2,d1
    fcvtnu w0,d1
    save w0,ms10
1:  load w0,hideStats
    cbnz w0,4f
    slant 0x151637,1020,16,1250,49
    sub sp,sp,#32
    load w0,fps
    load w1,ms10
    mov w2,#10
    udiv w3,w1,w2
    msub w1,w3,w2,w1
    stp x0,x3,[sp]
    str x1,[sp,#16]
    load w0,sync
    cbz w0,2f
    fmt "%u FPS    %u.%u ms    SYNC"
    b 3f
2:  fmt "%u FPS    %u.%u ms    FREE"
3:  add sp,sp,#32
    show 1041,19,17,0x83ffdc,1
4:  leave
garageUI:
    frame
    slant 0x201842,53,58,279,91
    txt 76,60,19,0x6dffe2,0,"ASS GAME   /   01"
    txt 49,94,105,0x291948,0,"PALM"
    txt 46,86,105,0xffefd0,0,"PALM"
    txt 42,182,117,0x281644,0,"PANIC"
    txt 39,173,117,0xffce46,0,"PANIC"
    slant 0xee3269,53,311,394,347
    txt 72,312,22,0xfff8de,0,"ZATOKA PARAGONU"
    txt 57,389,21,0xffffff,1,"Burmistrz flaming odholował słońce."
    txt 57,419,21,0xffffff,1,"Wygraj trzy okrążenia i odbierz je"
    txt 57,449,21,0xffffff,1,"z parkingu przed poniedziałkiem."
    slant 0x171632,49,506,803,626
    slant 0x46fada,49,506,57,626
    load w19,car
    cbnz w19,1f
    txt 86,517,35,0xfff4dd,0,"VOLVO V70 P3"
    txt 402,530,18,0x62f9da,1,"2009   /   01"
    txt 87,566,19,0xf3daff,1,"Rodzinne kombi. W bagażniku mieszczą się dwa rozwody."
    b 3f
1:  cmp w19,#2
    b.eq 2f
    txt 86,517,35,0xfff4dd,0,"CHILI GT"
    txt 402,530,18,0x62f9da,1,"1991   /   02"
    txt 87,566,19,0xf3daff,1,"Najszybsze na prostej. Zakręty w pakiecie premium."
    b 3f
2:  txt 86,517,35,0xfff4dd,0,"HOT DOG BUS"
    txt 402,530,18,0x62f9da,1,"1977   /   03"
    txt 87,566,19,0xf3daff,1,"Startuje jak rakieta. Pachnie stacją benzynową."
3:  txt 651,519,27,0xffce46,0,"<   A  D   >"
    slant 0xffc937,854,531,1202,610
    txt 888,541,40,0x27193e,0,"START"
    txt 1069,556,19,0x27193e,1,"ENTER  >"
    rect 0x171632,0,657,1280,720
    txt 51,674,18,0xffffff,1,"W S   gaz / hamulec       A D   skręt       SPACJA   drift       E   bonus       H   gęś       P   pauza       M   audio       F   FPS       V   sync"
    unframe

raceUI:
    frame
    bl minimap
    sub sp,sp,#32
    slant 0x19173a,27,24,227,97
    load w0,rank
    str x0,[sp]
    fmt "%d/6"
    show 49,27,44,0xffd24b,0
    txt 140,49,16,0x93ffe3,1,"POZ."
    slant 0xef3879,25,103,220,137
    load s0,distance
    fcvtzu w0,s0
    lsr w0,w0,#9
    add w0,w0,#1
    mov w1,#3
    cmp w0,w1
    csel w0,w0,w1,lt
    str x0,[sp]
    fmt "OKR.   %d  /  3"
    show 50,104,21,0xfff9d8,0
    load s0,raceTime
    fl s1,100
    fmul s0,s0,s1
    fcvtzu w0,s0
    mov w1,#100
    udiv w2,w0,w1
    msub w0,w2,w1,w0
    mov w1,#60
    udiv w3,w2,w1
    msub w2,w3,w1,w2
    stp x3,x2,[sp]
    str x0,[sp,#16]
    fmt "%02u:%02u.%02u"
    slant 0x19173a,540,24,729,66
    show 559,25,27,0xffffff,0
    slant 0x19173a,992,600,1234,680
    load s0,speed
    fl s1,8.5
    fmul s0,s0,s1
    fcvtnu w0,s0
    str x0,[sp]
    fmt "%03u"
    show 1013,600,54,0xffffff,0
    txt 1153,630,19,0x5dfcdc,0,"KM/H"
    slant 0x19173a,35,612,312,680
    load w0,item
    cmp w0,#1
    b.eq 1f
    cmp w0,#2
    b.eq 2f
    cmp w0,#3
    b.eq 3f
    txt 57,633,19,0xcac5e0,1,"?    ZBIERZ SKRZYNKĘ"
    b 4f
1:  txt 55,628,24,0xffdb51,0,"E    TURBO"
    b 4f
2:  txt 55,628,24,0xffdb51,0,"E    STADO GĘSI"
    b 4f
3:  txt 55,628,24,0xffdb51,0,"E    IMMUNITET"
4:  load s0,hornTime
    fcmp s0,#0.0
    b.gt 5f
    slant 0xffcf45,46,572,228,604
    txt 65,573,19,0x241d41,0,"H    GĘŚ GOTOWA"
5:  load s0,drift
    fcmp s0,#0.0
    b.le 6f
    rect 0x1e1a3b,493,647,787,661
    tint 0x50ffe1
    load s2,drift
    fl s1,1.25
    fmin s2,s2,s1
    fl s3,235
    fl s0,493
    fmadd s2,s2,s3,s0
    fl s1,647
    fl s3,661
    bl _glRectf
    txt 586,602,28,0xffeb78,0,"DRIFT"
6:  load s0,shield
    fcmp s0,#0.0
    b.le 7f
    slant 0x44f9d2,1004,555,1232,590
    txt 1029,556,21,0x231942,0,"IMMUNITET"
7:  load s0,noticeTime
    fcmp s0,#0.0
    b.le noNotice
    slant 0x27163e,444,103,826,150
    load w0,notice
    cmp w0,#1
    b.ne 8f
    txt 505,105,27,0xffde55,0,"TURBO Z RYBY!"
    b noNotice
8:  cmp w0,#2
    b.ne 9f
    txt 487,105,27,0x6fffdb,0,"MAM ZNAJOMOŚCI"
    b noNotice
9:  cmp w0,#3
    b.ne 10f
    txt 508,105,27,0xffcf49,0,"GĘŚ NA DRODZE!"
    b noNotice
10: cmp w0,#4
    b.ne 11f
    txt 510,105,27,0xffcf49,0,"DRIFT  +  TURBO"
    b noNotice
11: cmp w0,#5
    b.ne 12f
    txt 492,105,27,0xffce4c,0,"BONUS!   UŻYJ  [E]"
    b noNotice
12: cmp w0,#6
    b.ne 13f
    txt 504,105,27,0xffcf49,0,"LOT DO RADOMIA"
    b noNotice
13: cmp w0,#8
    b.ne hitCone
    txt 470,105,26,0xffcf49,0,"MANDAT OD FLAMINGA"
    b noNotice
hitCone:
    txt 473,105,27,0xffcf49,0,"PACHOŁEK  1  :  0  TY"
noNotice:
    load s0,distance
    fl s1,1183
    fcmp s0,s1
    b.lt beforeCount
    fl s1,1214
    fcmp s0,s1
    b.gt beforeCount
    load s0,flee
    fcmp s0,#0.0
    b.gt beforeCount
    slant 0xdc2667,430,171,835,217
    txt 461,172,26,0xfffedd,0,"BURMISTRZ!   TRĄB  [H]"
beforeCount:
    load s0,countdown
    fcmp s0,#0.0
    b.le 14f
    fcvtpu w0,s0
    str x0,[sp]
    fmt "%u"
    slant 0x221743,564,177,699,315
    show 592,168,113,0xffda49,0
14: load w0,mode
    cmp w0,#2
    b.eq pausedUI
    cmp w0,#3
    b.ne uiDone
    shade 173
    load w0,rank
    cmp w0,#1
    b.ne second
    txt 257,202,67,0xffd247,0,"SŁOŃCE ODEBRANE!"
    txt 314,320,26,0xffffff,1,"Flaming przyznał Ci zwrot kaucji w krewetkach."
    b results
second:
    txt 303,203,65,0xffcf4f,0,"KONIEC WYŚCIGU"
    txt 280,319,25,0xffffff,1,"Flaming zamknął okienko. Zapraszamy po weekendzie."
results:
    load w0,rank
    str x0,[sp]
    fmt "MIEJSCE    %u / 6"
    show 468,382,39,0x70ffe4,0
    b hints
pausedUI:
    shade 170
    txt 474,231,87,0xffd854,0,"PAUZA"
    txt 430,360,27,0xffffff,1,"P   wznów        ESC   garaż"
hints:
    slant 0x251940,395,470,877,527
    txt 426,483,22,0xfffae7,0,"R    JESZCZE RAZ         Q    WYJDŹ"
    load w0,mode
    cmp w0,#3
    b.ne uiDone
    txt 542,551,21,0xfffae7,0,"ENTER    GARAŻ"
uiDone:
    add sp,sp,#32
    unframe

// Orthographic projection of the same centerline used by the race.
mapPoint:
    fcvtzu w0,s0
    and w0,w0,#511
    addr x1,road
    add x1,x1,x0,lsl #5
    ldr s0,[x1]
    ldr s1,[x1,#8]
    fl s2,0.36
    fl s3,1150
    fl s4,159
    fmadd s0,s0,s2,s3
    fmadd s1,s1,s2,s4
    b _glVertex2f
minimap:
    frame
    enable 0xb10
    fl s0,7
    bl _glPointSize
    begin 0
    tint 0x242042
    mov w19,#0
1:  scvtf s0,w19
    bl mapPoint
    add w19,w19,#2
    cmp w19,#512
    b.lt 1b
    bl _glEnd
    fl s0,2.4
    bl _glPointSize
    begin 0
    tint 0xfff0cf
    mov w19,#0
2:  scvtf s0,w19
    bl mapPoint
    add w19,w19,#1
    cmp w19,#512
    b.lt 2b
    bl _glEnd
    fl s0,8
    bl _glPointSize
    begin 0
    tint 0xf7377b
    addr x19,bots
    mov w20,#5
3:  ldr s0,[x19],#16
    bl mapPoint
    subs w20,w20,#1
    b.ne 3b
    bl _glEnd
    fl s0,15
    bl _glPointSize
    begin 0
    tint 0x171632
    load s0,distance
    bl mapPoint
    bl _glEnd
    fl s0,10
    bl _glPointSize
    begin 0
    tint 0x50ffdf
    load s0,distance
    bl mapPoint
    bl _glEnd
    disable 0xb10
    unframe
