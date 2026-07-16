#include "tss.h"

struct tss tss;

// ring3 -> ring0 전환(인터럽트/syscall) 때 CPU가 자동으로 올라타는 커널 스택.
// 지금 실행 중인 커널 스택(boot.asm의 stack_top)과 겹치지 않도록 별도로 둔다.
static uint8_t kernel_stack[16384] __attribute__((aligned(16)));

void init_tss()
{
    for (uint32_t i = 0; i < sizeof(tss); i++) {
        ((uint8_t *)&tss)[i] = 0;
    }
    tss.rsp0 = (uint64_t)(kernel_stack + sizeof(kernel_stack));
    tss.iomap_base = sizeof(tss); // I/O permission bitmap 없음 -> 전부 접근 차단
}
