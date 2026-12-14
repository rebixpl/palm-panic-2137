.bss
.p2align 3
sounds: .space 56
muted: .space 4
.text
.macro clip idx, file, vol, loops
    string \file
    mov x20,x0
    cls NSBundle
    msg mainBundle
    msg resourcePath
    sel stringByAppendingPathComponent:
    mov x2,x20
    bl _objc_msgSend
    mov x21,x0
    cls NSURL
    sel fileURLWithPath:
    mov x2,x21
    bl _objc_msgSend
    mov x21,x0
    cls AVAudioPlayer
    msg alloc
    sel initWithContentsOfURL:error:
    mov x2,x21
    mov x3,#0
    bl _objc_msgSend
    str x0,[x19,#(\idx*8)]
    sel setVolume:
    fl s0,\vol
    bl _objc_msgSend
    ldr x0,[x19,#(\idx*8)]
    sel setNumberOfLoops:
    mov x2,#\loops
    bl _objc_msgSend
    ldr x0,[x19,#(\idx*8)]
    msg prepareToPlay
.endm
soundInit:
    frame
    addr x19,sounds
    clip 0,"audio/sunset.mp3",0.38,-1
    clip 1,"audio/motor.mp3",0.0,-1
    clip 2,"audio/slide.mp3",0.0,-1
    clip 3,"audio/loot.mp3",0.65,0
    clip 4,"audio/goose.mp3",0.7,0
    clip 5,"audio/turbo.mp3",0.65,0
    clip 6,"audio/bonk.mp3",0.7,0
    ldr x0,[x19,#8]
    sel setEnableRate:
    mov w2,#1
    bl _objc_msgSend
    load w0,testing
    cbnz w0,1f
    bl soundLoop
1:  unframe
soundLoop:
    frame
    addr x19,sounds
    mov w20,#3
1:  ldr x0,[x19],#8
    load w1,muted
    cbnz w1,2f
    msg play
    b 3f
2:  msg pause
3:  subs w20,w20,#1
    b.ne 1b
    unframe
.macro fx index
    mov w0,#\index
    bl playFx
.endm
playFx:
    load w1,muted
    load w2,testing
    orr w1,w1,w2
    cbnz w1,1f
    frame
    addr x1,sounds
    ldr x19,[x1,x0,lsl #3]
    mov x0,x19
    sel setCurrentTime:
    fmov d0,xzr
    bl _objc_msgSend
    mov x0,x19
    msg play
    unframe
1:  ret
soundUpdate:
    frame
    addr x19,sounds
    load w20,mode
    ldr x0,[x19,#8]
    sel setRate:
    load s0,speed
    fl s1,0.045
    fl s2,0.64
    fmadd s0,s0,s1,s2
    bl _objc_msgSend
    ldr x0,[x19,#8]
    sel setVolume:
    fl s0,0.34
    cmp w20,#1
    b.eq 1f
    fmov s0,wzr
1:  bl _objc_msgSend
    ldr x0,[x19,#16]
    sel setVolume:
    fmov s0,wzr
    cmp w20,#1
    b.ne 2f
    load s1,drift
    fcmp s1,#0.0
    b.le 2f
    fl s0,0.23
2:  bl _objc_msgSend
    unframe
