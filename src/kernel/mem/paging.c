#include "paging.h"

#define PAGE_PRESENT 0x1ULL
#define PAGE_WRITABLE 0x2ULL
#define PAGE_SIZE_2MB 0x80ULL // PD entry에서 이 비트가 켜지면 2MB page

#define ENTRIES_PER_TABLE 512
#define PAGE_2MB 0x200000ULL
#define PAGE_1GB 0x40000000ULL

#define MAX_PD 4 // PD 1개 = 1GB(2MB * 512) -> 최대 4GB까지 identity mapping

// boot.asm/scripts/linker.ld와 반드시 같은 값이어야 한다 (higher-half 커널
// 가상주소 베이스, "top -2GB" 관례).
#define KERNEL_VMA 0xFFFFFFFF80000000ULL

// 페이지 테이블 엔트리와 CR3에는 물리주소가 들어가야 하는데, 이 정적 배열들은
// 이제 higher-half(가상주소)로 링크되어 있으므로 & 연산 결과를 그대로 못 쓴다.
#define VIRT_TO_PHYS(addr) ((uint64_t)(addr) - KERNEL_VMA)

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

    pml4[0] = VIRT_TO_PHYS(pdpt) | PAGE_PRESENT | PAGE_WRITABLE;

    for (uint32_t d = 0; d < num_pd; d++) {
        pdpt[d] = VIRT_TO_PHYS(page_directories[d]) | PAGE_PRESENT | PAGE_WRITABLE;
        for (int i = 0; i < ENTRIES_PER_TABLE; i++) {
            uint64_t phys_addr = (uint64_t)d * PAGE_1GB + (uint64_t)i * PAGE_2MB;
            page_directories[d][i] =
                phys_addr | PAGE_PRESENT | PAGE_WRITABLE | PAGE_SIZE_2MB;
        }
    }

    // higher-half(KERNEL_VMA) 매핑: identity의 첫 번째 1GB(PML4[0]/PDPT[0])를
    // 그대로 재사용해서 PML4[511]/PDPT[510]에서도 같은 물리 프레임이 보이게
    // 한다. (KERNEL_VMA는 PML4 index 511, PDPT index 510, PD index 0으로
    // 정확히 떨어진다 - boot.asm의 setup_page_tables와 동일한 트릭)
    pml4[511] = pml4[0];
    pdpt[510] = pdpt[0];

    paging_flush(VIRT_TO_PHYS(pml4));
    sti();
}
