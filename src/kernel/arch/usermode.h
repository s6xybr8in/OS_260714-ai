#ifndef USERMODE_H
#define USERMODE_H
#include "../kernel.h"

// entry/user_stack은 물리주소가 아니라 (지금은 커널과 공유하는) 가상주소다.
extern void enter_usermode(uint64_t entry, uint64_t user_stack);

extern void user_task();
extern uint8_t user_stack_top;

#endif
