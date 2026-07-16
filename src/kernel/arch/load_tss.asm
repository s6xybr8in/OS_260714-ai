bits 64

global load_tss
load_tss:
    ; x86_64 SysV: 첫 번째 인자(TSS 셀렉터)는 rdi
    mov ax, di
    ltr ax
    ret
