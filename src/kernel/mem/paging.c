#include "paging.h"

#define PAGE_PRESENT 0x1ULL
#define PAGE_WRITABLE 0x2ULL
#define PAGE_USER 0x4ULL      // 1이면 ring3(유저모드)에서도 접근 가능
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

    // 커널 자신의 identity map / higher-half 매핑은 supervisor 전용이다.
    // (예전엔 유저 데모 코드가 이 매핑을 그대로 빌려써서 PAGE_USER를 켰었지만,
    // 이제 프로세스마다 mem/vmm.c가 따로 만든 저주소 매핑을 쓰므로 커널
    // 영역은 다시 ring3에서 접근 못 하게 잠근다.)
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

// 프로세스별 PML4를 새로 만들 때(mem/vmm.c) 커널 매핑을 그대로 복사해가기
// 위한 값들. 둘 다 supervisor 전용이라 ring3에서는 안 보이고, syscall/
// 인터럽트로 ring0에 들어왔을 때만 유효하다.
//
// high(511)만 복사하면 충분할 것 같지만, CR3을 프로세스 PML4로 바꾸는 순간
// "그 전까지 커널이 쓰던 스택"(boot.asm의 저주소 스택 등)도 즉시 안 보이게
// 돼서 다음 push/pop에서 바로 페이지 폴트가 난다. 그래서 identity map(low,
// PML4[0])도 같이 넣어 커널이 언제 CR3을 바꾸든 자기 자신의 메모리를 계속
// 볼 수 있게 한다.
uint64_t paging_get_kernel_pml4_low_entry()
{
    return pml4[0];
}

uint64_t paging_get_kernel_pml4_high_entry()
{
    return pml4[511];
}
