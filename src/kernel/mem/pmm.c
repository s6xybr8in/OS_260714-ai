#include "pmm.h"

// higher-half 커널이라 _kernel_start/_kernel_end는 가상주소다. 물리 프레임을
// 예약할 때는 반드시 _kernel_phys_start/_kernel_phys_end(linker.ld가 계산한
// 물리주소 심볼)를 써야 한다.
extern uint32_t _kernel_phys_start;
extern uint32_t _kernel_phys_end;

static uint8_t pmm_bitmap[PMM_MAX_FRAMES / 8];
static uint32_t pmm_total_frames = 0;
static uint32_t pmm_free_frames_count = 0;

static inline void pmm_set_used(uint64_t frame)
{
    if (!(pmm_bitmap[frame / 8] & (1 << (frame % 8)))) {
        pmm_bitmap[frame / 8] |= (1 << (frame % 8));
        pmm_free_frames_count--;
    }
}

static inline void pmm_set_free(uint64_t frame)
{
    if (pmm_bitmap[frame / 8] & (1 << (frame % 8))) {
        pmm_bitmap[frame / 8] &= ~(1 << (frame % 8));
        pmm_free_frames_count++;
    }
}

static inline int pmm_is_used(uint64_t frame)
{
    return (pmm_bitmap[frame / 8] & (1 << (frame % 8))) != 0;
}

void init_pmm(uint32_t mem_lower_kb, uint32_t mem_upper_kb)
{
    (void)mem_lower_kb; // 0~1MB 구간은 항상 예약 영역으로 취급하므로 미사용

    uint64_t total_mem = 0x100000ULL + (uint64_t)mem_upper_kb * 1024ULL; // 1MB + upper memory
    pmm_total_frames = (uint32_t)(total_mem / PMM_FRAME_SIZE);
    if (pmm_total_frames > PMM_MAX_FRAMES) {
        pmm_total_frames = PMM_MAX_FRAMES;
    }

    // 1) 전체를 '사용 중'으로 초기화
    for (uint32_t i = 0; i < PMM_MAX_FRAMES / 8; i++) {
        pmm_bitmap[i] = 0xFF;
    }
    pmm_free_frames_count = 0;

    // 2) 1MB 이후 ~ 감지된 메모리 끝까지 '사용 가능'으로 표시
    uint32_t first_free_frame = 0x100000 / PMM_FRAME_SIZE;
    for (uint32_t frame = first_free_frame; frame < pmm_total_frames; frame++) {
        pmm_set_free(frame);
    }

    // 3) 커널 이미지가 차지하는 프레임은 다시 '사용 중'으로 표시
    uint64_t kernel_start_frame = (uint64_t)&_kernel_phys_start / PMM_FRAME_SIZE;
    uint64_t kernel_end_frame =
        ((uint64_t)&_kernel_phys_end + PMM_FRAME_SIZE - 1) / PMM_FRAME_SIZE;
    for (uint64_t frame = kernel_start_frame; frame < kernel_end_frame; frame++) {
        pmm_set_used(frame);
    }
}

uint64_t pmm_alloc_frame()
{
    for (uint32_t frame = 0; frame < pmm_total_frames; frame++) {
        if (!pmm_is_used(frame)) {
            pmm_set_used(frame);
            return (uint64_t)frame * PMM_FRAME_SIZE;
        }
    }
    return 0; // 사용 가능한 프레임 없음 (frame 0은 항상 예약이라 실패값으로 안전)
}

void pmm_free_frame(uint64_t frame_addr)
{
    pmm_set_free(frame_addr / PMM_FRAME_SIZE);
}

uint32_t pmm_get_total_frames()
{
    return pmm_total_frames;
}

uint32_t pmm_get_free_frames()
{
    return pmm_free_frames_count;
}
