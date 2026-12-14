.data
.p2align 4
lit: .float -0.42,0.87,0.57,0
diffuse: .float 0.62,0.55,0.48,1
ambient: .float 0.53,0.53,0.61,1
mist: .float 0.985,0.576,0.627,1
backing: .long 0
.text
viewport:
    frame
    load x0,window
    msg contentView
    sel convertRectToBacking:
    fmov d0,xzr
    fmov d1,xzr
    dbl d2,1280
    dbl d3,720
    bl _objc_msgSend
    fcvtzu w19,d2
    fcvtzu w20,d3
    load w0,testing
    cbz w0,1f
    mov w19,#1280
    mov w20,#720
1:  load w0,backing
    cmp w0,w19
    b.eq 2f
    save w19,backing
    load x0,context
    msg update
    mov w0,#0
    mov w1,#0
    mov w2,w19
    mov w3,w20
    bl _glViewport
2:  unframe
initGame:
    enter
    bl viewport
    enable 0x0ba1
    enable 0x4000
    enable 0x0b57
    enable 0x0be2
    mov w0,#770
    mov w1,#771
    bl _glBlendFunc
    mov w0,#0xb53
    addr x1,ambient
    bl _glLightModelfv
    mov w0,#0x4000
    mov w1,#0x1201
    addr x2,diffuse
    bl _glLightfv
    mov w0,#0x4000
    mov w1,#0x1203
    addr x2,lit
    bl _glLightfv
    mov w0,#0xb66
    addr x1,mist
    bl _glFogfv
    mov w0,#0xb65
    mov w1,#0x2601
    bl _glFogi
    mov w0,#0xb63
    fl s0,33
    bl _glFogf
    mov w0,#0xb64
    fl s0,171
    bl _glFogf
    bl makeRoad
    bl primitives
    bl makeCars
    bl makeWorld
    bl makeSky
    bl fontInit
    bl soundInit
    bl _CACurrentMediaTime
    save d0,lastTime
    leave
ortho:
    enter
    disable 0xb71
    disable 0xb50
    disable 0xb60
    mov w0,#0x1701
    bl _glMatrixMode
    bl _glLoadIdentity
    fmov d0,xzr
    dbl d1,1280
    dbl d2,720
    fmov d3,xzr
    fmov d4,#-1
    fmov d5,#1
    bl _glOrtho
    mov w0,#0x1700
    bl _glMatrixMode
    bl _glLoadIdentity
    leave
.macro gradient y,b,top,bot
    begin 7
    tint \top
    vertex 0,\y,0
    vertex 1280,\y,0
    tint \bot
    vertex 1280,\b,0
    vertex 0,\b,0
    bl _glEnd
.endm
makeSky:
    frame
    list 16
    gradient 0,200,0x443399,0xeb679c
    gradient 200,365,0xeb679c,0xffbc79
    gradient 365,720,0x36bacc,0x194171
    mov w19,#-139
1:  cmp w19,#0
    b.lt 2f
    and w0,w19,#15
    cmp w0,#12
    b.ge 3f
2:  tint 0xffef99
    scvtf s1,w19
    fl s0,19600
    fmsub s0,s1,s1,s0
    fsqrt s0,s0
    fl s2,951
    fadd s4,s2,s0
    fsub s0,s2,s0
    fmov s2,s4
    fl s4,219
    fadd s1,s1,s4
    fmov s3,#1
    fadd s3,s1,s3
    bl _glRectf
3:  add w19,w19,#1
    cmp w19,#140
    b.lt 1b
    bl _glEndList
    list 17
    // Distant waterfront and a few glints across the bay.
    mov w19,#0
4:  mov w0,#79
    mul w0,w0,w19
    and w0,w0,#127
    scvtf s8,w0
    scvtf s9,w19
    fl s0,41
    fmul s9,s9,s0
    fl s0,356
    fsub s8,s0,s8
    tint 0x8e588f
    tbz w19,0,5f
    tint 0x604e8b
5:  fmov s0,s9
    fmov s1,s8
    fl s2,39
    fadd s2,s0,s2
    fl s3,365
    bl _glRectf
    tint 0xfbbb97
    fmov s0,s9
    fmov s1,s8
    fl s2,39
    fadd s2,s0,s2
    fmov s3,#3
    fadd s3,s1,s3
    bl _glRectf
    add w19,w19,#1
    cmp w19,#32
    b.lt 4b
    rect 0xffc991,838,371,1010,373
    rect 0xf9dc94,895,378,1080,381
    rect 0xffb77e,841,385,982,390
    rect 0xd4f7d1,463,384,653,386
    rect 0xb1ffd9,692,399,814,401
    rect 0xfce98b,897,404,1032,407
    rect 0x8af2dc,475,414,701,417
    bl _glEndList
    unframe
