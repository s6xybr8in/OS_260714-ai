#include "process.h"
#include "arch/usermode.h"
#include "mem/pmm.h"
#include "mem/vmm.h"

// 유저 코드/스택을 어디에 매핑할지는 지금은 그냥 고정 주소로 정한다
// (프로세스마다 물리 프레임은 다르지만 가상주소는 같게 써도 되는 게
// 바로 페이지 테이블 분리의 요점이다).
//
// PML4 index 1(0x0000008000000000)부터 시작하는 걸 골랐다: index 0은
// 커널 identity map이 이미 차지하고 있어서(vmm_create_address_space가
// 커널 스택 접근을 위해 그대로 복사해옴), 0x400000 같은 낮은 주소를 쓰면
// vmm_map_page가 "새 테이블"이 아니라 커널과 공유 중인 그 PDPT를 그대로
// 건드리게 돼 격리가 깨진다.
#define USER_CODE_VADDR 0x8000000000ULL
#define USER_STACK_VADDR 0x8000400000ULL
#define USER_STACK_SIZE 0x1000ULL // 4KB (페이지 1장)

process_t process_create(uint8_t marker)
{
    process_t proc;
    proc.pml4_phys = vmm_create_address_space();

    // user_task ~ user_task_end(코드+메시지)를 통째로 새 물리 프레임에
    // 복사한다. rip-relative 참조라 코드와 데이터를 같이 옮기면 offset이
    // 그대로 유효하다.
    uint64_t blob_size = (uint64_t)user_task_end - (uint64_t)user_task;
    uint64_t code_phys = pmm_alloc_frame();
    uint8_t *code_dst = (uint8_t *)code_phys;
    uint8_t *code_src = (uint8_t *)user_task;
    for (uint64_t i = 0; i < blob_size; i++) {
        code_dst[i] = code_src[i];
    }

    // 프로세스마다 다른 값을 새겨서, 서로 다른 물리 메모리 사본이라는 걸
    // 나중에 확인할 수 있게 한다.
    uint64_t marker_offset = (uint64_t)user_msg_marker - (uint64_t)user_task;
    code_dst[marker_offset] = (uint8_t)('0' + marker);

    // 코드 페이지는 실행/읽기만 허용 (쓰기 비트 없음).
    vmm_map_page(proc.pml4_phys, USER_CODE_VADDR, code_phys, VMM_PRESENT | VMM_USER);

    uint64_t stack_phys = pmm_alloc_frame();
    vmm_map_page(proc.pml4_phys, USER_STACK_VADDR, stack_phys,
                 VMM_PRESENT | VMM_WRITABLE | VMM_USER);

    proc.entry = USER_CODE_VADDR;
    proc.user_stack = USER_STACK_VADDR + USER_STACK_SIZE;
    proc.code_phys = code_phys;
    proc.marker_offset = marker_offset;
    return proc;
}
