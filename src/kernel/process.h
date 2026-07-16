#ifndef PROCESS_H
#define PROCESS_H
#include "kernel.h"

typedef struct process {
    uint64_t pml4_phys;     // 이 프로세스만의 PML4 물리주소 (CR3에 넣을 값)
    uint64_t entry;         // 유저 가상주소 (코드 시작)
    uint64_t user_stack;    // 유저 가상주소 (스택 top)
    uint64_t code_phys;     // 코드 물리 프레임 (marker 확인용)
    uint64_t marker_offset; // code_phys 안에서 marker 바이트의 위치
} process_t;

// marker(0~9)를 유저 코드 사본에 새겨서, 프로세스마다 독립된 물리 메모리를
// 갖고 있다는 걸 증명할 수 있게 한다.
process_t process_create(uint8_t marker);

#endif
