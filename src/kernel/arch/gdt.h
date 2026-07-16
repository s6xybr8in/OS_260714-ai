#ifndef GDT_H
#define GDT_H
#include "../kernel.h"

extern void gdt_flush(uint64_t gdtr_ptr);

void set_gdt(int i, uint32_t base, uint32_t limit, uint8_t access,
             uint8_t flag);
void set_tss_descriptor(uint64_t base, uint32_t limit);

void init_gdt();
#endif
