#include "gdt.h"
#include "tss.h"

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

// TSS는 시스템 디스크립터라 long mode에서는 16byte(=gdt entry 2개 몫)를 쓴다.
typedef struct tss_descriptor {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
    uint32_t base_upper; // base의 63:32 비트
    uint32_t reserved;
} __attribute__((packed)) tss_descriptor_t;

struct gdt_table {
    gdt entries[5];    // 0:null 1:kernel code 2:kernel data 3:user code 4:user data
    tss_descriptor_t tss_desc; // selector = 5*8 = 0x28
} __attribute__((packed));

static struct gdt_table gdt_table;

void set_gdt(int i, uint32_t base, uint32_t limit, uint8_t access, uint8_t flag)
{
    gdt_table.entries[i].base_low = (base & 0xFFFF);
    gdt_table.entries[i].base_middle = (base >> 16) & 0xFF;
    gdt_table.entries[i].base_high = (base >> 24) & 0xff;
    gdt_table.entries[i].access = access;

    gdt_table.entries[i].granularity = flag & 0xf0;
    gdt_table.entries[i].granularity |= (limit >> 16) & 0x0f;

    gdt_table.entries[i].limit_low = limit & 0xffff;
}

void set_tss_descriptor(uint64_t base, uint32_t limit)
{
    gdt_table.tss_desc.limit_low = limit & 0xFFFF;
    gdt_table.tss_desc.base_low = base & 0xFFFF;
    gdt_table.tss_desc.base_middle = (base >> 16) & 0xFF;
    gdt_table.tss_desc.access = 0x89; // present, DPL0, type=1001(64bit TSS, available)
    gdt_table.tss_desc.granularity = (limit >> 16) & 0x0F;
    gdt_table.tss_desc.base_high = (base >> 24) & 0xFF;
    gdt_table.tss_desc.base_upper = (base >> 32) & 0xFFFFFFFF;
    gdt_table.tss_desc.reserved = 0;
}

void init_gdt()
{
    my_gdtr.base = (uint64_t)&gdt_table;
    my_gdtr.size = sizeof(gdt_table) - 1;
    // long mode에서는 base/limit이 대부분 무시되고, flag의 L 비트(0x20)로
    // 64비트 code segment임을 표시한다. data segment는 L 비트를 세우면 안 됨.
    set_gdt(0, 0, 0, 0, 0);
    set_gdt(1, 0, 0xFFFFF, 0x9A, 0x20); // ring 0 code64
    set_gdt(2, 0, 0xFFFFF, 0x92, 0x00); // ring 0 data
    set_gdt(3, 0, 0xFFFFF, 0xFA, 0x20); // ring 3 code64 (selector 0x18)
    set_gdt(4, 0, 0xFFFFF, 0xF2, 0x00); // ring 3 data   (selector 0x20)

    init_tss();
    set_tss_descriptor((uint64_t)&tss, sizeof(tss) - 1);

    gdt_flush((uint64_t)&my_gdtr);
    load_tss(0x28); // 5번째 엔트리(0-indexed) -> selector 0x28
}
