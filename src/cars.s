// Static display lists. Car nose points down local -Z.
.macro box c,x,y,z,w,h,d
    tint \c
    block \x,\y,\z,\w,\h,\d
.endm
.macro block x,y,z,w,h,d
    bl _glPushMatrix
    tr \x,\y,\z
    scale \w,\h,\d
    mov w0,#1
    bl _glCallList
    bl _glPopMatrix
.endm
.macro list n
    mov w0,#\n
    mov w1,#0x1300
    bl _glNewList
.endm
.macro drawList n
    mov w0,#\n
    bl _glCallList
.endm
.macro normal a,b,c
    xyz \a,\b,\c
    bl _glNormal3f
.endm
.macro quad a,b,c,d,e,f,g,h,i,j,k,l
    vertex \a,\b,\c
    vertex \d,\e,\f
    vertex \g,\h,\i
    vertex \j,\k,\l
.endm
.macro disk radius
    load x0,quadric
    fmov d0,xzr
    dbl d1,\radius
    mov w1,#24
    mov w2,#1
    bl _gluDisk
.endm
.macro tube r1,r2,len
    load x0,quadric
    dbl d0,\r1
    dbl d1,\r2
    dbl d2,\len
    mov w1,#20
    mov w2,#1
    bl _gluCylinder
.endm
.macro orb c,x,y,z,w,h,d
    tint \c
    bl _glPushMatrix
    tr \x,\y,\z
    scale \w,\h,\d
    drawList 2
    bl _glPopMatrix
.endm
.bss
.p2align 3
quadric: .space 8
.text
primitives:
    enter
    bl _gluNewQuadric
    save x0,quadric
    list 1
    begin 7
    normal 0,1,0
    quad -0.5,0.5,-0.5, -0.5,0.5,0.5, 0.5,0.5,0.5, 0.5,0.5,-0.5
    normal 0,-1,0
    quad -0.5,-0.5,-0.5, 0.5,-0.5,-0.5, 0.5,-0.5,0.5, -0.5,-0.5,0.5
    normal 1,0,0
    quad 0.5,-0.5,-0.5, 0.5,0.5,-0.5, 0.5,0.5,0.5, 0.5,-0.5,0.5
    normal -1,0,0
    quad -0.5,-0.5,-0.5, -0.5,-0.5,0.5, -0.5,0.5,0.5, -0.5,0.5,-0.5
    normal 0,0,1
    quad -0.5,-0.5,0.5, 0.5,-0.5,0.5, 0.5,0.5,0.5, -0.5,0.5,0.5
    normal 0,0,-1
    quad -0.5,-0.5,-0.5, -0.5,0.5,-0.5, 0.5,0.5,-0.5, 0.5,-0.5,-0.5
    bl _glEnd
    bl _glEndList
    list 2
    load x0,quadric
    fmov d0,#1
    mov w1,#12
    mov w2,#9
    bl _gluSphere
    bl _glEndList
    list 3
    bl _glPushMatrix
    rot 90,0,1,0
    tint 0x171831
    disk 0.39
    tube 0.39,0.39,0.29
    tr 0,0,0.29
    disk 0.39
    tint 0x303451
    tr 0,0,0.006
    disk 0.302
    tint 0xc6dbef
    tr 0,0,0.004
    disk 0.254
    tint 0x15243d
    tr 0,0,0.004
    disk 0.214
    .rept 5
    rot 72,0,0,1
    box 0xe7f7ff,0,0.123,0.01,0.068,0.245,0.035
    .endr
    tint 0x435177
    tr 0,0,0.03
    disk 0.081
    bl _glPopMatrix
    bl _glEndList
    leave

// Sloping cabin, width narrows towards the roof.
.macro cabin front,rear,roofFront,roofRear,top
    tint 0x193454
    begin 7
    normal 0,0.5,-1
    quad -0.94,1.02,\front, 0.94,1.02,\front, 0.79,\top,\roofFront, -0.79,\top,\roofFront
    normal 0,0.45,1
    quad -0.94,1.02,\rear, 0.94,1.02,\rear, 0.79,\top,\roofRear, -0.79,\top,\roofRear
    tint 0x275075
    normal 1,0.23,0
    quad 0.94,1.02,\front, 0.94,1.02,\rear, 0.79,\top,\roofRear, 0.79,\top,\roofFront
    normal -1,0.23,0
    quad -0.94,1.02,\front, -0.94,1.02,\rear, -0.79,\top,\roofRear, -0.79,\top,\roofFront
    bl _glEnd
.endm
.macro body paint,accent
    // flared sills and tapered bumpers
    box 0x18223d,0,0.395,0,2.01,0.24,4.52
    box \paint,0,0.70,0,2.08,0.58,4.58
    box \paint,0,0.77,0,1.89,0.53,4.79
    box \paint,0,0.965,-0.03,1.99,0.19,4.55
    box \accent,0,1.063,-1.92,1.84,0.04,0.76
    box 0x192139,0,0.46,-2.36,1.87,0.16,0.11
    box 0x12162b,0,0.797,-2.409,0.82,0.31,0.04
    box 0xc8ddec,0,0.965,-2.429,0.83,0.032,0.018
    box 0x14203b,0,0.408,2.32,1.93,0.22,0.14
    box 0xc5d5e0,0,0.52,2.399,1.9,0.035,0.07
    box 0x222944,0,0.741,2.403,0.702,0.213,0.025
    box 0xfff1b3,0,0.74,2.42,0.63,0.163,0.019
    box 0x265df1,-0.286,0.74,2.432,0.056,0.16,0.01
    box 0x1e2844,0.024,0.74,2.433,0.41,0.046,0.012
    .rept 2
    bl _glPushMatrix
    tr 0.855,0.393,1.51
    drawList 3
    tr 0,0,-3.02
    drawList 3
    bl _glPopMatrix
    box 0x1c2440,1.045,0.502,0,0.047,0.135,2.12
    box \accent,1.047,0.954,0,0.022,0.038,4.43
    box 0x1d2541,1.05,1.105,-1.055,0.26,0.054,0.11
    box \paint,1.176,1.16,-1.05,0.247,0.16,0.205
    box 0xafcce5,1.177,1.157,-0.939,0.196,0.112,0.026
    box 0xfaffd9,0.692,0.866,-2.413,0.487,0.18,0.057
    box 0xff994d,0.932,0.859,-2.403,0.073,0.182,0.048
    box 0xb5c4db,0.73,0.344,2.405,0.206,0.104,0.14
    box 0x131936,0.73,0.344,2.481,0.16,0.075,0.02
    scale -1,1,1
    .endr