render:
    frame
    mov w0,#0x4100
    bl _glClear
    bl ortho
    drawList 16
    load w19,mode
    cbnz w19,1f
    drawList 17
1:  enable 0xb71
    enable 0xb50
    mov w0,#0x1701
    bl _glMatrixMode
    bl _glLoadIdentity
    dbl d0,56
    cbnz w19,2f
    dbl d0,42
    b 3f
2:  load s1,boost
    fcmp s1,#0.0
    b.le 3f
    dbl d0,64
3:  dbl d1,1.777777778
    dbl d2,0.17
    dbl d3,310
    bl _gluPerspective
    mov w0,#0x1700
    bl _glMatrixMode
    bl _glLoadIdentity
    cbnz w19,onTrack
    bl showroom
    bl ortho
    bl garageUI
    b overlay
onTrack:
    bl chase
    enable 0xb60
    drawList 6
    bl objects
    bl mayor
    bl vehicles
    bl ortho
    bl raceUI
overlay:
    bl stats
    unframe
showroom:
    enter
    tr 1.84,-0.83,-8.7
    rot 11,1,0,0
    box 0x3e3761,0,-0.209,0,36,0.383,9.3
    box 0xff5982,0,0.006,-4.52,36,0.043,0.155
    box 0x40fddb,0,0.011,-4.17,36,0.046,0.088
    box 0xffca53,0,0.001,2.4,36,0.054,0.072
    bl _glPushMatrix
    tr 4.186,0,-3.725
    scale 0.83,0.83,0.83
    drawList 4
    bl _glPopMatrix
    bl _glPushMatrix
    tr -4.46,0,-4.135
    rot 162,0,1,0
    scale 0.772,0.772,0.772
    drawList 4
    bl _glPopMatrix
    bl _glPushMatrix
    tr 0,0.055,0
    rot -90,1,0,0
    tint 0xf15586
    disk 3.248
    tr 0,0,0.011
    tint 0x201e41
    disk 3.156
    tr 0,0,0.011
    tint 0x3df8eb
    disk 2.933
    tr 0,0,0.011
    tint 0x464269
    disk 2.883
    bl _glPopMatrix
    tr 0,0.098,0
    load s0,clock
    fl s1,0.46
    fmul s0,s0,s1
    bl _sinf
    fmov s1,#14
    fl s2,-52
    fmadd s0,s0,s1,s2
    fmov s1,wzr
    fmov s2,#1
    fmov s3,wzr
    bl _glRotatef
    bl shadow
    load w0,car
    add w0,w0,#10
    bl _glCallList
    leave
shadow:
    enter
    bl _glPushMatrix
    tr 0,0.083,0
    rot -90,1,0,0
    scale 1.45,2.82,1
    tint 0x25203b
    disk 1
    bl _glPopMatrix
    leave
