// Apple AArch64 ABI. x16/x17 and s31 are scratch registers.
.macro addr reg, name
    adrp \reg, \name\()@PAGE
    add \reg, \reg, \name\()@PAGEOFF
.endm
.macro load reg, name
    adrp x16, \name\()@PAGE
    ldr \reg, [x16, \name\()@PAGEOFF]
.endm
.macro save reg, name
    adrp x16, \name\()@PAGE
    str \reg, [x16, \name\()@PAGEOFF]
.endm
.macro fl reg, val
    .const
    .p2align 2
Lflt\@: .float \val
    .text
    load \reg, Lflt\@
.endm
.macro dbl reg, val
    .const
    .p2align 3
Ldbl\@: .double \val
    .text
    load \reg, Ldbl\@
.endm
.macro imm reg,val
    movz \reg, #((\val) & 65535)
    movk \reg, #(((\val)>>16) & 65535), lsl #16
.endm
.macro enter
    stp x29,x30,[sp,#-16]!
    mov x29,sp
.endm
.macro leave
    ldp x29,x30,[sp],#16
    ret
.endm
.macro frame
    enter
    stp x19,x20,[sp,#-128]!
    stp x21,x22,[sp,#16]
    stp x23,x24,[sp,#32]
    stp x25,x26,[sp,#48]
    stp d8,d9,[sp,#64]
    stp d10,d11,[sp,#80]
    stp d12,d13,[sp,#96]
    stp d14,d15,[sp,#112]
.endm
.macro unframe
    ldp d14,d15,[sp,#112]
    ldp d12,d13,[sp,#96]
    ldp d10,d11,[sp,#80]
    ldp d8,d9,[sp,#64]
    ldp x25,x26,[sp,#48]
    ldp x23,x24,[sp,#32]
    ldp x21,x22,[sp,#16]
    ldp x19,x20,[sp],#128
    leave
.endm
.macro literal reg, str
    .cstring
Lstr\@: .asciz "\str"
    .text
    addr \reg,Lstr\@
.endm
.macro cls name
    literal x0,\name
    bl _objc_getClass
.endm
.macro sel name
    str x0,[sp,#-16]!
    literal x0,\name
    bl _sel_registerName
    mov x1,x0
    ldr x0,[sp],#16
.endm
.macro msg name
    sel \name
    bl _objc_msgSend
.endm
.macro string name
    literal x1, "\name"
    mov x0,#0
    mov w2,#0x08000000
    bl _CFStringCreateWithCString
.endm
.macro enable cap
    mov w0,#\cap
    bl _glEnable
.endm
.macro disable cap
    mov w0,#\cap
    bl _glDisable
.endm
.macro begin mode
    mov w0,#\mode
    bl _glBegin
.endm
.macro tint c
    imm w0,\c
    bl color
.endm
.macro xyz a,b,c
    fl s0,\a
    fl s1,\b
    fl s2,\c
.endm
.macro tr a,b,c
    xyz \a,\b,\c
    bl _glTranslatef
.endm
.macro scale a,b,c
    xyz \a,\b,\c
    bl _glScalef
.endm
.macro rot a,b,c,d
    fl s0,\a
    fl s1,\b
    fl s2,\c
    fl s3,\d
    bl _glRotatef
.endm
.macro vertex a,b,c
    xyz \a,\b,\c
    bl _glVertex3f
.endm
color:
    ubfx w2,w0,#0,#8
    ubfx w1,w0,#8,#8
    ubfx w0,w0,#16,#8
    b _glColor3ub
