// Deterministic smoke test and framebuffer capture. No external input required.
capture:
    frame
    mov x19,x0
    bl render
    bl _glFinish
    imm w0,3686400
    bl _malloc
    mov x20,x0
    mov w0,#0
    mov w1,#0
    mov w2,#1280
    mov w3,#720
    mov w4,#6408
    mov w5,#5121
    mov x6,x20
    bl _glReadPixels
    mov x0,x19
    literal x1,wb
    bl _fopen
    cbz x0,testFail
    mov x21,x0
    mov x0,x20
    mov x1,#1
    imm w2,3686400
    mov x3,x21
    bl _fwrite
    mov x0,x21
    bl _fclose
    mov x0,x20
    bl _free
    bl _glGetError
    cbnz w0,testFail
    unframe
testGame:
    frame
    literal x0,"build/garage.rgba"
    bl capture
    addr x19,sounds
    mov w20,#7
1:  ldr x0,[x19],#8
    cbz x0,testFail
    subs w20,w20,#1
    b.ne 1b
    mov w0,#2
    bl press
    load w0,car
    cmp w0,#1
    b.ne testFail
    mov w0,#0
    bl press
    mov w0,#36
    bl press
    addr x19,keys
    mov w0,#1
    strb w0,[x19,#13]
    mov w20,#510
2:  bl tick
    subs w20,w20,#1
    b.ne 2b
    literal x0,"build/race.rgba"
    bl capture
    mov w0,#35
    bl press
    load s8,distance
    bl tick
    load s0,distance
    fcmp s8,s0
    b.ne testFail
    mov w0,#35
    bl press
    mov w20,#24000
3:  bl tick
    load w0,item
    cbz w0,4f
    mov w0,#14
    bl press
4:  load w0,mode
    cmp w0,#3
    b.eq 5f
    subs w20,w20,#1
    b.ne 3b
    b testFail
5:  literal x0,"build/finish.rgba"
    bl capture
    bl resetRace
    save wzr,countdown
    fl s0,17.4
    save s0,distance
    fl s0,16
    save s0,speed
    bl tick
    load w0,item
    cbz w0,testFail
    mov w0,#14
    bl press
    load w0,item
    cbnz w0,testFail
    mov w0,#1
    strb w0,[x19,#49]
    strb w0,[x19,#0]
    mov w20,#56
7:  bl tick
    subs w20,w20,#1
    b.ne 7b
    load s0,drift
    fl s1,0.42
    fcmp s0,s1
    b.lt testFail
    strb wzr,[x19,#49]
    strb wzr,[x19,#0]
    bl tick
    load s0,boost
    fcmp s0,#0.0
    b.le testFail
    literal x0,"build/boost.rgba"
    bl capture
    fl s0,65.6
    save s0,distance
    fmov s0,#-3
    save s0,lane
    bl tick
    bl tick
    load s0,jump
    fcmp s0,#0.0
    b.le testFail
    bl resetRace
    save wzr,countdown
    fl s0,1207
    save s0,distance
    bl tick
    literal x0,"build/mayor.rgba"
    bl capture
    mov w0,#4
    bl press
    load s0,flee
    fcmp s0,#0.0
    b.le testFail
    bl resetRace
    save wzr,countdown
    fl s0,20
    save s0,speed
    bl _CACurrentMediaTime
    fmov d8,d0
    mov w20,#180
6:  bl tick
    bl render
    bl _glFinish
    subs w20,w20,#1
    b.ne 6b
    bl _CACurrentMediaTime
    fsub d0,d0,d8
    dbl d1,180
    fdiv d0,d1,d0
    str d0,[sp,#-16]!
    literal x0,"PASS: 3 laps, garage, pause, audio, pickups, drift, jump, horn, GL. Render without swap %.1f FPS"
    bl _printf
    mov w0,#10
    bl _putchar
    add sp,sp,#16
    mov w0,#0
    unframe
testFail:
    str x0,[sp,#-16]!
    literal x0,"FAILED smoke check: %d"
    bl _printf
    mov w0,#10
    bl _putchar
    mov w0,#1
    bl _exit