chase:
    frame
    load s8,distance
    load s9,lane
    fmov s0,s8
    fmov s1,s9
    bl sample
    fmov s10,s0
    fmov s11,s1
    fmov s12,s2
    ldp s13,s14,[x9,#12]
    fl s0,9.65
    fmsub s10,s14,s0,s10
    fmadd s12,s13,s0,s12
    fl s0,4.35
    fadd s11,s11,s0
    load s4,jump
    fmov s5,#0.5
    fmadd s11,s4,s5,s11
    fmov s0,#4
    fadd s0,s0,s8
    fl s1,0.79
    fmul s1,s1,s9
    bl sample
    fcvt d3,s0
    fl s6,0.22
    fadd s1,s1,s6
    fcvt d4,s1
    fcvt d5,s2
    fcvt d0,s10
    fcvt d1,s11
    fcvt d2,s12
    fmov d6,xzr
    fmov d7,#1
    str xzr,[sp,#-16]!
    bl _gluLookAt
    add sp,sp,#16
    unframe
objects:
    frame
    addr x19,gates
    mov w20,#N_GATES
1:  load w0,lastGate
    and w0,w0,#31
    cmp w0,w20
    b.ne drawGate
    ldr s0,[x19,#8]
    fmov s1,#1
    fcmp s0,s1
    b.eq skipObject
drawGate:
    bl _glPushMatrix
    ldp s0,s1,[x19]
    bl place
    ldr s0,[x19,#8]
    fcvtzu w21,s0
    cmp w21,#1
    b.ne 2f
    tr 0,1.261,0
    load s0,clock
    fl s1,98
    fmul s0,s0,s1
    fmov s1,wzr
    fmov s2,#1
    fmov s3,wzr
    bl _glRotatef
    rot 15,0,0,1
    drawList 7
    b 5f
2:  cmp w21,#3
    b.ne 3f
    rot 13,1,0,0
    tr 0,0.5,0
    drawList 8
    b 5f
3:  cmp w21,#4
    b.eq 4f
    drawList 8
    b 5f
4:  drawList 9
5:  bl _glPopMatrix
skipObject:
    add x19,x19,#12
    subs w20,w20,#1
    b.ne 1b
    unframe
vehicles:
    frame
    mov w19,#0
    addr x20,bots
1:  bl _glPushMatrix
    ldp s0,s1,[x20]
    bl place
    bl shadow
    ldr s0,[x20,#8]
    fcmp s0,#0.0
    b.le 2f
    fl s1,720
    fmul s0,s1,s0
    fmov s1,wzr
    fmov s2,#1
    fmov s3,wzr
    bl _glRotatef
2:  add w0,w19,#11
    bl _glCallList
    bl _glPopMatrix
    add x20,x20,#16
    add w19,w19,#1
    cmp w19,#5
    b.lt 1b
    load s0,distance
    load s1,lane
    bl place
    bl shadow
    fmov s0,wzr
    load s1,jump
    fmov s2,wzr
    bl _glTranslatef
    load s0,steer
    fl s1,-8
    load s2,drift
    fcmp s2,#0.0
    b.le 3f
    fl s1,-26
3:  fmul s0,s0,s1
    fmov s1,wzr
    fmov s2,#1
    fmov s3,wzr
    bl _glRotatef
    load w0,car
    add w0,w0,#10
    bl _glCallList
    load s0,boost
    fcmp s0,#0.0
    b.le 4f
    disable 0xb50
    orb 0xff5381,-0.73,0.344,2.95,0.159,0.177,0.58
    orb 0xffdc56,-0.73,0.344,2.82,0.17,0.184,0.44
    orb 0xff5381,0.73,0.344,2.95,0.159,0.177,0.58
    orb 0xffdc56,0.73,0.344,2.82,0.17,0.184,0.44
4:  bl trails
    unframe

// Third lap: the mayor himself blocks the racing line.
mayor:
    load s0,distance
    fl s1,1024
    fcmp s0,s1
    b.lt 2f
    enter
    bl _glPushMatrix
    fl s0,191
    load s1,mayorLane
    bl place
    tr 0,2.77,0
    load s0,flee
    fmov s1,#5
    fmul s1,s1,s0
    fmov s0,wzr
    fmov s2,wzr
    bl _glTranslatef
    load s0,clock
    fl s1,1.8
    fmul s0,s0,s1
    bl _cosf
    fcmp s0,#0.0
    b.ge 1f
    scale -1,1,1
1:  drawList 5
    bl _glPopMatrix
    leave
2:  ret

// Animated particles in vehicle space. Time based, independent of presentation.
trails:
    load s0,drift
    load s1,boost
    fadd s0,s0,s1
    fcmp s0,#0.0
    b.le 4f
    frame
    disable 0xb50
    mov w19,#0
    begin 4
1:  load s0,clock
    fl s1,2.9
    scvtf s2,w19
    fl s3,0.378
    fmul s2,s2,s3
    fmadd s0,s0,s1,s2
    frintm s1,s0
    fsub s8,s0,s1
    fl s1,0.69
    fl s2,0.46
    fmadd s9,s8,s2,s1
    tbz w19,#0,2f
    fneg s9,s9
2:  and w0,w19,#7
    scvtf s10,w0
    fl s1,0.088
    fmul s10,s10,s1
    fmov s1,#0.125
    fmadd s10,s10,s8,s1
    fmov s1,#2
    fl s2,2.36
    fmadd s11,s8,s1,s2
    tint 0x55ffe9
    tbz w19,#1,3f
    tint 0xffc841
3:  fmov s0,s9
    fmov s1,s10
    fmov s2,s11
    bl _glVertex3f
    fl s0,0.068
    fadd s0,s0,s9
    fmov s1,s10
    fmov s2,s11
    bl _glVertex3f
    fmov s0,s9
    fl s1,0.102
    fadd s1,s1,s10
    fl s2,0.38
    fadd s2,s2,s11
    bl _glVertex3f
    add w19,w19,#1
    cmp w19,#24
    b.lt 1b
    bl _glEnd
    unframe
4:  ret
