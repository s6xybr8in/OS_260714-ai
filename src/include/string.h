#ifndef STRING_H
#define STRING_H
#include <stdint.h>

// freestanding이라 libc가 없다. gcc가 구조체 대입/배열 초기화 등을 최적화
// 하면서 memcpy/memset 호출로 바꿔치기할 수 있어서(-O2에서 흔함) 링크 에러가
// 나지 않게 최소한의 구현을 직접 둔다.
void *memcpy(void *dest, const void *src, uint64_t n);
void *memset(void *dest, int val, uint64_t n);

#endif
