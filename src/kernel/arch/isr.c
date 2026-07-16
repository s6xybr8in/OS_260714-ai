#include "isr.h"
#include "../sched.h"
#define IRQ0 32
void isr_handler(register_t *reg)
{
    if (reg->int_no < 32) {
        printf("Unknown Exception %d occured!, RIP :  %x\n",
               (uint32_t)reg->int_no, (uint32_t)reg->rip);
        cli();
        while (1)
            ;
    } else if (reg->int_no < 47) {
        // uint8_t a = inb(0x60);
        // printf("IRQ Interupt %d occured!, EIP :  %d\n", reg->int_no);
        if (reg->int_no == IRQ0) { // timer
            // schedule()은 태스크가 등록돼 있으면 리턴하지 않으므로(다음
            // 태스크로 restore_context) EOI를 먼저 보내둔다. 아직 태스크가
            // 없으면(sched_start 이전) schedule()이 그냥 리턴하므로, 아래
            // COM1/공용 EOI 라인과 안 겹치게 여기서 바로 return.
            outb(PIC1_COMMAND, PIC_EOI);
            schedule(reg);
            return;
        }
        if (reg->int_no == IRQ0 + 4) { // COM1
            com1_handler();
        }

        outb(PIC1_COMMAND, PIC_EOI);
        return;
    } else if (reg->int_no == SYSCALL_INT) {
        syscall_handler(reg);
    }
}

// ring3 유저 코드가 int 0x80으로 요청하는 최소한의 syscall.
// rax = 번호, rdi = 인자.
void syscall_handler(register_t *reg)
{
    switch (reg->rax) {
    case 1: // sys_print(const char *msg)
        print((char *)reg->rdi);
        break;
    default:
        printf("Unknown syscall %d\n", (int)reg->rax);
        break;
    }
}
bool flag = false;
void com1_handler()
{
    uint8_t iir = inb(0x3F8 + 2);
    uint8_t buf = inb(0x3f8);
    if (iir == 0xc2) {
        if (flag)
            return;
        flag = true;
    }

    // printf("COM1 Interupt IIR -> %x\n", iir);
    if (buf) {
        printf("%s", &buf);
    }
}
