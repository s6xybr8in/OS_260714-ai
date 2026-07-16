bits 64

extern isr_handler

%macro ISR_NOERR 1
    [global isr%1]
    isr%1:
        push byte 0
        push byte %1
        jmp isr_common_stub
%endmacro

%macro ISR_ERR 1
    [global isr%1]
    isr%1:
        push byte %1
        jmp isr_common_stub

%endmacro

ISR_NOERR 0 ; Divide by Zero
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR 8 ; Double Fault
ISR_NOERR 9
ISR_ERR 10
ISR_ERR 11
ISR_ERR 12
ISR_ERR 13
ISR_ERR 14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR 17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR 29
ISR_ERR 30
ISR_NOERR 31

; IRQ
ISR_NOERR 32
ISR_NOERR 33
ISR_NOERR 34
ISR_NOERR 35
ISR_NOERR 36
ISR_NOERR 37
ISR_NOERR 38
ISR_NOERR 39
ISR_NOERR 40
ISR_NOERR 41
ISR_NOERR 42
ISR_NOERR 43
ISR_NOERR 44
ISR_NOERR 45
ISR_NOERR 46

; syscall(int 0x80). 에러코드 없는 소프트웨어 인터럽트라 ISR_NOERR과 같은
; 모양이지만, int_no(128)가 imm8(부호있는 바이트, -128~127) 범위를 넘어가서
; 매크로의 "push byte %1"을 그대로 못 쓰므로 직접 작성한다.
[global isr128]
isr128:
    push byte 0
    push dword 128
    jmp isr_common_stub

global isr_common_stub
isr_common_stub:
    ; long mode에는 pusha/popa가 없으므로 범용 레지스터를 하나씩 push한다.
    ; register_t(isr.h)의 필드 순서는 이 push 순서를 거꾸로 읽은 것과 같다.
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    xor rax, rax
    mov ax, ds
    push rax

    mov ax, 0x10 ; 커널 data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    mov rdi, rsp ; SysV 1번째 인자 = rdi -> register_t*
    call isr_handler
    ; rdi는 SysV에서 caller-saved라 isr_handler 내부(예: syscall_handler가
    ; print(reg->rdi)를 부르는 경우)가 자유롭게 덮어쓸 수 있다. rsp는 호출
    ; 규약상 항상 보존되므로, 아래 restore_context가 "rdi == rsp"라고 가정한
    ; 채 흘러들어가기 전에 rdi를 rsp로 다시 맞춰준다 (그냥 우연에 기대면 안 됨).
    mov rdi, rsp
    ; 여기서부터는 restore_context와 완전히 같은 마무리(레지스터 복원 +
    ; iretq)라 아래 공용 라벨로 그냥 흘러 들어간다.

; void restore_context(register_t *ctx)
; ctx가 가리키는 저장된 컨텍스트를 이 스택인 것처럼 복원하고 iretq한다.
; 스케줄러가 다른 태스크로 전환할 때 쓴다 - 호출하면 리턴하지 않는다.
global restore_context
restore_context:
    ; SysV 1번째 인자(ctx)는 rdi. isr_common_stub이 여기로 흘러들어올 때는
    ; rsp가 이미 register_t를 가리키고 있어서 이 mov는 아무 효과가 없다
    ; (rdi에 자기 자신의 rsp 값이 들어있는 시점이라 rsp <- rsp).
    mov rsp, rdi

    pop rax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16 ; int_no, err_code (각 8byte) 제거
    iretq
