// kernel.c
#include "kernel.h"
#include "process.h"
#include "sched.h"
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

    // 프로세스 2개를 각자 독립된 페이지 테이블(PML4)로 만든다. 코드/스택
    // 가상주소는 둘 다 똑같이 쓰지만, 실제로는 서로 다른 물리 프레임을
    // 가리킨다 - 이게 프로세스별 주소공간 분리의 핵심.
    process_t proc1 = process_create(1);
    process_t proc2 = process_create(2);

    printf("proc1: CR3=%lx code_phys=%lx marker='%c'\n", proc1.pml4_phys,
           proc1.code_phys, *(char *)(proc1.code_phys + proc1.marker_offset));
    printf("proc2: CR3=%lx code_phys=%lx marker='%c'\n", proc2.pml4_phys,
           proc2.code_phys, *(char *)(proc2.code_phys + proc2.marker_offset));
    printf("(서로 다른 CR3/물리 프레임인데도 유저 가상주소는 둘 다 %lx - "
           "각자의 페이지 테이블이 서로 다른 물리 메모리로 옮겨준다)\n",
           proc1.entry);

    // 이제부터는 process_run(냉시작 1회용)이 아니라 스케줄러가 타이머
    // 인터럽트마다 proc1 <-> proc2를 번갈아 restore_context로 재개한다.
    // period/wcet/deadline은 임의로 정한 데모 값(PIT ~1000Hz라 tick≈ms) -
    // 지금(Phase 2)은 저장만 하고, 실제 스케줄 가능성 판단은 Phase 5의
    // SAT 플래너가 한다.
    sched_init();
    sched_add_task(proc1.pml4_phys, proc1.entry, proc1.user_stack,
                   /*period*/ 200, /*wcet*/ 20, /*deadline*/ 100);
    sched_add_task(proc2.pml4_phys, proc2.entry, proc2.user_stack,
                   /*period*/ 300, /*wcet*/ 30, /*deadline*/ 150);
    sched_print_tasks();

    printf("Starting scheduler (task0=proc1, task1=proc2)...\n");
    sched_start();

    hlt(); // sched_start는 되돌아오지 않음 (안전망으로만 남겨둠)
}