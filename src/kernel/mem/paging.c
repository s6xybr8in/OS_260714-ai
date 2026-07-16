#include "paging.h"

#define PAGE_PRESENT 0x1ULL
#define PAGE_WRITABLE 0x2ULL
#define PAGE_SIZE_2MB 0x80ULL // PD entry에서 이 비트가 켜지면 2MB page

#define ENTRIES_PER_TABLE 512
#define PAGE_2MB 0x200000ULL
#define PAGE_1GB 0x40000000ULL

#define MAX_PD 4 // PD 1개 = 1GB(2MB * 512) -> 최대 4GB까지 identity mapping

static uint64_t pml4[ENTRIES_PER_TABLE] __attribute__((aligned(4096)));
static uint64_t pdpt[ENTRIES_PER_TABLE] __attribute__((aligned(4096)));
static uint64_t page_directories[MAX_PD][ENTRIES_PER_TABLE]
    __attribute__((aligned(4096)));

void init_paging(uint32_t mem_upper_kb)
{
    cli();

    uint64_t total_mem = 0x100000ULL + (uint64_t)mem_upper_kb * 1024ULL;
    uint32_t num_pd = (uint32_t)(total_mem / PAGE_1GB) + 1;
    if (num_pd > MAX_PD) {
        num_pd = MAX_PD;
    }

    for (int i = 0; i < ENTRIES_PER_TABLE; i++) {
        pml4[i] = 0;
        pdpt[i] = 0;
    }

    pml4[0] = (uint64_t)pdpt | PAGE_PRESENT | PAGE_WRITABLE;

    for (uint32_t d = 0; d < num_pd; d++) {
        pdpt[d] = (uint64_t)page_directories[d] | PAGE_PRESENT | PAGE_WRITABLE;
        for (int i = 0; i < ENTRIES_PER_TABLE; i++) {
            uint64_t phys_addr = (uint64_t)d * PAGE_1GB + (uint64_t)i * PAGE_2MB;
            page_directories[d][i] =
                phys_addr | PAGE_PRESENT | PAGE_WRITABLE | PAGE_SIZE_2MB;
        }
    }

    paging_flush((uint64_t)pml4);
    sti();
}
