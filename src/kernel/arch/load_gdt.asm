bits 64

global gdt_flush
gdt_flush:
    ; x86_64 SysV 호출 규약: 첫 번째 인자(gdtr 포인터)는 rdi에 담겨 온다.
    lgdt [rdi]

    mov ax, 0x10 ; 커널 data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; 이미 long mode(CS.L=1) 상태이므로 직접 far jump(옛 EA opcode)는 쓸 수
    ; 없다. far return으로 CS만 새 GDT의 code segment로 다시 로드한다.
    push qword 0x08 ; 커널 code segment selector
    lea rax, [rel .flush]
    push rax
    retfq
.flush:
    ret
