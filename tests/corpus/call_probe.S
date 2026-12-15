/* Native callee probe for the G21-T1 oracle (tests/unit/decompiler_corpus_test.cpp).
 *
 * donkey_call_probe(const CallProbeInput *in, CallProbeOutput *out) calls the
 * compiled function at in->function with in->arguments passed as the ABI passes
 * integer arguments, and records every integer register before and after the
 * call. The test then checks the summary the lifter inferred for the call (the
 * registers it says the callee writes, and its result) against what the real
 * callee did. The probe is written for the three conventions the corpus runs
 * on: System V x86-64, Windows x64 and AAPCS64.
 *
 * The struct layouts are mirrored (with static_asserts) in the test:
 *   CallProbeInput  { void *function; uint64_t argument_count; uint64_t arguments[10]; }
 *   CallProbeOutput { uint64_t before[32]; uint64_t after[32]; uint64_t return_value; }
 * The register slots are documented in the test's probe_register_names.
 */

#define IN_FUNCTION 0
#define IN_COUNT 8
#define IN_ARGS 16
#define OUT_BEFORE 0
#define OUT_AFTER 256
#define OUT_RETURN 512

#if defined(__APPLE__)
#define CALL_PROBE _donkey_call_probe
#else
#define CALL_PROBE donkey_call_probe
#endif

#if defined(__x86_64__) && !defined(_WIN32)

/* System V x86-64: rdi, rsi, rdx, rcx, r8, r9, then the stack. */
    .text
    .globl CALL_PROBE
#if defined(__ELF__)
    .type CALL_PROBE, @function
#endif
CALL_PROBE:
    pushq %rbx
    pushq %rbp
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rdi, %r12              /* input */
    movq %rsi, %r13              /* output */
    movq IN_FUNCTION(%r12), %r14 /* the callee */
    movq IN_COUNT(%r12), %r15    /* argument count, then the stack argument count */
    /* One padding word, plus another when an odd number of arguments is pushed:
       rsp is 16-byte aligned at the call in every case. */
    subq $8, %rsp
    cmpq $6, %r15
    jbe .Lsysv_no_stack
    subq $6, %r15
    testq $1, %r15
    jz .Lsysv_push_args
    subq $8, %rsp
.Lsysv_push_args:
    movq %r15, %rcx
.Lsysv_push_loop:
    movq IN_ARGS+40(%r12,%rcx,8), %rax /* arguments[5 + rcx] */
    pushq %rax
    decq %rcx
    jnz .Lsysv_push_loop
    jmp .Lsysv_args
.Lsysv_no_stack:
    xorl %r15d, %r15d
.Lsysv_args:
    /* Distinct canaries where no argument goes, so a write is visible. */
    movabsq $0xCA11AB1E00000000, %rax
    movabsq $0xCA11AB1E00000001, %r10
    movabsq $0xCA11AB1E00000002, %r11
    movabsq $0xCA11AB1E00000003, %rcx
    movabsq $0xCA11AB1E00000004, %rdx
    movabsq $0xCA11AB1E00000005, %r8
    movabsq $0xCA11AB1E00000006, %r9
    movabsq $0xCA11AB1E00000007, %rsi
    movabsq $0xCA11AB1E00000008, %rdi
    movq IN_ARGS+0(%r12), %rdi
    movq IN_ARGS+8(%r12), %rsi
    movq IN_ARGS+16(%r12), %rdx
    movq IN_ARGS+24(%r12), %rcx
    movq IN_ARGS+32(%r12), %r8
    movq IN_ARGS+40(%r12), %r9

    movq %rax, OUT_BEFORE+0(%r13)
    movq %rbx, OUT_BEFORE+8(%r13)
    movq %rcx, OUT_BEFORE+16(%r13)
    movq %rdx, OUT_BEFORE+24(%r13)
    movq %rsi, OUT_BEFORE+32(%r13)
    movq %rdi, OUT_BEFORE+40(%r13)
    movq %rbp, OUT_BEFORE+48(%r13)
    movq %r8, OUT_BEFORE+56(%r13)
    movq %r9, OUT_BEFORE+64(%r13)
    movq %r10, OUT_BEFORE+72(%r13)
    movq %r11, OUT_BEFORE+80(%r13)
    movq %r12, OUT_BEFORE+88(%r13)
    movq %r13, OUT_BEFORE+96(%r13)
    movq %r14, OUT_BEFORE+104(%r13)
    movq %r15, OUT_BEFORE+112(%r13)
    movq %rsp, OUT_BEFORE+120(%r13)

    callq *%r14

    movq %rax, OUT_AFTER+0(%r13)
    movq %rbx, OUT_AFTER+8(%r13)
    movq %rcx, OUT_AFTER+16(%r13)
    movq %rdx, OUT_AFTER+24(%r13)
    movq %rsi, OUT_AFTER+32(%r13)
    movq %rdi, OUT_AFTER+40(%r13)
    movq %rbp, OUT_AFTER+48(%r13)
    movq %r8, OUT_AFTER+56(%r13)
    movq %r9, OUT_AFTER+64(%r13)
    movq %r10, OUT_AFTER+72(%r13)
    movq %r11, OUT_AFTER+80(%r13)
    movq %r12, OUT_AFTER+88(%r13)
    movq %r13, OUT_AFTER+96(%r13)
    movq %r14, OUT_AFTER+104(%r13)
    movq %r15, OUT_AFTER+112(%r13)
    movq %rsp, OUT_AFTER+120(%r13)
    movq %rax, OUT_RETURN(%r13)

    leaq (%rsp,%r15,8), %rsp
    testq $1, %r15
    jz .Lsysv_no_extra
    addq $8, %rsp
