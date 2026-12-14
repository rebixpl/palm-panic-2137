// Track ribbons use shared endpoints so the crests stay watertight.
.macro edge off,idx,height
    scvtf s0,\idx
    fl s1,\off
    bl sample
    fl s3,\height
    fadd s1,s1,s3
    bl _glVertex3f
.endm
.macro band l,r,h
    edge \l,w19,\h
    edge \r,w19,\h
    edge \r,w20,\h
    edge \l,w20,\h
.endm
.macro stripe c,l,r,h
    tint \c
    band \l,\r,\h
.endm
.macro anchor offset
    bl _glPushMatrix
    scvtf s0,w19
    fl s1,\offset
    bl place
.endm
palmTree:
    enter
    list 4
    bl _glPushMatrix
    rot -7,0,0,1
    tint 0x9c5156
    bl _glPushMatrix
    rot -90,1,0,0
    tube 0.26,0.139,5.83
    bl _glPopMatrix
    tr 0,5.77,0
    .rept 4
    rot 47,0,1,0
    tint 0x20bb86
    begin 4
    normal 0,1,0
    vertex 0,0,0
    vertex 1.77,0.77,-0.61
    vertex 1.66,1.08,0
    vertex 0,0,0
    vertex 1.66,1.08,0
    vertex 1.77,0.77,0.61
    vertex 1.77,0.77,0.61
    vertex 1.66,1.08,0
    vertex 3.42,-0.52,0
    vertex 1.77,0.77,-0.61
    vertex 1.66,1.08,0
    vertex 3.42,-0.52,0
    bl _glEnd
    rot 43,0,1,0
    tint 0x087978
    begin 4
    normal 0,1,0
    vertex 0,0,0
    vertex 1.72,0.23,-0.66
    vertex 1.72,0.23,0.66
    vertex 1.72,0.23,-0.66
    vertex 1.72,0.23,0.66
    vertex 3.19,-1.23,0
    bl _glEnd
    .endr
    orb 0xa44639,0.31,-0.057,0.22,0.31,0.34,0.31
    orb 0xd17c42,-0.17,-0.18,0.223,0.298,0.328,0.298
    bl _glPopMatrix
    bl _glEndList
    list 5
    orb 0xff508f,0,0,0,1.63,0.865,0.986
    orb 0xff85ad,-0.331,0.121,0.67,1.32,0.628,0.47
    orb 0xff679d,1.2,0.93,0,0.31,1.36,0.32
    orb 0xff629a,1.46,2.211,0,0.62,0.55,0.529
    orb 0xffae36,2.041,2.104,0,0.529,0.232,0.295
    orb 0x232142,2.43,1.971,0,0.204,0.23,0.25
    box 0x25183f,1.516,2.293,0,0.66,0.233,1.091
    box 0x26193e,1.859,2.304,0,0.24,0.112,0.962
    box 0xf9954c,0.46,-1.67,0,0.112,2.21,0.112
    box 0xf9954c,-0.46,-1.67,0,0.112,2.21,0.112
    bl _glEndList
    leave

makeWorld:
    frame
    bl palmTree
    list 6
    disable 0xb50
    begin 7
    tint 0x37b5be
    quad -590,0,-590,590,0,-590,590,0,590,-590,0,590
    bl _glEnd
    mov w19,#0
roadLoop:
    add w20,w19,#1
    begin 7
    tint 0x45415e
    band -9.5,9.5,0
    stripe 0x57516b,-7.92,7.92,0.018
    stripe 0xffecd4,-7.89,-7.72,0.04
    stripe 0xffecd4,7.72,7.89,0.04
    tst w19,#2
    b.ne 1f
    stripe 0xaca1ad,-2.671,-2.541,0.045
    stripe 0xaca1ad,2.541,2.671,0.045
1:  tst w19,#1
    b.eq 2f
    tint 0xff4178
    b 3f
2:  tint 0xffedc4
3:  band -8.67,-7.94,0.05
    band 7.94,8.67,0.05
    stripe 0x2debd9,8.62,9.42,0.71
    stripe 0x2debd9,-9.42,-8.62,0.71
    tint 0x403361
    edge -8.62,w19,0
    edge -8.62,w19,0.71
    edge -8.62,w20,0.71
    edge -8.62,w20,0
    edge 8.62,w19,0
    edge 8.62,w19,0.71
    edge 8.62,w20,0.71
    edge 8.62,w20,0
    tint 0x534273
    edge -9.42,w19,-0.93
    edge -9.42,w19,0.71
    edge -9.42,w20,0.71
    edge -9.42,w20,-0.93
    edge 9.42,w19,-0.93
    edge 9.42,w19,0.71
    edge 9.42,w20,0.71
    edge 9.42,w20,-0.93
    bl _glEnd
    tst w19,#7
    b.ne nextRoad
    anchor 0
    box 0x68557b,0,-9,0,3.8,17.92,2.4
    box 0xffce65,8.52,0.42,0,0.37,0.35,1.51
    box 0xffce65,-8.52,0.42,0,0.37,0.35,1.51
    bl _glPopMatrix
