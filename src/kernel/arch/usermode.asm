bits 64
section .text

global user_task
global user_task_end
global user_msg_marker

; 데모용 유저 태스크 "템플릿". 프로세스별로 이 코드+데이터 블록
; (user_task ~ user_task_end)을 통째로 새 물리 프레임에 복사해서 쓴다.
; lea가 rip-relative라서 통째로 복사하면 offset이 그대로 맞는다.
;
; syscall 1(문자열 출력)을 한 번 부르고 무한루프.
user_task:
    mov rax, 1
    lea rdi, [rel user_msg]
    int 0x80
.loop:
    jmp .loop

user_msg: db "Hello from ring3 user mode! [copy #"
user_msg_marker: db '0'
    db "]", 10, 0
user_task_end:
