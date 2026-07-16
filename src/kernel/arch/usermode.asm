bits 64

; GDT selector 값 (gdt.c의 gdt_table.entries 순서와 맞춰야 함)
; 0:null 1(0x08):kernel code 2(0x10):kernel data 3(0x18):user code 4(0x20):user data
USER_CODE_SEL equ 0x18 | 3 ; RPL=3
USER_DATA_SEL equ 0x20 | 3

global enter_usermode
global user_task
global user_stack_top

; void enter_usermode(uint64_t entry, uint64_t user_stack)
; iretq로 ring3에 진입한다. 이후로는 (인터럽트/syscall로 커널에 들어오는 것
; 말고는) 이 함수로 다시 돌아오지 않는다.
enter_usermode:
    mov ax, USER_DATA_SEL
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push qword USER_DATA_SEL ; SS
    push rsi                 ; RSP (user_stack)
    pushfq
    pop rax
    or rax, 0x200            ; RFLAGS.IF = 1 (유저모드에서도 인터럽트 허용)
    push rax                 ; RFLAGS
    push qword USER_CODE_SEL ; CS
    push rdi                 ; RIP (entry)
    iretq

; 데모용 유저 태스크: syscall 1(문자열 출력)을 한 번 부르고 무한루프.
; 아직 프로세스/실행파일 로더가 없어서 커널 이미지 안에 손으로 넣어둔
; ring3 코드다.
user_task:
    mov rax, 1
    lea rdi, [rel user_msg]
    int 0x80
.loop:
    jmp .loop

section .rodata
user_msg: db "Hello from ring3 user mode!", 10, 0

section .bss
align 16
user_stack_bottom:
    resb 4096
user_stack_top:
