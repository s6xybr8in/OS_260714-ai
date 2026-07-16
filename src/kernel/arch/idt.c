#include "idt.h"
struct idt_entry idts[MAX];
struct idtr idt;

void init_idt()
{
    cli();

    pic_remap(32, 40);

    idt.base = (uint64_t)idts;
    idt.size = sizeof(idts) - 1;

    set_idt_gate(0, (uint64_t)isr0, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(1, (uint64_t)isr1, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(2, (uint64_t)isr2, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(3, (uint64_t)isr3, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(4, (uint64_t)isr4, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(5, (uint64_t)isr5, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(6, (uint64_t)isr6, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(7, (uint64_t)isr7, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(8, (uint64_t)isr8, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(9, (uint64_t)isr9, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(10, (uint64_t)isr10, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(11, (uint64_t)isr11, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(12, (uint64_t)isr12, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(13, (uint64_t)isr13, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(14, (uint64_t)isr14, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(15, (uint64_t)isr15, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(16, (uint64_t)isr16, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(17, (uint64_t)isr17, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(18, (uint64_t)isr18, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(19, (uint64_t)isr19, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(20, (uint64_t)isr20, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(21, (uint64_t)isr21, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(22, (uint64_t)isr22, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(23, (uint64_t)isr23, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(24, (uint64_t)isr24, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(25, (uint64_t)isr25, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(26, (uint64_t)isr26, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(27, (uint64_t)isr27, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(28, (uint64_t)isr28, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(29, (uint64_t)isr29, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(30, (uint64_t)isr30, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(31, (uint64_t)isr31, 0x8E, KERNEL_CODE_SELECTOR);
    // PIC IRQ1
    set_idt_gate(32, (uint64_t)isr32, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(33, (uint64_t)isr33, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(34, (uint64_t)isr34, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(35, (uint64_t)isr35, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(36, (uint64_t)isr36, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(37, (uint64_t)isr37, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(38, (uint64_t)isr38, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(39, (uint64_t)isr39, 0x8E, KERNEL_CODE_SELECTOR);
    // PIC IRQ2
    set_idt_gate(40, (uint64_t)isr40, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(41, (uint64_t)isr41, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(42, (uint64_t)isr42, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(43, (uint64_t)isr43, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(44, (uint64_t)isr44, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(45, (uint64_t)isr45, 0x8E, KERNEL_CODE_SELECTOR);
    set_idt_gate(46, (uint64_t)isr46, 0x8E, KERNEL_CODE_SELECTOR);
    // syscall 게이트: DPL=3(access 0xEE)라 ring3 코드가 int 0x80을 실행해도
    // #GP 없이 진입할 수 있다. 나머지 게이트는 전부 DPL=0이라 커널만 호출 가능.
    set_idt_gate(SYSCALL_INT, (uint64_t)isr128, 0xEE, KERNEL_CODE_SELECTOR);
    idt_flush((uint64_t)&idt);
    inb(0x60);
    sti();
}

void set_idt_gate(uint32_t num, uint64_t offset, uint8_t access,
                  uint16_t selector)
{
    idts[num].offset_low = offset & 0xFFFF;
    idts[num].offset_mid = (offset >> 16) & 0xFFFF;
    idts[num].offset_high = (offset >> 32) & 0xFFFFFFFF;
    idts[num].access = access;
    idts[num].ist = 0;
    idts[num].reserved = 0;
    idts[num].selector = selector;
}
