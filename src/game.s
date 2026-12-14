// Track samples: position, unit vector to the right, yaw, grade, signed turn.
.bss
.p2align 4
road: .space 16384
mode: .space 4 // 0 garage, 1 race, 2 pause, 3 finish
car: .space 4
clock: .space 4
hideStats: .space 4
raceStart:
distance: .space 4
lane: .space 4
speed: .space 4
steer: .space 4
drift: .space 4
boost: .space 4
shield: .space 4
jump: .space 4
vy: .space 4
raceTime: .space 4
countdown: .space 4
item: .space 4
notice: .space 4
noticeTime: .space 4
impact: .space 4
lastGate: .space 4
rank: .space 4
hornTime: .space 4
mayorLane: .space 4
flee: .space 4
// AI entries: distance, lane, stun time, current speed
bots: .space 80
raceEnd:
.data
.p2align 2
tops: .float 20.8,22,20
handling: .float 13,11.8,15.2
accel: .float 8,6.9,10
// sample index, lateral offset, type (1 box, 2 pad, 3 ramp, 4 cone)
gates:
.float 18,0,1, 34,4,2, 48,-2,4, 66,-3,3, 83,2,1
.float 103,0,4, 120,-4,2, 140,3,1, 161,2,4, 178,0,3
.float 201,3,2, 222,-2,1, 240,-4,4, 260,2,3, 276,1,1
.float 295,4,4, 316,-2,2, 339,3,1, 360,-1,4, 377,-3,3
.float 396,3,2, 414,0,1, 436,4,4, 457,-3,1, 478,1,2
.equ N_GATES,25
.text
.macro dt reg
    fl \reg,0.0083333333
.endm
.macro decay var
    load s0,\var
    dt s1
    fsub s0,s0,s1
    fmov s1,wzr
    fmax s0,s0,s1
    save s0,\var
