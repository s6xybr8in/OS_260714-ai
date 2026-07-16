#include "isr.h"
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
            timer_handler();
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
uint32_t timer_count = 0;

void timer_handler()
{
    // printf("Timer Interupt! %d\n", timer_count++);
}