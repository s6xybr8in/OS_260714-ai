#ifndef IDT_H
#define IDT_H
#define MAX 129 // 0~46: 예외/IRQ, 128(0x80): syscall
#define KERNEL_CODE_SELECTOR 0x08
#define SYSCALL_INT 0x80
#include "../kernel.h"
#include "isr.h"
extern void idt_flush(uint64_t idtr_ptr);

// long mode의 IDT gate descriptor는 16byte (offset이 64비트로 늘어남)
struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;    // Interrupt Stack Table index (하위 3비트만 사용, 0=미사용)
    uint8_t access;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct idtr {
    uint16_t size;
    uint64_t base;
} __attribute__((packed));

void init_idt();
void set_idt_gate(uint32_t num, uint64_t offset, uint8_t access,
                  uint16_t selector);

#endif