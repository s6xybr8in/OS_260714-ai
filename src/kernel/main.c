// kernel.c
#include "kernel.h"
#include "arch/usermode.h"
#include "mem/heap.h"
#include "mem/paging.h"
#include "mem/pmm.h"
#include <driver.h>
#include <i386.h>

extern uint32_t _kernel_start; // higher-half 가상주소
extern uint32_t _kernel_end;   // higher-half 가상주소
extern uint32_t _kernel_phys_start;
extern uint32_t _kernel_phys_end;
extern uint32_t _start; // .boot 섹션(물리 저주소)에 있어서 그대로 물리주소
extern uint32_t *_memory_info; // GRUB2가 넘겨준 Multiboot2 info 구조체 포인터

// Multiboot2 info는 (Multiboot1과 달리) 고정 구조체가 아니라 태그 리스트다.
// [total_size(4)][reserved(4)][tag]...[tag(type=0, 끝)]
struct mb2_tag {
    uint32_t type;
    uint32_t size;
};
#define MB2_TAG_BASIC_MEMINFO 4

static void parse_mb2_meminfo(uint32_t *mem_lower, uint32_t *mem_upper)
{
    *mem_lower = 0;
    *mem_upper = 0;

    uint8_t *tag = (uint8_t *)_memory_info + 8; // total_size, reserved 건너뛰기
    struct mb2_tag *t = (struct mb2_tag *)tag;
    while (t->type != 0) {
        if (t->type == MB2_TAG_BASIC_MEMINFO) {
            uint32_t *fields = (uint32_t *)(tag + sizeof(struct mb2_tag));
            *mem_lower = fields[0];
            *mem_upper = fields[1];
            return;
        }
        tag += (t->size + 7) & ~7u; // 다음 태그는 8byte 정렬
        t = (struct mb2_tag *)tag;
    }
}

void init(uint32_t mem_lower, uint32_t mem_upper)
{
    init_gdt();
    init_idt();
    init_com1();
    init_PIT();
    init_pmm(mem_lower, mem_upper);
    init_paging(mem_upper);
    init_heap();
}

void hlt()
{
    while (1) {
    }
}

// 커널 메인 함수
void kmain()
{
    uint32_t mem_lower, mem_upper;
    parse_mb2_meminfo(&mem_lower, &mem_upper);

    init(mem_lower, mem_upper);

    print("\n");
    printf("Long mode boot OK!\n");
    printf("Kernel Virtual  Start : %lx End : %lx\n", (uint64_t)&_kernel_start,
           (uint64_t)&_kernel_end);
    printf("Kernel Physical Start : %x  End : %x\n",
           (uint32_t)(uint64_t)&_kernel_phys_start,
           (uint32_t)(uint64_t)&_kernel_phys_end);
    printf("Boot Start : %x\n", (uint32_t)(uint64_t)&_start);
    printf("mem_lower : %d mem_upper %d\n", mem_lower, mem_upper);
    printf("PMM total frames : %d free frames : %d\n", pmm_get_total_frames(),
           pmm_get_free_frames());

    void *p = kmalloc(64);
    printf("kmalloc(64) -> %lx\n", (uint64_t)p);
    kfree(p);

    printf("Entering ring3...\n");
    enter_usermode((uint64_t)user_task, (uint64_t)&user_stack_top);

    hlt(); // enter_usermode는 되돌아오지 않음 (안전망으로만 남겨둠)
}