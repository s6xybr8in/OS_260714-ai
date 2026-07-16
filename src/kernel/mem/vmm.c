#include "vmm.h"
#include "paging.h"
#include "pmm.h"

#define ENTRIES_PER_TABLE 512
#define PAGE_ADDR_MASK 0xFFFFFFFFFFFFF000ULL

// PMM이 내주는 물리 프레임은 커널 자신의 identity map 범위 안에 있으므로,
// 커널이 지금 쓰고 있는 페이지 테이블(paging.c) 기준으로는 물리주소를 그대로
// 포인터로 써도 된다 (phys == virt).
static uint64_t *phys_to_kernel_ptr(uint64_t phys)
{
    return (uint64_t *)phys;
}

static void zero_table(uint64_t *table)
{
    for (int i = 0; i < ENTRIES_PER_TABLE; i++) {
        table[i] = 0;
    }
}

// table[index]가 present가 아니면 새 테이블을 PMM에서 할당해서 채운다.
// 항상 present + writable + user로 연결한다 (실제 접근 제한은 마지막 leaf
// entry의 플래그로 건다).
static uint64_t *get_or_create_table(uint64_t *table, uint64_t index)
{
    if (!(table[index] & VMM_PRESENT)) {
        uint64_t new_phys = pmm_alloc_frame();
        uint64_t *new_table = phys_to_kernel_ptr(new_phys);
        zero_table(new_table);
        table[index] = new_phys | VMM_PRESENT | VMM_WRITABLE | VMM_USER;
    }
    return phys_to_kernel_ptr(table[index] & PAGE_ADDR_MASK);
}

uint64_t vmm_create_address_space()
{
    uint64_t pml4_phys = pmm_alloc_frame();
    uint64_t *pml4 = phys_to_kernel_ptr(pml4_phys);
    zero_table(pml4);

    // 커널 identity map(low) + higher-half(high)를 그대로 공유한다.
    // 둘 다 supervisor 전용이라 ring3에서는 안 보이고, ring0(커널 코드
    // 자신, 또는 syscall/인터럽트로 들어온 직후)에서만 유효하다. low를
    // 빼먹으면 CR3을 이 PML4로 바꾸는 순간 커널이 그 전까지 쓰던 스택이
    // 사라져서 바로 페이지 폴트가 난다.
    pml4[0] = paging_get_kernel_pml4_low_entry();
    pml4[511] = paging_get_kernel_pml4_high_entry();

    return pml4_phys;
}

void vmm_map_page(uint64_t pml4_phys, uint64_t vaddr, uint64_t paddr, uint64_t flags)
{
    uint64_t pml4_idx = (vaddr >> 39) & 0x1FF;
    uint64_t pdpt_idx = (vaddr >> 30) & 0x1FF;
    uint64_t pd_idx = (vaddr >> 21) & 0x1FF;
    uint64_t pt_idx = (vaddr >> 12) & 0x1FF;

    uint64_t *pml4 = phys_to_kernel_ptr(pml4_phys);
    uint64_t *pdpt = get_or_create_table(pml4, pml4_idx);
    uint64_t *pd = get_or_create_table(pdpt, pdpt_idx);
    uint64_t *pt = get_or_create_table(pd, pd_idx);

    pt[pt_idx] = (paddr & PAGE_ADDR_MASK) | flags;
}
