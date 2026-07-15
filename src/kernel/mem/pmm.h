#ifndef PMM_H
#define PMM_H
#include "../kernel.h"

/*
Physical Memory Manager (PMM)

- 4KB 단위(frame)로 물리 메모리를 관리하는 bitmap allocator.
- bit == 1 : 사용 중 (또는 존재 여부를 알 수 없는 영역), bit == 0 : 사용 가능
- Multiboot의 mem_lower/mem_upper 값만 사용 (mmap은 미사용) -> 0~1MB 구간은
  BIOS/VGA 등이 걸쳐 있으므로 통째로 예약 영역으로 취급하고, 1MB 이후
  mem_upper(KB) 만큼만 사용 가능한 메모리로 취급한다.
*/

#define PMM_FRAME_SIZE 4096
#define PMM_MAX_MEM (128 * 1024 * 1024) // 지원 가능한 최대 물리 메모리 (128MB)
#define PMM_MAX_FRAMES (PMM_MAX_MEM / PMM_FRAME_SIZE)

void init_pmm(uint32_t mem_lower_kb, uint32_t mem_upper_kb);
uint32_t pmm_alloc_frame();
void pmm_free_frame(uint32_t frame_addr);
uint32_t pmm_get_total_frames();
uint32_t pmm_get_free_frames();

#endif
