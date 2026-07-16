#ifndef USERMODE_H
#define USERMODE_H
#include "../kernel.h"

// usermode.asm의 GDT 셀렉터 값(gdt.c의 gdt_table.entries 순서와 맞춰야 함)을
// C 쪽(sched.c)에서도 그대로 재사용하기 위해 노출한다.
#define USER_CODE_SEL 0x1B // 0x18 | RPL 3
#define USER_DATA_SEL 0x23 // 0x20 | RPL 3

// 데모용 유저 태스크 템플릿: user_task ~ user_task_end 범위를 통째로 복사해
// 프로세스마다 독립된 사본을 만든다 (src/kernel/process.c 참고).
// user_msg_marker는 그 안에서 프로세스별로 다른 값을 새겨 넣을 위치.
extern uint8_t user_task[];
extern uint8_t user_task_end[];
extern uint8_t user_msg_marker[];

#endif
