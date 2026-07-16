bits 64

global idt_flush
idt_flush:
    ; x86_64 SysV 호출 규약: 첫 번째 인자(idtr 포인터)는 rdi
    lidt [rdi]
    ret