.Lsysv_no_extra:
    addq $8, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    ret
#if defined(__ELF__)
    .size CALL_PROBE, .-CALL_PROBE
#endif

#elif defined(_WIN32) && defined(__x86_64__)

/* Windows x64: rcx, rdx, r8, r9, then the stack after 32 bytes of shadow space. */
    .text
    .globl CALL_PROBE
CALL_PROBE:
    pushq %rbx
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rcx, %r12              /* input */
    movq %rdx, %r13              /* output */
    movq IN_FUNCTION(%r12), %r14
    movq IN_COUNT(%r12), %r15
    cmpq $4, %r15
    jbe .Lwin_no_stack
    subq $4, %r15
    testq $1, %r15
    jnz .Lwin_push_args
    subq $8, %rsp               /* keep the 16-byte alignment */
.Lwin_push_args:
    movq %r15, %rcx
.Lwin_push_loop:
    movq IN_ARGS+24(%r12,%rcx,8), %rax /* arguments[3 + rcx] */
    pushq %rax
    decq %rcx
    jnz .Lwin_push_loop
    jmp .Lwin_args
.Lwin_no_stack:
    xorl %r15d, %r15d
    subq $8, %rsp
.Lwin_args:
    subq $32, %rsp              /* the shadow space */
    movabsq $0xCA11AB1E00000000, %rax
    movabsq $0xCA11AB1E00000001, %r10
    movabsq $0xCA11AB1E00000002, %r11
    movabsq $0xCA11AB1E00000003, %rcx
    movabsq $0xCA11AB1E00000004, %rdx
    movabsq $0xCA11AB1E00000005, %r8
    movabsq $0xCA11AB1E00000006, %r9
    movq IN_ARGS+0(%r12), %rcx
    movq IN_ARGS+8(%r12), %rdx
    movq IN_ARGS+16(%r12), %r8
    movq IN_ARGS+24(%r12), %r9

    movq %rax, OUT_BEFORE+0(%r13)
    movq %rbx, OUT_BEFORE+8(%r13)
    movq %rcx, OUT_BEFORE+16(%r13)
    movq %rdx, OUT_BEFORE+24(%r13)
    movq %rsi, OUT_BEFORE+32(%r13)
    movq %rdi, OUT_BEFORE+40(%r13)
    movq %rbp, OUT_BEFORE+48(%r13)
    movq %r8, OUT_BEFORE+56(%r13)
    movq %r9, OUT_BEFORE+64(%r13)
    movq %r10, OUT_BEFORE+72(%r13)
    movq %r11, OUT_BEFORE+80(%r13)
    movq %r12, OUT_BEFORE+88(%r13)
    movq %r13, OUT_BEFORE+96(%r13)
    movq %r14, OUT_BEFORE+104(%r13)
    movq %r15, OUT_BEFORE+112(%r13)
    movq %rsp, OUT_BEFORE+120(%r13)

    callq *%r14

    movq %rax, OUT_AFTER+0(%r13)
    movq %rbx, OUT_AFTER+8(%r13)
    movq %rcx, OUT_AFTER+16(%r13)
    movq %rdx, OUT_AFTER+24(%r13)
    movq %rsi, OUT_AFTER+32(%r13)
    movq %rdi, OUT_AFTER+40(%r13)
    movq %rbp, OUT_AFTER+48(%r13)
    movq %r8, OUT_AFTER+56(%r13)
    movq %r9, OUT_AFTER+64(%r13)
    movq %r10, OUT_AFTER+72(%r13)
    movq %r11, OUT_AFTER+80(%r13)
    movq %r12, OUT_AFTER+88(%r13)
    movq %r13, OUT_AFTER+96(%r13)
    movq %r14, OUT_AFTER+104(%r13)
    movq %r15, OUT_AFTER+112(%r13)
    movq %rsp, OUT_AFTER+120(%r13)
    movq %rax, OUT_RETURN(%r13)

    leaq (%rsp,%r15,8), %rsp
    addq $32, %rsp
    testq $1, %r15
    jnz .Lwin_done
    addq $8, %rsp
