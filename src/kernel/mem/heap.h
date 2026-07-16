#ifndef HEAP_H
#define HEAP_H
#include "../kernel.h"

void init_heap();
void *kmalloc(uint64_t size);
void kfree(void *ptr);

#endif
