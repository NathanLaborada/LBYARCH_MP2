; Choa, Bryan Erving & Laborada, Nathan S25D 
.code

dot_product_asm PROC
    push    rbp
    mov     rbp, rsp

    xorps   xmm0, xmm0
    xor     r9, r9

    test    r8d, r8d
    jle     done

loop_top:
    movss   xmm1, DWORD PTR [rcx + r9*4]
    mulss   xmm1, DWORD PTR [rdx + r9*4]
    addss   xmm0, xmm1

    inc     r9
    cmp     r9d, r8d
    jl      loop_top

done:
    pop     rbp
    ret
dot_product_asm ENDP

END