.endm
.macro spec reg,name
    load w15,car
    addr x14,\name
    ldr \reg,[x14,x15,lsl #2]
.endm
makeRoad:
    frame
    addr x19,road
    mov w20,#0
1:  scvtf s0,w20
    fl s1,0.012271846303
    fmul s8,s0,s1
    fmov s0,s8
    bl _cosf
    fmov s9,s0
    fmov s0,s8
    bl _sinf
    fmov s10,s0
    fmov s1,#3
    fmul s0,s8,s1
    bl _sinf
    fmov s13,s0
    fmov s1,#5
    fmul s0,s8,s1
    bl _cosf
    // r(t) = 170 + 31 sin(3t) + 9 cos(5t)
    fl s1,170
    fmov s2,#9
    fmadd s0,s0,s2,s1
    fmov s3,#31
    fmadd s0,s13,s3,s0
    fmul s11,s9,s0
    fnmul s12,s10,s0
    fadd s0,s8,s8
    bl _sinf
    fmov s1,#4
    fmov s2,#9
    fmadd s0,s0,s1,s2
    fmov s1,#3
    fmadd s0,s13,s1,s0
    stp s11,s0,[x19]
    str s12,[x19,#8]
    add x19,x19,#32
    add w20,w20,#1
    cmp w20,#512
    b.lt 1b
    addr x19,road
    mov w20,#0
2:  sub w0,w20,#1
    add w1,w20,#1
    and w0,w0,#511
    and w1,w1,#511
    add x0,x19,x0,lsl #5
    add x1,x19,x1,lsl #5
    add x21,x19,x20,lsl #5
    ldr q0,[x0]
    ldr q1,[x1]
    fsub v2.4s,v1.4s,v0.4s
    fmov s3,s2
    mov s4,v2.s[2]
    mov s5,v2.s[1]
    fmul s6,s3,s3
    fmadd s6,s4,s4,s6
    fsqrt s6,s6
    fneg s4,s4
    fdiv s1,s4,s6
    fdiv s0,s3,s6
    stp s1,s0,[x21,#12]
    fdiv s8,s5,s6
    fneg s0,s0
    bl _atan2f
    fl s1,57.29578
    fmul s0,s0,s1
    fmul s8,s8,s1
    stp s0,s8,[x21,#20]
    add w20,w20,#1
    cmp w20,#512
    b.lt 2b
    mov w20,#0
3:  add w0,w20,#1
    and w0,w0,#511
    add x0,x19,x0,lsl #5
    add x1,x19,x20,lsl #5
    ldp s0,s1,[x0,#12]
    ldp s2,s3,[x1,#12]
    fmul s1,s1,s2
    fnmsub s0,s0,s3,s1
    str s0,[x1,#28]
    add w20,w20,#1
    cmp w20,#512
    b.lt 3b
    unframe

// s0 = unwrapped progress, s1 = lane. Returns xyz, yaw, grade.
sample:
    frintm s2,s0
    fsub s7,s0,s2
    fcvtms w9,s0
    add w10,w9,#1
    and w9,w9,#511
    and w10,w10,#511
    addr x11,road
    add x9,x11,x9,lsl #5
    add x10,x11,x10,lsl #5
    ldr q5,[x9]
    ldr q6,[x10]
    fsub v6.4s,v6.4s,v5.4s
    fmla v5.4s,v6.4s,v7.s[0]
    ldp s3,s4,[x9,#12]
    fmadd s0,s1,s3,s5
    mov s2,v5.s[2]
    fmadd s2,s1,s4,s2
    mov s1,v5.s[1]
    ldp s3,s4,[x9,#20]
    ldr s6,[x9,#28]
    fl s5,57.29578
    fmul s6,s6,s5
    fmadd s3,s6,s7,s3
    ret
place:
    enter
    sub sp,sp,#16
    bl sample
    stp s3,s4,[sp]
    bl _glTranslatef
    ldr s0,[sp]
    fmov s1,wzr
    fmov s2,#1
    fmov s3,wzr
    bl _glRotatef
    ldr s0,[sp,#4]
    fmov s1,#1
    fmov s2,wzr
    fmov s3,wzr
    bl _glRotatef
    add sp,sp,#16
    leave

resetRace:
    enter
    addr x0,raceStart
    addr x1,raceEnd
    sub x1,x1,x0
    bl _bzero
    mov w0,#1
    save w0,mode
    mov w0,#6
    save w0,rank
    fmov s0,#3
    save s0,countdown
    addr x0,bots
    mov w1,#0
1:  lsr w2,w1,#1
    add w2,w2,#1
    scvtf s0,w2
    fmov s1,#2.5
    fmul s0,s0,s1
    fmov s1,#3
    tbz w1,0,2f
    fneg s1,s1
2:  stp s0,s1,[x0]
    add x0,x0,#16
    add w1,w1,#1
    cmp w1,#5
    b.lt 1b
    leave
inactive:
    addr x0,keys
    mov x1,#256
    load w2,mode
    cmp w2,#1
    b.ne 1f
    mov w2,#2
    save w2,mode
1:  b _bzero
press:
    cmp w0,#12 // Q
    b.eq requestExit
    cmp w0,#3
    b.eq toggleFPS
    cmp w0,#9
    b.eq toggleSync
    cmp w0,#46
    b.eq toggleSound
    load w1,mode
    cmp w0,#53
    b.eq escape
    cmp w0,#35
    b.eq pause
    cmp w0,#15
    b.eq resetRace
    cmp w0,#36
    b.eq accept
    cmp w0,#49
    b.ne 1f
    cbz w1,resetRace
1:  cbz w1,garageKeys
    cmp w1,#1
    b.ne ignore
    cmp w0,#14
    b.eq useItem
    cmp w0,#4
    b.eq goose
ignore:
    ret
garageKeys:
    load w2,car
    cmp w0,#0
    b.eq prevCar
    cmp w0,#123
    b.eq prevCar
    cmp w0,#2
    b.eq nextCar
    cmp w0,#124
    b.ne ignore
nextCar:
    add w2,w2,#1
    cmp w2,#3
    csel w2,w2,wzr,lt
    b pick
prevCar:
    subs w2,w2,#1
    mov w3,#2
    csel w2,w2,w3,ge
pick:
    save w2,car
    mov w0,#3
    b playFx
escape:
    cbz w1,requestExit
    cmp w1,#1
    b.eq pause
garage:
    save wzr,mode
    save wzr,speed
    ret
accept:
    cbz w1,resetRace
    cmp w1,#3
    b.eq garage
    cmp w1,#2
    b.ne ignore
pause:
    sub w2,w1,#1
    cmp w2,#1
    b.hi ignore
    mov w2,#3
    sub w2,w2,w1
    save w2,mode
    ret
requestExit:
    mov w0,#1
    save w0,quit
    ret
toggleFPS:
    load w0,hideStats
    eor w0,w0,#1
    save w0,hideStats
    ret
toggleSound:
    load w0,muted
    eor w0,w0,#1
    save w0,muted
    b soundLoop
toggleSync:
    enter
    load w0,sync
    eor w0,w0,#1
    save w0,sync
    load x0,context
    sel setValues:forParameter:
    addr x2,sync
    mov w3,#222
    bl _objc_msgSend
    leave
.macro say n
    mov w0,#\n
    save w0,notice
    fl s0,1.3
    save s0,noticeTime
.endm
useItem:
    load w0,item
    cbz w0,ignore
    save wzr,item
    cmp w0,#2
    b.eq flock
    cmp w0,#3
    b.eq shieldUp
    fmov s0,#2.5
    save s0,boost
    say 1
    mov w0,#5
    b playFx
shieldUp:
    fmov s0,#8
    save s0,shield
    say 2
    mov w0,#3
    b playFx
goose:
    load s0,hornTime
    fcmp s0,#0.0
    b.gt ignore
    fl s0,4
    save s0,hornTime
    fl s2,9
    fl s3,0.85
    b frighten
flock:
    fl s2,65
    fl s3,2.4
frighten:
    fmov s0,#2
    save s0,flee
    addr x0,bots
    load s0,distance
    mov w1,#5
1:  ldr s1,[x0]
    fsub s1,s1,s0
    fcmp s1,#0.0
    b.lt 2f
    fcmp s1,s2
    b.gt 2f
    str s3,[x0,#8]
2:  add x0,x0,#16
    subs w1,w1,#1
    b.ne 1b
    say 3
    mov w0,#4
    b playFx

.macro held dst,a,b
    ldrb \dst,[x19,#\a]
    ldrb w9,[x19,#\b]
    orr \dst,\dst,w9
.endm
tick:
    load w0,mode
    cmp w0,#2
    b.eq ignore
    dt s1
    load s0,clock
    fadd s0,s0,s1
    save s0,clock
    cmp w0,#1
    b.ne ignore
    load s0,countdown
    fcmp s0,#0.0
    b.le running
    decay countdown
    ret
running:
    frame
    decay boost
    decay shield
    decay impact
    decay noticeTime
    decay hornTime
    decay flee
    dt s8
    load s9,raceTime
    fadd s9,s9,s8
    save s9,raceTime
    addr x19,keys
    held w0,13,126
    held w1,1,125
    spec s0,accel
    cbnz w0,1f
    fl s0,-5
1:  cbz w1,2f
    fl s0,-19
2:  load s10,speed
    fmadd s10,s0,s8,s10
    fmov s0,wzr
    fmax s10,s10,s0
    spec s1,tops
    load s2,boost
    fcmp s2,#0.0
    b.le 3f
    fmov s0,#8
    fadd s1,s1,s0
    fmov s0,#29
    fmadd s10,s0,s8,s10
3:  fl s0,-0.23
    fadd s0,s10,s0
    fmax s0,s0,s1
    fmin s10,s10,s0
    held w0,2,124
    held w1,0,123
    sub w0,w0,w1
    scvtf s0,w0
    load s11,steer
    fsub s0,s0,s11
    fl s1,0.082
    fmadd s11,s0,s1,s11
    save s11,steer
    spec s12,handling
    ldrb w1,[x19,#49]
    cbz w1,endDrift
    cbz w0,endDrift
    fmov s1,#9
    fcmp s10,s1
    b.lt endDrift
    load s0,drift
    fadd s0,s0,s8
    save s0,drift
    fmov s1,#1.25
    fmul s12,s12,s1
    b lateral
endDrift:
    load s0,drift
    save wzr,drift
    fl s1,0.42
    fcmp s0,s1
    b.lt lateral
    fl s1,1.25
    fmin s0,s0,s1
    load s1,boost
    fmax s0,s0,s1
    save s0,boost
    say 4
    fx 5
lateral:
    load s13,distance
    fcvtzu w0,s13
    and w0,w0,#511
    addr x1,road
    add x1,x1,x0,lsl #5
    ldr s0,[x1,#28]
    fl s1,0.49
    fmul s0,s0,s1
    fmul s0,s0,s10
    fmul s0,s0,s10
    fmov s1,#0.125
    fmul s1,s10,s1
    fmov s2,#1
    fmin s1,s1,s2
    fmul s1,s1,s12
    fmadd s0,s1,s11,s0
    load s14,lane
    fmadd s14,s0,s8,s14
    fabs s0,s14
    fl s1,7.55
    fcmp s0,s1
    b.le advance
    fneg s2,s1
    fmin s14,s14,s1
    fmax s14,s14,s2
    load s0,impact
    fcmp s0,#0.0
    b.gt advance
    fl s0,0.67
    save s0,impact
    load s0,shield
    fcmp s0,#0.0
    b.gt advance
    fl s0,0.72
    fmul s10,s10,s0
    fx 6
advance:
    fmadd s13,s10,s8,s13
    save s13,distance
    load s0,jump
    load s1,vy
    fl s2,-20
    fmadd s1,s2,s8,s1
    fmadd s0,s1,s8,s0
    fmov s2,wzr
    fmax s0,s0,s2
    fcmp s0,#0.0
    fcsel s1,s1,s2,gt
    save s0,jump
    save s1,vy
    fcmp s0,#0.0
    b.gt ai
    addr x19,gates
    mov w20,#N_GATES
    fl s0,0.001953125
    fmul s0,s0,s13
    frintm s0,s0
    fl s1,512
    fmsub s15,s0,s1,s13
gateLoop:
    ldp s0,s1,[x19]
    fsub s2,s15,s0
    fabs s2,s2
    fl s3,0.9
    fcmp s2,s3
    b.gt skipGate
    fsub s1,s1,s14
    fabs s1,s1
    fl s3,1.85
    fcmp s1,s3
    b.gt skipGate
    fcvtzu w0,s13
    lsr w0,w0,#9
    add w0,w20,w0,lsl #5
    load w1,lastGate
    cmp w0,w1
    b.eq ai
    save w0,lastGate
    ldr s0,[x19,#8]
    fcvtzu w0,s0
    cmp w0,#2
    b.eq pad
    cmp w0,#3
    b.eq ramp
    cmp w0,#4
    b.eq cone
    load w0,item
    cbnz w0,ai
    fcvtzu w0,s13
    add w0,w0,w20
    mov w1,#3
    udiv w2,w0,w1
    msub w0,w2,w1,w0
    add w0,w0,#1
    save w0,item
    say 5
    fx 3
    b ai
skipGate:
    add x19,x19,#12
    subs w20,w20,#1
    b.ne gateLoop
    b ai
pad:
    fmov s0,#1.5
    save s0,boost
    say 1
    fx 5
    b ai
ramp:
    fmov s0,#11
    save s0,vy
    say 6
    fx 5
    b ai
cone:
    load s0,shield
    fcmp s0,#0.0
    b.gt ai
    fl s0,0.53
    fmul s10,s10,s0
    save wzr,boost
    save s0,impact
    say 7
    fx 6
ai:
    addr x19,bots
    mov w20,#0
    mov w21,#1
aiLoop:
    scvtf s15,w20
    fl s1,0.67
    fmov s2,#5
    fmul s0,s2,s15
    fmadd s0,s9,s1,s0
    bl _sinf
    fmov s1,#5
    fmul s0,s0,s1
    ldp s1,s2,[x19]
    ldp s3,s4,[x19,#8]
    fsub s0,s0,s2
    fl s5,0.019
    fmadd s2,s0,s5,s2
    fsub s3,s3,s8
    fmov s5,wzr
    fmax s3,s3,s5
    fl s5,0.58
    fl s6,17.1
    fmadd s5,s15,s5,s6
    fsub s6,s13,s1
    fl s7,0.048
    fmul s6,s6,s7
    fmov s7,#2
    fmin s6,s6,s7
    fneg s7,s7
    fmax s6,s6,s7
    fadd s5,s5,s6
    fl s6,0.065
    fadd s4,s4,s6
    fmin s4,s4,s5
    fmov s6,#5
    fcmp s3,#0.0
    fcsel s4,s6,s4,gt
    fmadd s1,s4,s8,s1
    fcmp s1,s13
    cinc w21,w21,gt
    fsub s5,s1,s13
    fabs s5,s5
    fmov s6,#1.5
    fcmp s5,s6
    b.gt noBump
    fsub s5,s2,s14
    fabs s6,s5
    fmov s7,#2
    fcmp s6,s7
    b.gt noBump
    load s6,jump
    fcmp s6,#0.0
    b.gt noBump
    load s6,shield
    load s7,boost
    fadd s6,s6,s7
    fcmp s6,#0.0
    b.le push
    fmov s3,#1
    b noBump
push:
    fl s6,0.045
    fneg s7,s6
    fcmp s5,#0.0
    fcsel s6,s6,s7,gt
    fsub s14,s14,s6
    fadd s2,s2,s6
noBump:
    stp s1,s2,[x19]
    stp s3,s4,[x19,#8]
    add x19,x19,#16
    add w20,w20,#1
    cmp w20,#5
    b.lt aiLoop
    fl s0,1024
    fcmp s13,s0
    b.lt finishCheck
    load s0,clock
    fl s1,1.8
    fmul s0,s0,s1
    bl _sinf
    fmov s1,#6
    fmul s0,s0,s1
    save s0,mayorLane
    fl s1,1215
    fsub s1,s13,s1
    fabs s1,s1
    fmov s2,#1
    fcmp s1,s2
    b.gt finishCheck
    fsub s0,s0,s14
    fabs s0,s0
    fmov s1,#2.5
    fcmp s0,s1
    b.gt finishCheck
    load s0,flee
    load s1,shield
    fadd s0,s0,s1
    load s1,jump
    fadd s0,s0,s1
    fcmp s0,#0.0
    b.gt finishCheck
    fmov s0,#2
    save s0,flee
    fmov s0,#0.5
    fmul s10,s10,s0
    save wzr,boost
    say 8
    fx 4
finishCheck:
    save w21,rank
    save s10,speed
    save s14,lane
    fl s0,1536
    fcmp s13,s0
    b.lt tickEnd
    mov w0,#3
    save w0,mode
    fx 4
tickEnd:
    unframe
