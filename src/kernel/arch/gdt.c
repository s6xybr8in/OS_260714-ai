#include "gdt.h"

struct gdtr {
    uint16_t size;
    uint64_t base; // long mode에서는 GDTR의 base가 64비트
} __attribute__((packed)) my_gdtr;

typedef struct gdt_entry // 8byte
{
    uint16_t limit_low;  // 세그먼트 크기 하위 16비트
    uint16_t base_low;   // 시작 주소 하위 16비트
    uint8_t base_middle; // 시작 주소 중간 8비트
    uint8_t access;      // 권한 설정 (P, DPL, S, Type 등)
    uint8_t granularity; // 크기 단위 및 나머지 비트들
    uint8_t base_high;   // 시작 주소 상위 8비트
} __attribute__((packed)) gdt;

gdt gdts[5];

void set_gdt(int i, uint32_t base, uint32_t limit, uint8_t access, uint8_t flag)
{
    gdts[i].base_low = (base & 0xFFFF);
    gdts[i].base_middle = (base >> 16) & 0xFF;
    gdts[i].base_high = (base >> 24) & 0xff;
    gdts[i].access = access;

    gdts[i].granularity = flag & 0xf0;
    gdts[i].granularity |= (limit >> 16) & 0x0f;

    gdts[i].limit_low = limit & 0xffff;
}

void init_gdt()
{
    my_gdtr.base = (uint64_t)gdts;
    my_gdtr.size = sizeof(gdts) - 1;
    // long mode에서는 base/limit이 대부분 무시되고, flag의 L 비트(0x20)로
    // 64비트 code segment임을 표시한다. data segment는 L 비트를 세우면 안 됨.
    set_gdt(0, 0, 0, 0, 0);
    set_gdt(1, 0, 0xFFFFF, 0x9A, 0x20); // ring 0 code64
    set_gdt(2, 0, 0xFFFFF, 0x92, 0x00); // ring 0 data
    set_gdt(3, 0, 0xFFFFF, 0xFA, 0x20); // ring 3 code64
    set_gdt(4, 0, 0xFFFFF, 0xF2, 0x00); // ring 3 data
    // set_gdt(5,&tss,sizeof(tss)-1,0x89,0) // Task Sate Segment

    gdt_flush((uint64_t)&my_gdtr);
}