nextRoad:
    mov w19,w20
    cmp w19,#512
    b.lt roadLoop
    enable 0xb50
    mov w19,#0
props:
    anchor -11
    box 0xffb785,0,-9,0,4.2,17.87,4.2
    drawList 4
    bl _glPopMatrix
    tst w19,#16
    b.ne 1f
    anchor 11
    box 0xffb785,0,-9,0,4.2,17.87,4.2
    rot 171,0,1,0
    scale 1.32,1.32,1.32
    drawList 4
    bl _glPopMatrix
    b 2f
1:  anchor 9
    box 0x292651,0,2.61,0,0.161,5.42,0.161
    box 0x292651,-0.656,5.27,0,1.46,0.177,0.29
    box 0xfffab3,-0.87,5.16,0,1.12,0.086,0.31
    bl _glPopMatrix
2:  tst w19,#63
    b.ne 3f
    anchor 17
    tr 0,5,0
    rot 148,0,1,0
    scale 2,2,2
    drawList 5
    bl _glPopMatrix
3:  add w19,w19,#16
    cmp w19,#512
    b.lt props
    // Art deco towers in a broken ring, with lit horizontal balconies.
    mov w19,#0
towers:
    anchor 0
    mov w0,#73
    mul w0,w0,w19
    and w1,w0,#63
    and w2,w0,#31
    scvtf s0,w1
    fl s1,47
    fadd s0,s0,s1
    tbz w19,#2,4f
    fneg s0,s0
4:  fl s1,-16
    fmov s2,wzr
    bl _glTranslatef
    mov w0,#13
    mul w0,w0,w19
    and w0,w0,#31
    scvtf s1,w0
    fmov s0,#16
    fadd s1,s1,s0
    fl s2,1.23
    fmul s1,s2,s1
    fmov s2,#14
    bl _glScalef
    tint 0x66649d
    tbz w19,#3,5f
    tint 0xbe7395
5:  block 0,0.5,0,1,1,1
    box 0x303b6e,0,1.043,0,0.73,0.1,0.791
    box 0xffc092,0,1.108,0,0.76,0.036,0.82
    tr 0,0.93,0
    .rept 7
    box 0x2b4774,0,0,0,1.028,0.062,1.028
    box 0xffd69a,0,0.03,0,1.034,0.012,1.034
    tr 0,-0.093,0
    .endr
    bl _glPopMatrix
    add w19,w19,#7
    cmp w19,#512
    b.lt towers
    // Starting gantry.
    mov w19,#0
    anchor 0
    box 0x271f4a,-8.32,3.72,0,0.68,7.44,0.79
    box 0x271f4a,8.32,3.72,0,0.68,7.44,0.79
    box 0xfd447f,0,7.25,0,17.35,1.07,0.82
    box 0xffdf62,0,7.897,0,17.53,0.21,0.94
    tr -7.5,0,0
    .rept 8
    box 0x25183e,0,6.45,0,1,0.59,0.43
    box 0xfff9df,1,6.45,0,1,0.59,0.43
    box 0xfff9df,0,0.081,0,1,0.048,1
    box 0x211c36,1,0.081,0,1,0.048,1
    box 0x211c36,0,0.081,1,1,0.048,1
    box 0xfff9df,1,0.081,1,1,0.048,1
    tr 2,0,0
    .endr
    bl _glPopMatrix
    bl _glEndList
    list 7
    box 0xffb332,0,0,0,1.26,1.26,1.26
    .rept 4
    rot 90,0,1,0
    box 0xff4589,0,0,0.63,1.102,1.102,0.05
    box 0xfffdec,0,0.354,0.67,0.48,0.139,0.04
    box 0xfffdec,0.197,0.186,0.67,0.137,0.278,0.04
    box 0xfffdec,0.067,0.063,0.67,0.29,0.134,0.04
    box 0xfffdec,-0.028,-0.074,0.67,0.148,0.21,0.04
    box 0xfffdec,-0.028,-0.346,0.67,0.148,0.14,0.04
    .endr
    bl _glEndList
    list 8
    box 0x0ddbc6,0,0.133,0,3.77,0.111,5
    tr 0,0,-1.32
    .rept 3
    bl _glPushMatrix
    rot 27,0,1,0
    box 0xffffb2,-0.664,0.225,0,1.63,0.08,0.458
    rot -54,0,1,0
    box 0xffffb2,0.664,0.225,0,1.63,0.08,0.458
    bl _glPopMatrix
    tr 0,0,1.31
    .endr
    bl _glEndList
    list 9
    box 0x2c2641,0,0.148,0,1.32,0.148,1.32
    rot -90,1,0,0
    tint 0xff5424
    tube 0.61,0.098,1.61
    tr 0,0,0.712
    tint 0xfff8d7
    tube 0.409,0.311,0.31
    bl _glEndList
    unframe
