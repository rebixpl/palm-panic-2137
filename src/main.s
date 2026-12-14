.include "base.s"
.data
.p2align 3
app: .quad 0
window: .quad 0
context: .quad 0
past: .quad 0
sync: .long 1
pixel: .long 5,73,8,24,12,24,55,1,56,4,0
fallback: .long 5,8,24,12,24,0
testing: .long 0
quit: .long 0
.bss
.p2align 4
keys: .space 256
.text
.globl _main
_main:
    frame
    cmp w0,#2
    b.lt 1f
    ldr x0,[x1,#8]
    literal x1,--test
    bl _strcmp
    cmp w0,#0
    cset w0,eq
    save w0,testing
1:  bl _objc_autoreleasePoolPush
    mov x25,x0
    cls NSApplication
    msg sharedApplication
    save x0,app
    sel setActivationPolicy:
    mov w2,#0
    bl _objc_msgSend
    load x0,app
    msg finishLaunching
    cls NSWindow
    msg alloc
    sel initWithContentRect:styleMask:backing:defer:
    fmov d0,xzr
    fmov d1,xzr
    dbl d2,1280
    dbl d3,720
    mov x2,#7
    mov x3,#2
    mov x4,#0
    bl _objc_msgSend
    save x0,window
    sel setReleasedWhenClosed:
    mov x2,#0
    bl _objc_msgSend
    string "Palm Panic    /    ASS GAME"
    mov x19,x0
    load x0,window
    sel setTitle:
    mov x2,x19
    bl _objc_msgSend
    load x0,window
    msg center
    cls NSOpenGLPixelFormat
    msg alloc
    sel initWithAttributes:
    addr x2,pixel
    bl _objc_msgSend
    cbnz x0,2f
    cls NSOpenGLPixelFormat
    msg alloc
    sel initWithAttributes:
    addr x2,fallback
    bl _objc_msgSend
2:  mov x19,x0
    cls NSOpenGLContext
    msg alloc
    sel initWithFormat:shareContext:
    mov x2,x19
    mov x3,#0
    bl _objc_msgSend
    cbz x0,fail
    save x0,context
    load x0,window
    msg contentView
    mov x19,x0
    sel setWantsBestResolutionOpenGLSurface:
    mov w2,#1
    bl _objc_msgSend
    load x0,context
    sel setView:
    mov x2,x19
    bl _objc_msgSend
    load x0,context
    msg makeCurrentContext
    load x0,context
    sel setValues:forParameter:
    addr x2,sync
    mov w3,#222
    bl _objc_msgSend
    load x0,window
    sel makeKeyAndOrderFront:
    mov x2,#0
    bl _objc_msgSend
    load x0,app
    sel activateIgnoringOtherApps:
    mov w2,#1
    bl _objc_msgSend
    cls NSDate
    msg distantPast
    save x0,past
    bl initGame
    load w0,testing
    cbz w0,3f
    bl testGame
    b done
3:  bl _CACurrentMediaTime
    fmov d8,d0
    fmov d9,xzr
loop:
    bl _objc_autoreleasePoolPush
    mov x20,x0
events:
    load x0,app
    sel nextEventMatchingMask:untilDate:inMode:dequeue:
    mov x2,#-1
    load x3,past
    adrp x4,_NSDefaultRunLoopMode@GOTPAGE
    ldr x4,[x4,_NSDefaultRunLoopMode@GOTPAGEOFF]
    ldr x4,[x4]
    mov x5,#1
    bl _objc_msgSend
    cbz x0,draw
    mov x19,x0
    msg type
    cmp w0,#10
    b.eq keydown
    cmp w0,#11
    b.ne dispatch
    mov x0,x19
    msg keyCode
    addr x1,keys
    and w0,w0,#255
    strb wzr,[x1,x0]
    b events
keydown:
    mov x0,x19
    msg keyCode
    and w0,w0,#255
    addr x1,keys
    ldrb w2,[x1,x0]
    cbnz w2,events
    mov w2,#1
    strb w2,[x1,x0]
    bl press
    b events
dispatch:
    load x0,app
    sel sendEvent:
    mov x2,x19
    bl _objc_msgSend
    b events
draw:
    load x0,window
    msg isVisible
    cbz w0,shutdown
    load w0,quit
    cbnz w0,shutdown
    load x0,app
    msg isActive
    cbnz w0,4f
    bl inactive
    mov w0,#30000
    bl _usleep
4:  bl _CACurrentMediaTime
    fsub d1,d0,d8
    fmov d8,d0
    dbl d2,0.1
    fmin d1,d1,d2
    fadd d9,d9,d1
    dbl d10,0.008333333333333333
5:  fcmp d9,d10
    b.lt 6f
    fsub d9,d9,d10
    bl tick
    b 5b
6:  bl soundUpdate
    bl render
    load x0,context
    msg flushBuffer
    mov x0,x20
    bl _objc_autoreleasePoolPop
    b loop
shutdown:
    mov w0,#0
done:
    mov w19,w0
    mov x0,x25
    bl _objc_autoreleasePoolPop
    mov w0,w19
    unframe
fail:
    literal x0,"OpenGL context unavailable"
    bl _puts
    mov w0,#1
    b done
.include "sound.s"
.include "game.s"
.include "cars.s"
.include "world.s"
.include "ui.s"
.include "render.s"
.include "test.s"
