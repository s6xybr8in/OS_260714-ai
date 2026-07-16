#ifndef PAGING_H
#define PAGING_H
#include "../kernel.h"

/*
long mode paging (4-level)

PML4 -> PDPT -> PD -> PT 순서로 내려가며, 각 테이블은 512개의 8byte entry.
지금은 세밀한 4KB 페이지 매핑 대신, PD entry의 PS(Page Size) 비트를 켜서
2MB 페이지로 곧장 identity mapping 한다. (PT 단계를 생략해 테이블 개수를 줄임)

https://wiki.osdev.org/Page_Tables
*/

extern void paging_flush(uint64_t pml4_addr);

// mem_upper_kb: Multiboot2 basic memory info의 mem_upper (1MB 이후, KB 단위).
// 감지된 물리 메모리 전체를 covering 하는 데 필요한 PD 개수를 계산한다.
void init_paging(uint32_t mem_upper_kb);

// 커널 PML4의 0번(identity map)/511번(higher-half) 엔트리 값. 프로세스별
// 주소공간을 새로 만들 때(mem/vmm.c) 그대로 복사해서 커널이 어떤 CR3에서든
// 자기 코드/데이터/스택을 계속 볼 수 있게 한다.
uint64_t paging_get_kernel_pml4_low_entry();
uint64_t paging_get_kernel_pml4_high_entry();

#endif