.Lwin_done:
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rsi
    popq %rdi
    popq %rbp
    popq %rbx
    ret

#elif defined(__aarch64__)

/* AAPCS64: x0-x7, then the stack. x30 is written by bl and is not checked. */
    .text
    .globl CALL_PROBE
#if defined(__ELF__)
    .type CALL_PROBE, %function
#endif
CALL_PROBE:
    stp x29, x30, [sp, #-16]!
    stp x19, x20, [sp, #-16]!
    stp x21, x22, [sp, #-16]!
    stp x23, x24, [sp, #-16]!
    stp x25, x26, [sp, #-16]!
    stp x27, x28, [sp, #-16]!
    mov x19, x1                 /* output */
    mov x20, x0                 /* input */
    ldr x21, [x20, #IN_FUNCTION]
    ldr x22, [x20, #IN_COUNT]
    mov x23, #0                 /* bytes of stack arguments */
    cmp x22, #8
    b.ls .La64_args
    sub x22, x22, #8            /* stack argument count */
    lsl x23, x22, #3
    add x23, x23, #15
    bic x23, x23, #15           /* rounded up to 16, the ABI alignment */
    sub sp, sp, x23
    mov x24, #0
.La64_store:
    cmp x24, x22
    b.hs .La64_args
    add x25, x24, #8
    add x26, x20, #IN_ARGS
    ldr x27, [x26, x25, lsl #3]
    str x27, [sp, x24, lsl #3]
    add x24, x24, #1
    b .La64_store
.La64_args:
    /* Distinct canaries where no argument goes (x18 is the platform register and
       is left alone). */
    mov x2, #0xAB1E
    movk x2, #0xCA11, lsl #16
    mov x3, #0xAB1F
    movk x3, #0xCA11, lsl #16
    mov x4, #0xAB20
    movk x4, #0xCA11, lsl #16
    mov x5, #0xAB21
    movk x5, #0xCA11, lsl #16
    mov x6, #0xAB22
    movk x6, #0xCA11, lsl #16
    mov x7, #0xAB23
    movk x7, #0xCA11, lsl #16
    mov x9, #0xAB24
    movk x9, #0xCA11, lsl #16
    mov x10, #0xAB25
    movk x10, #0xCA11, lsl #16
    mov x11, #0xAB26
    movk x11, #0xCA11, lsl #16
    mov x12, #0xAB27
    movk x12, #0xCA11, lsl #16
    mov x13, #0xAB28
    movk x13, #0xCA11, lsl #16
    mov x14, #0xAB29
    movk x14, #0xCA11, lsl #16
    mov x15, #0xAB2A
    movk x15, #0xCA11, lsl #16
    mov x16, #0xAB2B
    movk x16, #0xCA11, lsl #16
    mov x17, #0xAB2C
    movk x17, #0xCA11, lsl #16
    add x28, x20, #IN_ARGS
    ldp x0, x1, [x28, #0]
    ldp x2, x3, [x28, #16]
    ldp x4, x5, [x28, #32]
    ldp x6, x7, [x28, #48]

    str x0, [x19, #OUT_BEFORE+0]
    str x1, [x19, #OUT_BEFORE+8]
    str x2, [x19, #OUT_BEFORE+16]
    str x3, [x19, #OUT_BEFORE+24]
    str x4, [x19, #OUT_BEFORE+32]
    str x5, [x19, #OUT_BEFORE+40]
    str x6, [x19, #OUT_BEFORE+48]
    str x7, [x19, #OUT_BEFORE+56]
    str x8, [x19, #OUT_BEFORE+64]
    str x9, [x19, #OUT_BEFORE+72]
    str x10, [x19, #OUT_BEFORE+80]
    str x11, [x19, #OUT_BEFORE+88]
    str x12, [x19, #OUT_BEFORE+96]
    str x13, [x19, #OUT_BEFORE+104]
    str x14, [x19, #OUT_BEFORE+112]
    str x15, [x19, #OUT_BEFORE+120]
    str x16, [x19, #OUT_BEFORE+128]
    str x17, [x19, #OUT_BEFORE+136]
    str x18, [x19, #OUT_BEFORE+144]
    str x19, [x19, #OUT_BEFORE+152]
    str x20, [x19, #OUT_BEFORE+160]
    str x21, [x19, #OUT_BEFORE+168]
    str x22, [x19, #OUT_BEFORE+176]
    str x23, [x19, #OUT_BEFORE+184]
    str x24, [x19, #OUT_BEFORE+192]
    str x25, [x19, #OUT_BEFORE+200]
    str x26, [x19, #OUT_BEFORE+208]
    str x27, [x19, #OUT_BEFORE+216]
    str x28, [x19, #OUT_BEFORE+224]
    str x29, [x19, #OUT_BEFORE+232]
    str x30, [x19, #OUT_BEFORE+240]
    /* x18 is not checked (it is the platform register on some OSes): use it to
       record sp, then put it back so the callee sees the recorded value. */
    mov x18, sp
    str x18, [x19, #OUT_BEFORE+248]
    ldr x18, [x19, #OUT_BEFORE+144]

    blr x21

    str x0, [x19, #OUT_AFTER+0]
    str x1, [x19, #OUT_AFTER+8]
    str x2, [x19, #OUT_AFTER+16]
    str x3, [x19, #OUT_AFTER+24]
    str x4, [x19, #OUT_AFTER+32]
    str x5, [x19, #OUT_AFTER+40]
    str x6, [x19, #OUT_AFTER+48]
    str x7, [x19, #OUT_AFTER+56]
    str x8, [x19, #OUT_AFTER+64]
    str x9, [x19, #OUT_AFTER+72]
    str x10, [x19, #OUT_AFTER+80]
    str x11, [x19, #OUT_AFTER+88]
    str x12, [x19, #OUT_AFTER+96]
    str x13, [x19, #OUT_AFTER+104]
    str x14, [x19, #OUT_AFTER+112]
    str x15, [x19, #OUT_AFTER+120]
    str x16, [x19, #OUT_AFTER+128]
    str x17, [x19, #OUT_AFTER+136]
    str x18, [x19, #OUT_AFTER+144]
    str x19, [x19, #OUT_AFTER+152]
    str x20, [x19, #OUT_AFTER+160]
    str x21, [x19, #OUT_AFTER+168]
    str x22, [x19, #OUT_AFTER+176]
    str x23, [x19, #OUT_AFTER+184]
    str x24, [x19, #OUT_AFTER+192]
    str x25, [x19, #OUT_AFTER+200]
    str x26, [x19, #OUT_AFTER+208]
    str x27, [x19, #OUT_AFTER+216]
    str x28, [x19, #OUT_AFTER+224]
    str x29, [x19, #OUT_AFTER+232]
    str x30, [x19, #OUT_AFTER+240]
    /* As before the call: record sp through x18, then restore the platform value. */
    mov x18, sp
    str x18, [x19, #OUT_AFTER+248]
    ldr x18, [x19, #OUT_AFTER+144]
    str x0, [x19, #OUT_RETURN]

    add sp, sp, x23
    ldp x27, x28, [sp], #16
    ldp x25, x26, [sp], #16
    ldp x23, x24, [sp], #16
    ldp x21, x22, [sp], #16
    ldp x19, x20, [sp], #16
    ldp x29, x30, [sp], #16
    ret
#if defined(__ELF__)
    .size CALL_PROBE, .-CALL_PROBE
#endif

#endif
