#ifndef VMM_H
#define VMM_H
#include "../kernel.h"

/*
VMM (Virtual Memory Manager) - 프로세스별 주소공간

paging.c가 관리하는 건 "커널 전용" 하나뿐인 PML4(물리 메모리 전체 identity
map + higher-half 커널 매핑)이고, 여기서는 프로세스마다 완전히 독립된 PML4를
새로 만든다.

- 새 PML4의 511번 엔트리는 커널 PML4의 것을 그대로 복사한다 -> 어느
  프로세스의 CR3이 로드돼 있든 syscall/인터럽트로 ring0에 들어오면 항상
  같은 커널 코드/데이터가 보인다. (supervisor 전용이라 ring3에서는 못 봄)
- 나머지(저주소, 유저 영역)는 완전히 비어 있고, vmm_map_page로 그때그때
  4KB 단위로 채운다. paging.c의 2MB identity map과 달리 프로세스 하나하나가
  자기만의 물리 프레임을 갖는다.
*/

#define VMM_PRESENT 0x1ULL
#define VMM_WRITABLE 0x2ULL
#define VMM_USER 0x4ULL

// 새 프로세스용 PML4를 만들어 물리주소를 반환한다 (커널 identity map으로
// 바로 접근 가능한 주소).
uint64_t vmm_create_address_space();

// pml4_phys가 가리키는 주소공간에 4KB 페이지 하나를 매핑한다. 중간 단계
// (PDPT/PD/PT)가 없으면 PMM에서 새로 할당해 채운다.
void vmm_map_page(uint64_t pml4_phys, uint64_t vaddr, uint64_t paddr,
                   uint64_t flags);

#endif