.endm
.macro wagon paint,accent
    body \paint,\accent
    cabin -1.60,2.285,-0.823,2.009,1.756
    box \paint,0,1.776,0.596,1.646,0.109,2.96
    box \accent,0,1.851,0.59,1.562,0.046,2.79
    box \paint,0,1.78,2.059,1.67,0.109,0.277
    box 0xff173e,0,1.753,2.205,0.642,0.057,0.024
    box 0x111730,0,1.064,2.292,1.47,0.07,0.06
    box 0x111730,0.185,1.13,2.264,0.72,0.036,0.054
    box 0xd7e9ef,0,0.891,2.41,1.35,0.036,0.025
    .rept 2
    box 0x101a32,0.682,1.912,0.57,0.074,0.09,2.68
    box 0xc9dce6,0.682,1.96,0.57,0.06,0.031,2.62
    box 0x18203e,0.682,1.86,-0.61,0.078,0.115,0.186
    box 0x18203e,0.682,1.86,1.732,0.078,0.115,0.18
    box 0x121e3a,0.876,1.374,-0.02,0.15,0.713,0.151
    box 0x121e3a,0.876,1.374,1.142,0.15,0.713,0.13
    box 0xc4e4ed,1.054,0.872,-0.19,0.032,0.062,0.239
    box 0xc4e4ed,1.054,0.872,0.98,0.032,0.062,0.239
    bl _glPushMatrix
    tr 0.861,1.39,2.131
    rot -21,1,0,0
    rot 10,0,0,1
    box \paint,0,0,0,0.203,0.781,0.239
    box 0xe0073b,0,0,0.121,0.152,0.76,0.071
    box 0xff673a,0.01,0,0.166,0.055,0.70,0.012
    bl _glPopMatrix
    box 0x9e1232,0.836,0.92,2.392,0.309,0.362,0.082
    box 0xff2246,0.836,0.928,2.442,0.252,0.295,0.041
    box 0xffead5,0.836,0.97,2.47,0.231,0.057,0.015
    scale -1,1,1
    .endr
    bl _glPushMatrix
    tr 0,0.81,-2.44
    rot -22,0,0,1
    box 0xf0fbff,0,0,0,0.83,0.043,0.03
    tint 0x606e86
    disk 0.12
    bl _glPopMatrix
.endm
.macro coupe paint,accent
    body \paint,\accent
    cabin -1.47,1.69,-0.56,0.65,1.57
    box \paint,0,1.581,0.043,1.612,0.079,1.276
    box \accent,0,1.077,1.979,1.87,0.092,0.617
    box 0x202442,0,0.905,2.412,1.914,0.26,0.066
    box 0xff174b,0,0.905,2.452,1.781,0.086,0.032
    box 0x242a48,0,1.387,2.101,2.34,0.111,0.388
    .rept 2
    box 0x212640,0.679,1.229,2.08,0.067,0.302,0.171
    box \paint,1.126,1.393,2.101,0.069,0.25,0.473
    box 0x151b37,0.875,1.294,0.353,0.113,0.573,0.105
    box 0xfffbdf,0.262,1.632,0.04,0.21,0.021,1.27
    box 0xfffbdf,0.262,1.09,-1.924,0.21,0.021,0.78
    scale -1,1,1
    .endr
.endm
.macro van paint,accent
    body \paint,\accent
    cabin -2.265,2.301,-1.894,2.206,1.984
    box \accent,0,2.027,0.15,1.745,0.171,4.271
    box \paint,0,1.424,2.286,1.73,0.77,0.142
    box 0x203757,0,1.562,2.364,1.526,0.481,0.041
    box \accent,0,1.127,2.389,1.79,0.154,0.073
    box \accent,0,1.52,0.532,1.83,0.951,2.948
    .rept 2
    box 0xff3151,0.855,0.797,2.41,0.185,0.501,0.091
    box 0x17375c,0.929,1.524,0.435,0.073,0.599,2.336
    box \accent,0.957,1.535,0.364,0.071,0.651,0.107
    scale -1,1,1
    .endr
    orb 0xffdc4f,0,2.362,0,0.331,0.341,0.852
    orb 0xe85332,0,2.517,0,0.196,0.199,1.11
    box 0xffe238,0,2.697,0,0.06,0.067,1.731
.endm
makeCars:
    enter
    list 10
    wagon 0x39c5d8,0x9bfbfa
    bl _glEndList
    list 11
    coupe 0xff4754,0xff894c
    bl _glEndList
    list 12
    van 0xffb52c,0xfff0cc
    bl _glEndList
    list 13
    coupe 0xab54ff,0xff91dd
    bl _glEndList
    list 14
    wagon 0x86c728,0xdafb77
    bl _glEndList
    list 15
    van 0xff62ac,0xffcfec
    bl _glEndList
    leave
