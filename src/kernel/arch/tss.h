#ifndef TSS_H
#define TSS_H
#include "../kernel.h"

// x86_64 TSS (Task State Segment). 실제 태스크 스위칭에는 안 쓰고,
// ring3 -> ring0 전환(syscall, 인터럽트) 때 CPU가 자동으로 갈아탈
// 커널 스택 주소(rsp0)를 알려주는 용도로만 사용한다.
struct tss {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist1;
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iomap_base;
} __attribute__((packed));

extern struct tss tss;
extern void load_tss(uint64_t selector);

void init_tss();

#endif
