; int onstack (int (*f) (int), int arg, char *top, char *limit): calls f on a stack that isn't CLib's, as a worker core does
        AREA    |C$$code|, CODE, READONLY
        EXPORT  onstack
onstack STMFD   sp!, {v1-v6, sl, fp, lr}
        MOV     v1, sp
        MOV     v2, a1
        MOV     a1, a2
        MOV     sp, a3
        MOV     sl, a4
        MOV     fp, #0
        MOV     lr, pc
        MOV     pc, v2
        MOV     sp, v1
        LDMFD   sp!, {v1-v6, sl, fp, pc}
        END
