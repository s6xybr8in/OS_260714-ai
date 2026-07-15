// kernel.c
#include "kernel.h"
#include "mem/heap.h"
#include "mem/paging.h"
#include "mem/pmm.h"
#include <driver.h>
#include <i386.h>

extern uint32_t _kernel_start;
extern uint32_t _kernel_end;
extern uint32_t _start;
extern uint32_t *_memory_info;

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
    uint32_t mem_lower = (uint32_t) * (_memory_info + 1);
    uint32_t mem_upper = (uint32_t) * (_memory_info + 2);

    init(mem_lower, mem_upper);

    print("\n");
    printf("Kernel Start : %x , End : %x\n", &_kernel_start, &_kernel_end);
    printf("Boot Start : %x\n", &_start);
    printf("Memory Info flag : %x mem_lower : %d mem_upper %d\n",
           (uint32_t)*_memory_info, mem_lower, mem_upper);
    printf("PMM total frames : %d free frames : %d\n", pmm_get_total_frames(),
           pmm_get_free_frames());

    void *p = kmalloc(64);
    printf("kmalloc(64) -> %x\n", (uint32_t)p);
    kfree(p);

    hlt(); // 무한 루프
}